#include "SetupWizard.h"
#include "LiveFlow.h"
#include "NgxDll.h"
#include "WorkerClient.h"
#include <QRegularExpression>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QPainter>
#include <QProcess>
#include <QPointer>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <QWizardPage>

namespace {
// A page that is complete only when its predicate says so.
class Page : public QWizardPage {
public:
    std::function<bool()> done = [] { return true; };
    std::function<bool()> leave = [] { return true; };
    bool isComplete() const override { return done(); }
    bool validatePage() override { return leave(); }
    void changed() { emit completeChanged(); }
};
}

SetupWizard::SetupWizard(const QString &ngxDir, QWidget *parent) : QWizard(parent), m_ngxDir(ngxDir) {
    setWindowTitle(tr("Set up DLSS 5 Live Flow"));

    auto *p1 = new Page; p1->setTitle(tr("The DLSS 5 network"));
    p1->setSubTitle(tr("Pick nvngx_dlssnr.dll (or the folder holding it)."));
    auto *l1 = new QVBoxLayout(p1);
    auto *row = new QHBoxLayout;
    auto *file = new QPushButton(tr("Choose file…")), *folder = new QPushButton(tr("Choose folder…"));
    auto *download = new QPushButton(tr("Download"));
    download->setToolTip(tr("Downloads the latest nvngx_dlssnr.dll from the app's releases, verified by SHA256SUMS."));
    row->addWidget(file); row->addWidget(folder); row->addWidget(download); row->addStretch();
    m_dllStatus = new QLabel; m_dllStatus->setObjectName("dllStatus"); m_dllStatus->setWordWrap(true);
    l1->addLayout(row); l1->addWidget(m_dllStatus); l1->addStretch();
    p1->done = [this] { return !m_dll.isEmpty(); };
    connect(file, &QPushButton::clicked, this, [this, p1] {
        const QString f = QFileDialog::getOpenFileName(this, "nvngx_dlssnr.dll", QDir::homePath(), "DLL (*.dll)");
        if (!f.isEmpty()) { chooseDll(f); p1->changed(); }
    });
    connect(folder, &QPushButton::clicked, this, [this, p1] {
        const QString d = QFileDialog::getExistingDirectory(this, tr("DLSS 5 folder"), QDir::homePath());
        if (!d.isEmpty()) { chooseDll(d); p1->changed(); }
    });
    connect(download, &QPushButton::clicked, this, [this, p1, download] {
        download->setEnabled(false);
        m_dllStatus->setText(tr("Downloading the DLSS 5 network…"));
        QPointer<SetupWizard> guard(this); // the wizard may be cancelled mid-download
        fetchNrRelease([this, p1, download, guard](NrRelease rel) {
            if (!guard) return;
            if (!rel.ok) { download->setEnabled(true); m_dllStatus->setText(rel.error); return; }
            installNrRelease(rel, m_ngxDir, [this, p1, download, guard](bool ok, const QString &msg) {
                if (!guard) return;
                download->setEnabled(true);
                m_dllStatus->setText(msg);
                if (!ok) return;
                m_dll = m_ngxDir + "/nvngx_dlssnr.dll";
                m_origin = "downloaded";
                p1->changed();
            });
        });
    });
    addPage(p1);

    auto *p2 = new Page; p2->setTitle("Wine / Proton");
    p2->setSubTitle(tr("NVIDIA's network runs inside Wine. Pick which one to use; the app prepares its own prefix."));
    auto *l2 = new QVBoxLayout(p2);
    m_wines = new QComboBox;
    m_wineList = findWines();
    for (const WineInfo &w : m_wineList) m_wines->addItem(w.label, w.wineBin);
    m_wineStatus = new QLabel(m_wineList.isEmpty() ? tr("No Wine/Proton found. Install Proton (Steam) or the wine package.") : "");
    m_wineStatus->setWordWrap(true);
    l2->addWidget(m_wines); l2->addWidget(m_wineStatus); l2->addStretch();
    p2->done = [this] { return !m_wineList.isEmpty(); };
    p2->leave = [this] { return prepareWine(); };
    addPage(p2);

    auto *p3 = new Page; p3->setTitle(tr("Test"));
    p3->setSubTitle(tr("An image goes through the network to confirm everything works."));
    auto *l3 = new QVBoxLayout(p3);
    m_testStatus = new QLabel; m_testStatus->setWordWrap(true);
    auto *again = new QPushButton(tr("Test again"));
    l3->addWidget(m_testStatus); l3->addWidget(again); l3->addStretch();
    p3->done = [this] { return m_testOk; };
    connect(again, &QPushButton::clicked, this, [this, p3] { runSelftest(); p3->changed(); });
    connect(this, &QWizard::currentIdChanged, this, [this, p3](int id) { if (page(id) == p3 && !m_testOk) { runSelftest(); p3->changed(); } });
    addPage(p3);
}

QString SetupWizard::winePath() const { return m_wines->currentData().toString(); }

bool SetupWizard::chooseDll(const QString &path) {
    const NgxInstall r = installNgxDll(path, m_ngxDir);
    m_dll = r.ok ? r.path : QString();
    m_origin = r.ok ? "manual" : QString(); // picked by hand: no updater for this one
    m_dllStatus->setText(r.message);
    return r.ok;
}

bool SetupWizard::prepareWine() {
    if (m_wineReady) return true;
    const WineInfo wine = m_wineList.value(m_wines->currentIndex());
    m_wineStatus->setText(tr("Preparing the Wine prefix (may take a minute)…"));
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QApplication::processEvents();
    QString err;
    m_wineReady = prepareWinePrefix(wine, defaultPrefixPath(), "/usr/lib/nvidia/wine", &err);
    QApplication::restoreOverrideCursor();
    m_wineStatus->setText(m_wineReady ? tr("Prefix ready.") : err);
    return m_wineReady;
}

void SetupWizard::runSelftest() {
    m_testOk = false;
    QString err;
    const unsigned arch = detectGpuArch(&err);
    const QString exe = workerExePath();
    if (!arch) { m_testStatus->setText(err); return; }
    if (exe.isEmpty()) { m_testStatus->setText(tr("The network process (nvngx.dll.exe) was not found next to the app.")); return; }
    // A 640x360 test picture: gradients and shapes, enough for the network to have something to do.
    QImage img(640, 360, QImage::Format_RGB888);
    QPainter p(&img);
    QLinearGradient g(0, 0, 640, 360); g.setColorAt(0, QColor(40, 70, 120)); g.setColorAt(1, QColor(220, 170, 90));
    p.fillRect(img.rect(), g); p.setBrush(QColor(200, 60, 60)); p.drawEllipse(200, 90, 180, 180); p.end();
    QTemporaryDir tmp;
    const QString in = tmp.filePath("in.ppm"), out = tmp.filePath("out.ppm");
    img.save(in, "PPM");
    QProcess proc;
    proc.setProcessEnvironment(workerEnvironment(defaultPrefixPath(), arch));
    proc.setProcessChannelMode(QProcess::MergedChannels);
    m_testStatus->setText(tr("Testing…"));
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QApplication::processEvents();
    proc.start(winePath(), {exe, "--selftest", m_dll, in, out});
    const bool finished = proc.waitForFinished(60000);
    QApplication::restoreOverrideCursor();
    const QString log = QString::fromLocal8Bit(proc.readAll());
    m_testOk = finished && log.contains("SELFTEST OK") && QFileInfo(out).size() > 0;
    const QRegularExpressionMatch code = QRegularExpression("SELFTEST FAIL (\\S+)").match(log);
    const QString why = !finished ? QString(tr("Wine did not answer within 60 s."))
                      : code.hasMatch() ? WorkerClient::describeError(code.captured(1)) : log.trimmed().right(400);
    m_testStatus->setText(m_testOk ? tr("Done!") : tr("The test failed: ") + why);
}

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
#include <QGridLayout>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QProcess>
#include <QPointer>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <QWizardPage>
#include <QtConcurrent>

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

void showImage(QLabel *l, const QImage &img) {
    QPixmap p = QPixmap::fromImage(img.scaled(l->size() * l->devicePixelRatio(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    p.setDevicePixelRatio(l->devicePixelRatio());
    l->setPixmap(p);
}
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
    auto *before = new QLabel;
    m_testAfter = new QLabel;
    auto *pics = new QGridLayout;
    pics->addWidget(new QLabel(tr("Before")), 0, 0); pics->addWidget(new QLabel(tr("After")), 0, 1);
    pics->addWidget(before, 1, 0); pics->addWidget(m_testAfter, 1, 1);
    for (QLabel *l : {before, m_testAfter}) l->setFixedSize(480, 270);
    before->setAccessibleName(tr("Before")); m_testAfter->setAccessibleName(tr("After"));
    showImage(before, QImage(":/setup/charge.jpg"));
    auto *credit = new QLabel(tr("Image: %1").arg("Charge, (CC) Blender Foundation, studio.blender.org, CC BY 4.0"));
    m_testStatus = new QLabel; m_testStatus->setWordWrap(true);
    auto *again = new QPushButton(tr("Test again"));
    l3->addLayout(pics); l3->addWidget(credit); l3->addWidget(m_testStatus); l3->addWidget(again); l3->addStretch();
    p3->done = [this] { return m_testOk; };
    m_testPageChanged = [p3] { p3->changed(); }; // the async self-test lands after this function returned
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
    if (m_winePreparing) return false; // a prefix preparation is already running: stay on this page
    m_winePreparing = true;
    const int pageId = currentId(); // the page this validation runs on: auto-advance only if it is still current
    const WineInfo wine = m_wineList.value(m_wines->currentIndex()); // GUI read, on the main thread
    m_wineStatus->setText(tr("Preparing the Wine prefix (may take a minute)…"));
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QPointer<SetupWizard> guard(this);
    QtConcurrent::run([wine, guard, pageId] { // wineboot can take minutes: never on the GUI thread
        QString err;
        const bool ok = prepareWinePrefix(wine, defaultPrefixPath(), "/usr/lib/nvidia/wine", &err);
        QMetaObject::invokeMethod(qApp, [guard, ok, err, pageId] {
            QApplication::restoreOverrideCursor(); // the cursor stack is global: restore it even if the wizard is gone
            if (!guard) return;
            guard->m_winePreparing = false;
            guard->m_wineReady = ok;
            guard->m_wineStatus->setText(ok ? SetupWizard::tr("Prefix ready.") : err);
            if (ok && guard->currentId() == pageId) guard->next(); // the page the user asked to leave is still current
        }, Qt::QueuedConnection);
    });
    return false;
}

void SetupWizard::runSelftest() {
    if (m_selftestRunning) return; // one test at a time: they share the Wine prefix
    m_selftestRunning = true;
    m_testOk = false;
    const QString wine = winePath(); // GUI reads, on the main thread
    const QString dll = m_dll;
    m_testStatus->setText(tr("Testing…"));
    m_testAfter->clear();
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QPointer<SetupWizard> guard(this);
    QtConcurrent::run([wine, dll, guard] { // nvidia-smi and the Wine run: never on the GUI thread
        QString status;
        QImage after;
        bool ok = false;
        QString err;
        const unsigned arch = detectGpuArch(&err);
        const QString exe = workerExePath();
        if (!arch) {
            status = err;
        } else if (exe.isEmpty()) {
            status = SetupWizard::tr("The network process (nvngx.dll.exe) was not found next to the app.");
        } else {
            QTemporaryDir tmp;
            const QString in = tmp.filePath("in.ppm"), out = tmp.filePath("out.ppm");
            QImage(":/setup/charge.jpg").save(in, "PPM");
            QProcess proc;
            proc.setProcessEnvironment(workerEnvironment(defaultPrefixPath(), arch));
            proc.setProcessChannelMode(QProcess::MergedChannels);
            proc.start(wine, {exe, "--selftest", dll, in, out, "2"}); // 2 passes: the effect shows better
            const bool finished = proc.waitForFinished(60000);
            const QString log = QString::fromLocal8Bit(proc.readAll());
            ok = finished && log.contains("SELFTEST OK") && after.load(out);
            const QRegularExpressionMatch code = QRegularExpression("SELFTEST FAIL (\\S+)").match(log);
            const QString why = !finished ? QString(SetupWizard::tr("Wine did not answer within 60 s."))
                              : code.hasMatch() ? WorkerClient::describeError(code.captured(1)) : log.trimmed().right(400);
            const QString ms = QRegularExpression("ms=([\\d.]+)").match(log).captured(1);
            status = ok ? SetupWizard::tr("Done! Your GPU ran the 2 passes in %1 ms per frame.").arg(ms) : SetupWizard::tr("The test failed: ") + why;
        }
        QMetaObject::invokeMethod(qApp, [guard, ok, status, after] {
            QApplication::restoreOverrideCursor();
            if (!guard) return;
            guard->m_selftestRunning = false;
            guard->m_testOk = ok;
            guard->m_testStatus->setText(status);
            if (ok) showImage(guard->m_testAfter, after);
            if (guard->m_testPageChanged) guard->m_testPageChanged();
        }, Qt::QueuedConnection);
    });
}

#include "SetupWizard.h"
#include "LiveFlow.h"
#include "NgxDll.h"
#include "NvkPanel.h"
#include "Style.h"
#include "WorkerClient.h"
#include <QApplication>
#include <QDir>
#include <QFileDialog>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QtConcurrent>

namespace {
const int kTestPasses = 2; // the effect shows better than with one
const int kColumn = 760;   // a step's width

// A step's page: headline, what it is about, then what the caller adds.
QVBoxLayout *stepPage(QWidget *page, QLabel *&title, const QString &heading, QLabel *lead, int spacing = 36) {
    auto *v = new QVBoxLayout(page); v->setContentsMargins(0, 0, 0, 0); v->setSpacing(spacing);
    auto *head = new QVBoxLayout; head->setSpacing(14);
    title = textLabel(heading, "display", true);
    head->addWidget(title); head->addLayout(upTo(lead, 640));
    v->addLayout(head);
    return v;
}
QWidget *row(const QList<QWidget *> &widgets, int spacing) {
    auto *w = new QWidget;
    auto *h = new QHBoxLayout(w); h->setContentsMargins(0, 0, 0, 0); h->setSpacing(spacing);
    for (QWidget *x : widgets) h->addWidget(x);
    h->addStretch(1);
    return w;
}
}

SetupWizard::SetupWizard(const QString &ngxDir, QWidget *parent)
    : QDialog(parent), m_ngxDir(ngxDir), m_net(new QNetworkAccessManager(this)), m_picture(QImage(":/setup/charge.jpg").convertToFormat(QImage::Format_RGBA8888)) {
    setWindowTitle(tr("Set up DLSS 5 Live Flow"));
    setWindowFlags(Qt::Window);
    setStyleSheet(appStyleSheet());
    setMinimumSize(900, 640);
    QSize size(1280, 860);
    if (const QScreen *s = QGuiApplication::primaryScreen()) size = size.boundedTo(s->availableSize());
    m_wineList = findRunners();
    checkSr();
    m_feed.setSingleShot(true); m_feed.setInterval(33); // about 30 frames a second are enough to see it live
    connect(&m_feed, &QTimer::timeout, this, &SetupWizard::feedTest);
    m_stall.setSingleShot(true); m_stall.setInterval(60000);
    connect(&m_stall, &QTimer::timeout, this, [this] { failTest(tr("The network did not answer within 60 s.")); });

    auto *outer = new QHBoxLayout(this); outer->setContentsMargins(0, 0, 0, 0); outer->setSpacing(0);
    auto *side = new QFrame; side->setObjectName("sidebar"); side->setFixedWidth(320);
    auto *sv = new QVBoxLayout(side); sv->setContentsMargins(0, 0, 0, 0); sv->setSpacing(0);
    sv->addWidget(appHeader(devicePixelRatioF()));
    m_intro = textLabel({}, "muted", true);
    m_intro->setContentsMargins(28, 0, 24, 28);
    sv->addWidget(m_intro);
    const QString names[] = {tr("DLSS 5 network"), tr("Wine or Proton"), tr("Super Resolution"), tr("NVK driver"), tr("Test")};
    for (int i = 0; i < StepCount; i++) {
        auto *b = new StageBar(names[i]); b->setObjectName(QString("step%1").arg(i));
        connect(b, &QAbstractButton::clicked, this, [this, i] { go(i); });
        m_bars << b; sv->addWidget(b);
    }
    m_bars.last()->setLast(true);
    sv->addStretch();
    outer->addWidget(side);

    auto *right = new QVBoxLayout; right->setContentsMargins(0, 0, 0, 0); right->setSpacing(0);
    m_pages = new QStackedWidget;
    QWidget *driver = new NvkPanel(NvkBuilder::instance(), {}, "display");
    for (QWidget *body : {buildNetwork(), buildWine(), buildSuperRes(), driver, buildTest()}) { // by Step
        auto *scroll = new QScrollArea; scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame);
        auto *page = new QWidget; page->setObjectName("page");
        auto *v = new QVBoxLayout(page); v->setContentsMargins(48, 52, 48, 24);
        v->addLayout(upTo(body, kColumn)); v->addStretch(1);
        scroll->setWidget(page);
        m_pages->addWidget(scroll);
    }
    right->addWidget(m_pages, 1);
    m_cancel = pushButton(tr("Cancel"), "quiet", "cancel");
    m_back = pushButton(tr("Back"), "", "back"); m_back->setMinimumHeight(52); m_back->setMinimumWidth(100);
    m_next = pushButton(tr("Continue"), "primary", "next"); m_next->setMinimumWidth(150);
    m_open = pushButton(tr("Open Live Flow"), "primary", "finish");
    auto *foot = new QHBoxLayout; foot->setContentsMargins(40, 16, 48, 40); foot->setSpacing(12);
    foot->addWidget(m_cancel); foot->addStretch(1); foot->addWidget(m_back); foot->addWidget(m_next); foot->addWidget(m_open);
    right->addLayout(foot);
    outer->addLayout(right, 1);
    connect(m_cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_back, &QPushButton::clicked, this, [this] { go(beside(-1)); });
    connect(m_next, &QPushButton::clicked, this, &SetupWizard::next);
    connect(m_open, &QPushButton::clicked, this, &QDialog::accept);
    resize(size);
    connect(NvkBuilder::instance(), &NvkBuilder::changed, this, &SetupWizard::refresh);
    NvkBuilder::instance()->detect();
    setFocusPolicy(Qt::ClickFocus); setFocus(); // no button looks picked when the window opens
    refresh();
}

SetupWizard::~SetupWizard() { stopTest(); }

SetupWizard::Job SetupWizard::job() {
    Job j{new QWidget, textLabel({}, "lead"), textLabel({}, "lead"), new Progress};
    auto *v = new QVBoxLayout(j.box); v->setContentsMargins(0, 0, 0, 0); v->setSpacing(14);
    auto *h = new QHBoxLayout; h->addWidget(j.text); h->addStretch(1); h->addWidget(j.percent);
    v->addLayout(h); v->addWidget(j.bar);
    return j;
}

void SetupWizard::showJob(const Job &j, bool visible, const QString &text, int percent) {
    j.box->setVisible(visible); j.text->setText(text);
    j.percent->setText(percent < 0 ? QString() : QString("%1%").arg(percent)); j.bar->setValue(percent);
}

SetupWizard::Result SetupWizard::result() {
    auto *tick = new QLabel; tick->setPixmap(checkMark(devicePixelRatioF())); tick->setFixedSize(30, 30);
    auto *texts = new QWidget;
    auto *v = new QVBoxLayout(texts); v->setContentsMargins(0, 0, 0, 0); v->setSpacing(2);
    Result r{nullptr, textLabel({}, "strong"), textLabel({}, "muted")};
    v->addWidget(r.title); v->addWidget(r.note);
    r.box = row({tick, texts}, 16);
    return r;
}

QWidget *SetupWizard::buildNetwork() {
    auto *page = new QWidget;
    auto *v = stepPage(page, m_dllTitle, {}, textLabel(tr("The file nvngx_dlssnr.dll, which processes the game's image. It comes from the app's releases and is checked before it is installed."), "lead", true));
    m_dllStatus = textLabel({}, "error", true); m_dllStatus->setObjectName("dllStatus");
    m_dllDownload = pushButton(tr("Download"), "primary", "dllDownload"); m_dllDownload->setMinimumWidth(150);
    m_dllOffer = row({m_dllDownload}, 0);
    m_dllJob = job(); m_dllDone = result();
    auto *file = pushButton(tr("Choose file")), *folder = pushButton(tr("Choose folder"));
    m_dllOwn = row({textLabel(tr("Already have the file on this computer?"), "muted"), file, folder}, 12);
    for (QWidget *w : {static_cast<QWidget *>(m_dllStatus), m_dllOffer, m_dllJob.box, m_dllDone.box, m_dllOwn}) v->addWidget(w);
    v->addWidget(textLabel(tr("DLSS Super Resolution is optional and has a step of its own, after Wine or Proton."), "note", true));
    connect(m_dllDownload, &QPushButton::clicked, this, &SetupWizard::downloadNetwork);
    connect(file, &QPushButton::clicked, this, [this] {
        const QString f = QFileDialog::getOpenFileName(this, "nvngx_dlssnr.dll", QDir::homePath(), "DLL (*.dll)");
        if (!f.isEmpty()) chooseDll(f);
    });
    connect(folder, &QPushButton::clicked, this, [this] {
        const QString d = QFileDialog::getExistingDirectory(this, tr("DLSS 5 folder"), QDir::homePath());
        if (!d.isEmpty()) chooseDll(d);
    });
    return page;
}

QWidget *SetupWizard::buildWine() {
    auto *page = new QWidget;
    QLabel *title;
    auto *v = stepPage(page, title, tr("Choose the Wine or Proton"), textLabel(tr("NVIDIA's network runs inside it. The app prepares a prefix of its own and leaves your games alone."), "lead", true));
    m_wineOptions = new QWidget;
    auto *list = new QVBoxLayout(m_wineOptions); list->setContentsMargins(0, 0, 0, 0); list->setSpacing(10);
    for (int i = 0; i < m_wineList.size(); i++) {
        auto *o = new Option(m_wineList[i].label, m_wineList[i].native() ? tr("Nothing to install or prepare. Still being tested.") : hasDxvkNvapi(m_wineList[i]) ? tr("Can also run DLSS Super Resolution.") : tr("Works, but without DLSS Super Resolution."));
        o->setObjectName(QString("wine%1").arg(i)); o->setChecked(i == m_wine);
        connect(o, &QAbstractButton::toggled, this, [this, i](bool on) {
            if (!on || i == m_wine) return;
            m_wine = i; m_prefix = State::Idle; m_test = State::Idle; // both belong to the other one
            checkSr();
            refresh();
        });
        list->addWidget(o);
    }
    v->addWidget(m_wineOptions);
    m_wineJob = job(); v->addWidget(m_wineJob.box);
    m_wineStatus = textLabel(m_wineList.isEmpty() ? tr("No Wine/Proton found. Install Proton (Steam) or the wine package.") : QString(), "error", true);
    m_wineStatus->setObjectName("wineStatus");
    v->addWidget(m_wineStatus);
    return page;
}

QWidget *SetupWizard::buildSuperRes() {
    auto *page = new QWidget;
    auto *v = stepPage(page, m_srTitle, {}, textLabel(tr("NVIDIA's DLSS Super Resolution. With it the network runs at a lower resolution and the image comes back to the window's size."), "lead", true));
    m_srStatus = textLabel({}, "error", true); m_srStatus->setObjectName("srStatus");
    m_srDownload = pushButton(tr("Download"), "primary", "srDownload"); m_srDownload->setMinimumWidth(150);
    m_srOffer = row({m_srDownload, textLabel(tr("About 60 MB, from NVIDIA's public SDK on GitHub"), "muted")}, 20);
    m_srJob = job(); m_srDone = result();
    m_srNoProton = new QWidget; m_srNoProton->setObjectName("srNoProton");
    auto *n = new QVBoxLayout(m_srNoProton); n->setContentsMargins(0, 0, 0, 0); n->setSpacing(18);
    auto *change = pushButton(tr("Back to Wine or Proton"));
    n->addWidget(textLabel(tr("Super Resolution needs a Proton, and you chose one that cannot run it. Switch to a Proton or go on without Super Resolution."), "lead", true));
    n->addWidget(row({change}, 0));
    m_srOptional = textLabel(tr("This step is optional. You can also download it later, in the app's Super Resolution stage."), "note", true);
    for (QWidget *w : {static_cast<QWidget *>(m_srStatus), m_srOffer, m_srJob.box, m_srDone.box, m_srNoProton, static_cast<QWidget *>(m_srOptional)}) v->addWidget(w);
    connect(m_srDownload, &QPushButton::clicked, this, &SetupWizard::downloadSr);
    connect(change, &QPushButton::clicked, this, [this] { go(Wine); });
    return page;
}

QWidget *SetupWizard::buildTest() {
    auto *page = new QWidget;
    m_testLead = textLabel({}, "lead", true);
    auto *v = stepPage(page, m_testTitle, {}, m_testLead, 22);
    auto *figure = new QVBoxLayout; figure->setSpacing(8);
    m_compare = new Compare; m_compare->setObjectName("compare"); m_compare->setBefore(m_picture);
    figure->addLayout(upTo(m_compare, kColumn));
    figure->addWidget(textLabel(tr("Image: %1").arg("Charge, (CC) Blender Foundation, studio.blender.org, CC BY 4.0"), "credit", true));
    v->addLayout(figure);
    m_testStatus = textLabel({}, "error", true); m_testStatus->setObjectName("testStatus");
    m_testJob = job(); m_testDone = result();
    m_again = pushButton(tr("Test again"), "", "again");
    auto *line = new QHBoxLayout; line->addWidget(m_testDone.box, 1); line->addWidget(m_testStatus, 1); line->addWidget(m_again);
    v->addWidget(m_testJob.box); v->addLayout(line);
    connect(m_again, &QPushButton::clicked, this, &SetupWizard::startTest);
    return page;
}

QString SetupWizard::winePath() const { return wine().wineBin; }
int SetupWizard::step() const { return m_pages->currentIndex(); }

void SetupWizard::refresh() {
    using S = State;
    const int cur = step();
    const bool busy = m_network == S::Busy || m_prefix == S::Busy || m_sr == S::Busy;
    const bool proton = wine().native() ? nativeSrBuilt() : hasDxvkNvapi(wine()), sr = proton && m_sr == S::Done;
    const NvkPatch nvk = NvkBuilder::instance()->patch();
    m_needsNvk = m_needsNvk || nvk == NvkPatch::Missing || nvk == NvkPatch::Outdated;
    const bool compiling = NvkBuilder::instance()->busy(), driver = nvk == NvkPatch::Current;
    m_intro->setText(m_needsNvk ? tr("First time here? Five steps, done only once.") : tr("First time here? Four steps, done only once."));
    const QString version = tr("Version %1");
    const int percent = m_percent < 100 ? m_percent : -1;

    // 1: the network
    m_dllTitle->setText(m_network == S::Done ? tr("DLSS 5 network ready") : tr("Download the DLSS 5 network"));
    m_dllStatus->setVisible(m_network == S::Error);
    m_dllOffer->setVisible(m_network == S::Idle || m_network == S::Error);
    showJob(m_dllJob, m_network == S::Busy, percent < 0 ? tr("Checking and installing the DLSS 5 network") : tr("Downloading the DLSS 5 network"), percent);
    m_dllDone.box->setVisible(m_network == S::Done);
    m_dllDone.title->setText(tr("Network installed")); m_dllDone.note->setText(tr("nvngx_dlssnr.dll, version %1").arg(m_dllVersion));
    m_dllOwn->setVisible(m_network != S::Busy);
    // 2: Wine
    m_wineOptions->setEnabled(m_prefix != S::Busy);
    showJob(m_wineJob, m_prefix == S::Busy, tr("Preparing the Wine prefix. It may take a minute."));
    m_wineStatus->setVisible(m_wineList.isEmpty() || m_prefix == S::Error);
    // 3: Super Resolution
    m_srTitle->setText(sr ? tr("Super Resolution ready") : proton ? tr("Download Super Resolution") : tr("Super Resolution"));
    m_srStatus->setVisible(proton && m_sr == S::Error);
    m_srOffer->setVisible(proton && (m_sr == S::Idle || m_sr == S::Error));
    showJob(m_srJob, m_sr == S::Busy, tr("Downloading DLSS Super Resolution"), m_percent);
    m_srDone.box->setVisible(sr);
    m_srDone.title->setText(tr("Super Resolution installed")); m_srDone.note->setText(tr("Version %1. Turn it on in the app's Super Resolution stage.").arg(m_srVersion));
    m_srNoProton->setVisible(!proton);
    m_srOptional->setVisible(m_srOffer->isVisibleTo(m_srOffer->parentWidget()));
    // 4: the test
    m_testTitle->setText(m_test == S::Done ? tr("All set!") : m_test == S::Error ? tr("The test did not pass") : tr("Testing on your GPU"));
    m_testLead->setText(m_test == S::Done ? tr("Drag the divider to see what the network changes in the picture.")
                                          : tr("The scene goes through the network in real time, to confirm that everything works."));
    showJob(m_testJob, m_test == S::Busy, tr("%1 passes of the network on your GPU").arg(kTestPasses));
    m_testStatus->setVisible(m_test == S::Error);
    m_testDone.box->setVisible(m_test == S::Done);
    m_testDone.title->setText(tr("The test passed"));
    showSpeed();
    m_again->setVisible(m_test == S::Done || m_test == S::Error);

    const bool done[] = {m_network == S::Done, m_prefix == S::Done, sr, driver, m_test == S::Done};
    const bool reachable[] = {true, done[Network], done[Network] && done[Wine], done[Network] && done[Wine], m_test == S::Done};
    const QString values[] = {
        m_network == S::Done ? version.arg(m_dllVersion) : m_network == S::Busy ? tr("Downloading") : tr("To download"),
        m_prefix == S::Done ? wine().label : m_prefix == S::Busy ? tr("Preparing") : tr("To choose"),
        sr ? version.arg(m_srVersion) : m_sr == S::Busy ? tr("Downloading") : m_test == S::Done || cur == Test ? tr("Without it") : tr("Optional"),
        driver ? tr("Ready") : compiling ? tr("Compiling") : tr("Needs the patch"),
        m_test == S::Done ? tr("Passed") : m_test == S::Busy ? tr("Testing") : m_test == S::Error ? tr("Failed") : tr("Comes last")};
    for (int i = 0; i < StepCount; i++) {
        m_bars[i]->setValue(values[i]); m_bars[i]->setActive(done[i] && (i == Network || done[Wine])); // not ahead of the steps before it
        m_bars[i]->setVisible(i != Driver || m_needsNvk);
        m_bars[i]->setChecked(i == cur);
        m_bars[i]->setEnabled(i == cur || (reachable[i] && !busy));
    }
    const bool skip = (cur == SuperRes && !sr && m_sr != S::Busy) || (cur == Driver && !driver && !compiling);
    m_back->setVisible(cur > 0); m_back->setEnabled(!busy);
    m_next->setVisible(cur != Test); m_open->setVisible(cur == Test); m_open->setEnabled(m_test == S::Done);
    m_next->setText(skip ? tr("Skip") : tr("Continue"));
    m_next->setEnabled(!busy && (cur != Network || done[Network]) && (cur != Wine || !m_wineList.isEmpty()) && (cur != Driver || !compiling));
    const char *kind = skip && (proton || cur == Driver) ? "big" : "primary"; // the green button is the download's
    if (m_next->property("kind").toString() != kind) { m_next->setProperty("kind", kind); m_next->style()->unpolish(m_next); m_next->style()->polish(m_next); }
}

void SetupWizard::showSpeed() {
    m_testDone.note->setText(tr("Live on your GPU: %1 passes, %2 ms per frame at best").arg(kTestPasses).arg(QLocale().toString(m_ms, 'f', 1)));
}

void SetupWizard::go(int to) {
    if (to == step()) { refresh(); return; }
    if (step() == Test) stopTest();
    m_pages->setCurrentIndex(to);
    if (to == Test) startTest();
    refresh();
}

void SetupWizard::next() {
    if (!m_next->isEnabled()) return;
    if (step() == Wine && m_prefix != State::Done) { prepareWine(); return; }
    if (step() < Test) go(beside(1));
}

int SetupWizard::beside(int by) const {
    const int to = step() + by;
    return to == Driver && !m_needsNvk ? to + by : to;
}

void SetupWizard::done(int result) { stopTest(); QDialog::done(result); }

// The picture and its result fit the window: smaller in a short one, instead of scrolling them apart.
void SetupWizard::resizeEvent(QResizeEvent *e) {
    QDialog::resizeEvent(e);
    m_compare->setMaximumWidth(qBound(420, (height() - 430) * 16 / 9, kColumn));
}

bool SetupWizard::chooseDll(const QString &path) {
    const NgxInstall r = installNgxDll(path, m_ngxDir);
    if (r.ok) found(r.path, "manual"); // picked by hand: no updater for this one
    else { m_dll.clear(); m_origin.clear(); m_network = State::Error; m_dllStatus->setText(r.message); refresh(); }
    return r.ok;
}

void SetupWizard::found(const QString &dll, const QString &origin) {
    m_dll = dll; m_origin = origin; m_dllVersion = dllFileVersion(dll);
    m_network = State::Done; m_test = State::Idle; // another network: tested again
    refresh();
}

void SetupWizard::downloadNetwork() {
    m_network = State::Busy; m_percent = 0; refresh();
    QPointer<SetupWizard> guard(this); // the setup may be cancelled mid-download
    auto failed = [this](const QString &why) { m_network = State::Error; m_dllStatus->setText(why); refresh(); };
    fetchNrRelease([this, guard, failed](NrRelease rel) {
        if (!guard) return;
        if (!rel.ok) return failed(rel.error);
        installNrRelease(rel, m_ngxDir, [this, guard, failed](bool ok, const QString &msg) {
            if (!guard) return;
            if (!ok) return failed(msg);
            found(m_ngxDir + "/nvngx_dlssnr.dll", "downloaded");
        }, [this, guard](int percent) { if (guard && percent != m_percent) { m_percent = percent; refresh(); } });
    });
}

void SetupWizard::checkSr() {
    m_srVersion = srFileVersion(srDllDir(), wine().native());
    m_sr = m_srVersion.isEmpty() ? State::Idle : State::Done;
}

void SetupWizard::downloadSr() {
    m_sr = State::Busy; m_percent = 0; refresh();
    // m_net goes with this window, and the download with it
    downloadSrFile(m_net, srDllDir(), wine().native(), [this](int percent) { if (percent != m_percent) { m_percent = percent; refresh(); } }, [this](bool ok, const QString &err) {
        m_sr = ok ? State::Done : State::Error;
        if (ok) m_srVersion = srFileVersion(srDllDir(), wine().native());
        else m_srStatus->setText(tr("Could not download DLSS Super Resolution: ") + err);
        refresh();
    });
}

// Creates the prefix, then goes to the next step. wineboot can take minutes: never on the GUI thread.
void SetupWizard::prepareWine() {
    m_prefix = State::Busy; refresh();
    using Prefix = std::pair<bool, QString>;
    auto *watch = new QFutureWatcher<Prefix>(this);
    connect(watch, &QFutureWatcher<Prefix>::finished, this, [this, watch] {
        watch->deleteLater();
        const auto [ok, err] = watch->result();
        m_prefix = ok ? State::Done : State::Error;
        m_wineStatus->setText(err);
        refresh();
        if (ok && step() == Wine) go(SuperRes);
    });
    watch->setFuture(QtConcurrent::run([wine = wine()] {
        QString err;
        const bool ok = wine.native() || prepareWinePrefix(wine, defaultPrefixPath(), "/usr/lib/nvidia/wine", &err);
        return Prefix{ok, err};
    }));
}

// The picture through the network, again and again while the page is open: what the app does with a game's frames.
void SetupWizard::startTest() {
    stopTest();
    const int run = m_run;
    m_test = State::Busy; m_ms = 0; m_compare->setAfter({}); refresh();
    auto start = [this] {
        m_worker = std::make_unique<WorkerClient>();
        connect(m_worker.get(), &WorkerClient::started, this, &SetupWizard::feedTest);
        connect(m_worker.get(), &INetWorker::failed, this, [this, run = m_run](const QString &why) { if (run == m_run) failTest(why); }, Qt::QueuedConnection); // it deletes the sender
        connect(m_worker.get(), &INetWorker::result, this, [this](const QImage &img, float ms) {
            m_stall.stop();
            m_ms = m_ms > 0 ? qMin<double>(m_ms, ms) : ms;
            m_compare->setAfter(img);
            if (m_test == State::Done) showSpeed(); else { m_test = State::Done; refresh(); }
            m_feed.start();
        });
        m_stall.start();
        const QString err = startWorker();
        if (!err.isEmpty()) failTest(err);
    };
    if (m_arch || startNetwork) { start(); return; }
    using Gpu = std::pair<unsigned, QString>;
    auto *watch = new QFutureWatcher<Gpu>(this); // nvidia-smi can take its time
    connect(watch, &QFutureWatcher<Gpu>::finished, this, [this, watch, run, start] {
        watch->deleteLater();
        const auto [arch, err] = watch->result();
        if (run != m_run) return;
        m_arch = arch;
        if (arch) start(); else failTest(err);
    });
    watch->setFuture(QtConcurrent::run([] { QString err; const unsigned a = detectGpuArch(&err); return Gpu{a, err}; }));
}

QString SetupWizard::startWorker() {
    if (startNetwork) return startNetwork(*m_worker);
    const QString exe = wine().native() ? nativeWorkerPath() : workerExePath();
    if (exe.isEmpty()) return tr("The network process (nvngx.dll.exe) was not found next to the app.");
    return m_worker->start(wine(), workerEnvironment(defaultPrefixPath(), m_arch), exe, m_dll, m_picture.size()) ? QString() : tr("Could not start the network process.");
}

void SetupWizard::feedTest() {
    if (!m_worker) return;
    LfNetParams p{1.0f, 0.5f, 1.0f, -1.0f, 1, 1, 0, kTestPasses}; // the Natural look
    if (m_worker->submit(m_picture, {}, p, m_test != State::Done)) m_stall.start();
}

void SetupWizard::stopTest() {
    ++m_run;
    m_feed.stop(); m_stall.stop();
    if (m_worker) { disconnect(m_worker.get(), nullptr, this, nullptr); m_worker.reset(); }
    if (m_test == State::Busy) m_test = State::Idle;
}

void SetupWizard::failTest(const QString &why) {
    stopTest();
    m_test = State::Error;
    m_testStatus->setText(why);
    m_compare->setAfter({});
    refresh();
}

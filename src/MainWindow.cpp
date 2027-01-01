#include "MainWindow.h"
#include <QSignalBlocker>
#include <QPointer>
#include <QFile>
#include <QFileInfo>
#include <QTimer>
#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QProcess>
#include "AnrSdk.h"
#include "Desktop.h"
#include "DlssgOpen.h"
#include <QScreen>
#include <QJsonObject>
#include <QJsonDocument>
#include "Style.h"
#include "NgxDll.h"
#include "NvkPanel.h"
#include "OptiPanel.h"
#include "WineEnv.h"
#include "AboutDialog.h"
#include "Language.h"
#include <QToolButton>
#include <QFileDialog>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QStandardPaths>
#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QGridLayout>
#include <QLocale>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStyle>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QSlider>
#include <QSystemTrayIcon>

namespace {
QString custom() { return MainWindow::tr("Custom"); } // the look once the sliders moved away from every preset
// The look buttons show these translated names; their data keeps the English key that settings store.
QString lookDisplay(const QString &key, bool brief = false) {
    if (key == QLatin1String("Faithful")) return MainWindow::tr("Faithful");
    if (key == QLatin1String("Natural")) return MainWindow::tr("Natural");
    if (key == QLatin1String("Strong / Cinematic")) return brief ? MainWindow::tr("Strong") : MainWindow::tr("Strong / Cinematic");
    if (key == QLatin1String("Extreme / Overdrive")) return brief ? MainWindow::tr("Extreme") : MainWindow::tr("Extreme / Overdrive");
    return custom();
}
QString srModeName(int percent) {
    switch (percent) {
    case 33: return MainWindow::tr("Ultra Performance");
    case 50: return MainWindow::tr("Performance");
    case 58: return MainWindow::tr("Balanced");
    case 67: return MainWindow::tr("Quality");
    default: return "DLAA"; // NVIDIA's abbreviation, stays as it is
    }
}
QString engineName(const QString &engine) {
    return engine == "dlss" ? QStringLiteral("NVIDIA DLSS FG") : engine == "fsr" ? QStringLiteral("AMD FSR 3.1 FG") : engine == "anr" ? QStringLiteral("ANR FG") : QStringLiteral("FLOW MFG");
}
QString srEngineName(const QString &engine) {
    return engine == "anr" ? QStringLiteral("ANR SR") : engine == "detail" ? QCoreApplication::translate("MainWindow", "Original detail") : QStringLiteral("NVIDIA DLSS SR");
}
QString number(double v, int decimals) { return QLocale().toString(v, 'f', decimals); } // in the app's language
// One setting: its name at the left, the control at the right edge.
QWidget *field(const QString &name, QWidget *control, int width = 230) {
    auto *w = new QWidget; w->setMinimumHeight(44);
    auto *h = new QHBoxLayout(w); h->setContentsMargins(0, 0, 0, 0); h->setSpacing(20);
    auto *label = new QLabel(name); label->setBuddy(control);
    control->setAccessibleName(name);
    h->addWidget(label); h->addStretch(1);
    if (qobject_cast<QComboBox *>(control)) {
        control->setMaximumWidth(width); control->setMinimumWidth(qMin(width, 170));
        control->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        h->addWidget(control, 1000); // up to its width
    } else h->addWidget(control);
    return w;
}
// One day-to-day setting of the home page.
QWidget *homeRow(const QString &name, QWidget *control) {
    auto *w = new QWidget; w->setMinimumHeight(84);
    auto *h = new QHBoxLayout(w); h->setContentsMargins(0, 20, 0, 20); h->setSpacing(24);
    auto *label = new QLabel(name); label->setBuddy(control); label->setFixedWidth(150); label->setWordWrap(true);
    h->addWidget(label); h->addWidget(control, 1000); h->addStretch(1);
    return w;
}
// A stage's page: its name, what the stage does, then what the caller adds.
QVBoxLayout *stagePage(QWidget *page, const QString &title, const QString &what) {
    auto *v = new QVBoxLayout(page); v->setContentsMargins(0, 0, 0, 0); v->setSpacing(28);
    auto *head = new QVBoxLayout; head->setSpacing(8);
    head->addWidget(textLabel(title, "title")); head->addWidget(textLabel(what, "note", true));
    v->addLayout(head);
    return v;
}
// A row of buttons after a line that says what they are about.
QLayout *buttonRow(QLabel *about, const QList<QPushButton *> &buttons) {
    auto *h = new Flow(12);
    h->addWidget(about);
    for (QPushButton *b : buttons) h->addWidget(b);
    return h;
}
Slider *slider(const char *name, int lo, int hi) {
    auto *s = new Slider;
    s->setObjectName(name); s->setRange(lo, hi);
    return s;
}
template <class T> T *named(T *w, const char *name, const QString &tip = {}) { w->setObjectName(name); w->setToolTip(tip); return w; }
}

MainWindow::MainWindow(LiveFlow *lf, const QString &settingsFile, const QString &ngxDir, QWidget *parent)
    : QWidget(parent), m_lf(lf), m_file(settingsFile),
      m_ngxDir(ngxDir.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/ngx" : ngxDir),
      m_s(Settings::load(settingsFile)) {
    setWindowTitle("DLSS 5 Live Flow");
    setAttribute(Qt::WA_StyledBackground);
    setStyleSheet(appStyleSheet());
    setMinimumSize(820, 640);
    QSize size(1280, 800);
    if (const QScreen *s = QGuiApplication::primaryScreen()) size = size.boundedTo(s->availableSize());
    resize(size);
    m_saveSoon.setSingleShot(true); m_saveSoon.setInterval(300);
    connect(&m_saveSoon, &QTimer::timeout, this, &MainWindow::save);

    auto *outer = new QHBoxLayout(this); outer->setContentsMargins(0, 0, 0, 0); outer->setSpacing(0);
    outer->addWidget(buildSidebar());
    auto *right = new QVBoxLayout; right->setContentsMargins(0, 0, 0, 0); right->setSpacing(0);
    m_error = textLabel({}, "error", true); m_error->setObjectName("error"); m_error->setContentsMargins(48, 32, 48, 0); m_error->hide();
    m_notice = textLabel({}, "", true); m_notice->setObjectName("notice"); m_notice->setContentsMargins(44, 14, 48, 14); m_notice->hide();
    m_nvkNotice = new QFrame; m_nvkNotice->setObjectName("nvkNotice"); m_nvkNotice->hide();
    auto *notice = new QHBoxLayout(m_nvkNotice); notice->setContentsMargins(44, 14, 48, 14); notice->setSpacing(20);
    m_nvkNoticeText = textLabel({}, "", true);
    auto *fix = pushButton(tr("Fix it"), "", "nvkFix");
    connect(fix, &QPushButton::clicked, this, [this] { showPage(Driver); });
    notice->addWidget(m_nvkNoticeText, 1); notice->addWidget(fix);
    m_pages = new QStackedWidget;
    right->addWidget(m_nvkNotice); right->addWidget(m_notice); right->addWidget(m_error); right->addWidget(m_pages, 1);
    outer->addLayout(right, 1);
    for (QWidget *body : {buildHome(), buildCapture(), buildNetwork(), buildSuperRes(), buildFrameGen(), buildDisplay(), buildPreferences(), buildDriver(), static_cast<QWidget *>(new OptiPanel)}) { // by Page
        auto *scroll = new QScrollArea; scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame);
        auto *page = new QWidget; page->setObjectName("page");
        auto *v = new QVBoxLayout(page); v->setContentsMargins(48, 52, 48, 40);
        v->addLayout(upTo(body, 1080)); v->addStretch(1); // no wider than reads well
        scroll->setWidget(page);
        m_pages->addWidget(scroll);
    }
    wire();
    m_bars[Home]->setChecked(true);
    setFocusPolicy(Qt::ClickFocus); setFocus(); // no button looks picked when the window opens

    connect(m_lf, &LiveFlow::stateChanged, this, &MainWindow::showState);
    connect(m_lf, &LiveFlow::pausedChanged, this, [this] { m_fps = -1; refresh(); });
    connect(m_lf, &LiveFlow::targetClass, this, &MainWindow::onTargetClass);
    connect(m_lf, &LiveFlow::stats, this, [this](double fps, double ms, QSize, double shown) {
        m_fps = fps; m_netMs = ms; m_shownFps = qMax(fps, shown); // shown counts nothing without a generator
        refresh();
    });
    connect(m_lf, &LiveFlow::restoreTokenChanged, this, [this](const QByteArray &t) { m_s.restoreToken = t; save(); });
    auto *nvk = NvkBuilder::instance();
    connect(nvk, &NvkBuilder::changed, this, &MainWindow::showDriver);
    connect(nvk, &NvkBuilder::driverChanged, this, [this] { m_lf->driverChanged(); restartIfOn(); });
    connect(m_pages, &QStackedWidget::currentChanged, this, &MainWindow::showDriver);
    showDriver();
    nvk->detect();
    showState(m_lf->state(), {}); // a window made again (another language) while Live Flow runs

    makeTray();
    if (!m_tray) { // started with the session: the desktop may bring its tray up after the app
        auto *t = new QTimer(this);
        connect(t, &QTimer::timeout, this, [this, t, tries = 0]() mutable {
            makeTray();
            if (m_tray && m_wantsTray && isMinimized()) hide();
            if (m_tray || ++tries == 60) t->deleteLater();
        });
        t->start(2000);
    }
}

void MainWindow::makeTray() {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) return;
    m_tray = new QSystemTrayIcon(appIcon(), this);
    auto *menu = new QMenu(this);
    menu->addAction(tr("Turn on/off"), this, &MainWindow::toggle);
    menu->addAction(tr("Open"), this, &MainWindow::bringUp);
    menu->addAction(tr("Quit"), qApp, &QApplication::quit);
    m_tray->setContextMenu(menu);
    m_tray->setToolTip("DLSS 5 Live Flow");
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
        if (r == QSystemTrayIcon::Trigger) { if (isVisible()) hide(); else bringUp(); }
    });
    m_tray->show();
}

// Name, on/off and state, then home and the stages in the frame's order, then the menu.
QWidget *MainWindow::buildSidebar() {
    auto *side = new QFrame; side->setObjectName("sidebar"); side->setFixedWidth(320);
    auto *v = new QVBoxLayout(side); v->setContentsMargins(0, 0, 0, 0); v->setSpacing(0);
    v->addWidget(appHeader(devicePixelRatioF()));
    auto *power = new QVBoxLayout; power->setContentsMargins(28, 0, 24, 26); power->setSpacing(12);
    m_onOff = pushButton(tr("Turn on"), "primary", "onOff");
    m_status = textLabel(tr("Off"), "muted"); m_status->setObjectName("status");
    power->addWidget(m_onOff); power->addWidget(m_status);
    v->addLayout(power);
    const QString names[] = {tr("Home"), tr("Capture"), tr("DLSS 5 network"), tr("Super Resolution"), tr("Frame generation"), tr("Display"), tr("Settings"), tr("NVK driver"), "OptiScaler"};
    // The stages scroll in a window too low for them; Settings, below, is always in sight.
    auto *stages = new QWidget; stages->setObjectName("stages");
    auto *sv = new QVBoxLayout(stages); sv->setContentsMargins(0, 0, 0, 0); sv->setSpacing(0);
    auto *scroll = new QScrollArea; scroll->setObjectName("stagesScroll"); scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff); scroll->setFocusPolicy(Qt::NoFocus);
    v->addWidget(scroll, 1);
    auto *group = new QButtonGroup(side); // one page at a time, though the bars have two parents
    for (int i = 0; i < PageCount; i++) {
        auto *b = new StageBar(names[i], i == Home || i == Preferences || i == Driver || i == InGame); b->setObjectName(QString("bar%1").arg(i));
        connect(b, &QAbstractButton::toggled, this, [this, i](bool on) { if (on) m_pages->setCurrentIndex(i); });
        m_bars << b;
        group->addButton(b);
        if (i == Driver || i == InGame) sv->insertWidget(sv->indexOf(m_bars[Home]) + 1, b); // about the computer or the games, not a stage
        else (i == Preferences ? v : sv)->addWidget(b);
        if (i == Home) sv->addSpacing(12);
    }
    sv->addStretch();
    scroll->setWidget(stages);
    m_bars[Display]->setLast(true);
    connect(m_bars[Preferences], &QAbstractButton::toggled, this, [this](bool on) { if (on) { fillRunners(); m_prefixNote->hide(); refresh(); } }); // a Proton may have been installed meanwhile
    auto *foot = new QHBoxLayout; foot->setContentsMargins(14, 12, 24, 16);
    auto *keys = textLabel(tr("Ctrl+Alt+L turns it on and off"), "note");
    keys->setToolTip(tr("From anywhere, also in a game."));
    foot->addWidget(appMenuButton()); foot->addStretch(1); foot->addWidget(keys);
    v->addLayout(foot);
    return side;
}

QWidget *MainWindow::buildHome() {
    auto *page = new QWidget;
    auto *v = new QVBoxLayout(page); v->setContentsMargins(0, 0, 0, 0); v->setSpacing(44);
    auto *head = new QVBoxLayout; head->setSpacing(14);
    m_headline = textLabel({}, "", true); m_headline->setObjectName("headline");
    m_sub = textLabel({}, "lead", true); m_sub->setObjectName("homeSub");
    head->addWidget(m_headline); head->addLayout(upTo(m_sub, 640));
    v->addLayout(head);

    auto *window = new QWidget;
    auto *wl = new Flow(8, 8, window);
    m_homeWindow = pushButton(tr("Change window"), "", "homeChangeWindow");
    m_homeScreen = new QLabel(tr("Whole screen"));
    wl->addWidget(m_homeWindow); wl->addWidget(m_homeScreen);
    m_homeLook = named(new Choices, "homeLook");
    for (const auto &l : looks()) m_homeLook->addItem(lookDisplay(l.first, true), l.first);
    m_homeFg = named(new Choices, "homeFg");
    m_homeFg->addItem(tr("None"), 1);
    for (int i = 2; i <= 6; i++) m_homeFg->addItem(QString("x%1").arg(i), i);
    m_homeHud = named(new Toggle, "homeHud");
    auto *rows = new QVBoxLayout; rows->setSpacing(0);
    for (auto [name, w] : {std::pair<QString, QWidget *>{tr("Game window"), window}, {tr("Look"), m_homeLook},
                           {tr("Generated frames"), m_homeFg}, {tr("HUD in the game"), m_homeHud}}) {
        w->setAccessibleName(name);
        rows->addWidget(rule()); rows->addWidget(homeRow(name, w));
    }
    rows->addWidget(rule());
    v->addLayout(rows);
    return page;
}

QWidget *MainWindow::buildCapture() {
    auto *page = new QWidget;
    auto *v = stagePage(page, tr("Capture"), tr("The image that enters the flow. KDE asks which window to use the first time."));
    m_mode = named(new Combo, "mode");
    m_mode->addItem(tr("Single window")); m_mode->addItem(tr("Whole screen"));
    auto *change = pushButton(tr("Change window"), "", "changeWindow");
    change->setToolTip(tr("Forgets the chosen window: KDE asks again on the next start."));
    connect(change, &QPushButton::clicked, this, &MainWindow::forgetWindow);
    m_windowField = field(tr("Chosen window"), change);
    // Whole screen: which monitor (Auto = the primary, whichever it is at start)
    m_monitor = named(new Combo, "monitor", tr("The monitor captured in whole-screen mode. Auto always takes the primary monitor."));
    m_monitorField = named(field(tr("Monitor"), m_monitor), "monitorField");
    auto *second = new QWidget; // one or the other
    auto *sl = new QVBoxLayout(second); sl->setContentsMargins(0, 0, 0, 0); sl->addWidget(m_windowField); sl->addWidget(m_monitorField);
    v->addWidget(fields({field(tr("What to capture"), m_mode), second}));
    m_warning = textLabel(tr("In whole-screen mode the effect does not show in recordings or streams (Sunshine/OBS)."), "note", true);
    m_warning->setObjectName("screenWarning");
    v->addWidget(m_warning);
    return page;
}

QWidget *MainWindow::buildNetwork() {
    auto *page = new QWidget;
    auto *v = stagePage(page, tr("DLSS 5 network"), tr("The game's look. Pick a starting point and adjust what you like."));
    m_look = named(new Choices, "look");
    for (const auto &l : looks()) m_look->addItem(lookDisplay(l.first), l.first);
    v->addWidget(m_look);

    QList<QWidget *> cells;
    m_intensity = slider("intensity", 0, 300); m_tone = slider("localTone", 0, 200);
    m_structure = slider("localStructure", 0, 200); m_skin = slider("skinStructure", -100, 250);
    for (auto [name, sl] : {std::pair{tr("Intensity"), m_intensity}, {tr("Local tone"), m_tone}, {tr("Local structure"), m_structure}, {tr("Skin structure"), m_skin}}) {
        sl->setAccessibleName(name);
        auto *value = new QLabel; value->setObjectName(sl->objectName() + "Value");
        value->setText(number(sl->value() / 100.0, 2));
        connect(sl, &QSlider::valueChanged, value, [value](int n) { value->setText(number(n / 100.0, 2)); });
        auto *cell = new QWidget;
        auto *c = new QVBoxLayout(cell); c->setContentsMargins(0, 0, 0, 0); c->setSpacing(4);
        auto *head = new QHBoxLayout; head->addWidget(new QLabel(name)); head->addStretch(); head->addWidget(value);
        c->addLayout(head); c->addWidget(sl);
        cells << cell;
    }
    m_model = named(new Combo, "model", tr("The 310.9.16 DLL has two models. Quality costs about twice the network time per frame."));
    m_model->addItem(tr("Fast"), 0); m_model->addItem(tr("Quality"), 1);
    m_passes = named(new Combo, "passes", tr("How many times the network runs on each frame. Each extra pass costs another full network run."));
    for (int i = 1; i <= 3; i++) m_passes->addItem(QString("%1x").arg(i), i);
    m_style = named(new Combo, "style"); // DLSSNR.Style, as the original's Modelo
    for (const QString &n : {tr("Default"), tr("Natural"), tr("Cinematic")}) m_style->addItem(n);
    v->addWidget(fields(cells + QList<QWidget *>{field(tr("Model"), m_model), field(tr("Passes"), m_passes), field(tr("Style"), m_style)}));

    // the DLSS 5 DLL in use, replaceable any time; the updater only shows for DLLs this app downloaded
    m_dllInfo = textLabel({}, "note"); m_dllInfo->setObjectName("dllInfo");
    m_dllDownload = named(pushButton(tr("Download")), "dllDownload", tr("Downloads the latest nvngx_dlssnr.dll from the app's releases, verified by SHA256SUMS."));
    m_dllUpdate = named(pushButton(tr("Update")), "dllUpdate", tr("Checks the app's releases for a newer nvngx_dlssnr.dll."));
    m_changeDll = named(pushButton(tr("Change DLL")), "changeDll", tr("Picks another nvngx_dlssnr.dll (or the folder holding it)."));
    m_dllRemove = named(pushButton(tr("Remove")), "dllRemove", tr("Forgets the DLL. The download option comes back."));
    v->addLayout(buttonRow(m_dllInfo, {m_dllDownload, m_dllUpdate, m_changeDll, m_dllRemove}));
    m_dllNote = textLabel({}, "note", true); m_dllNote->setObjectName("dllNote"); m_dllNote->hide();
    v->addWidget(m_dllNote);
    connect(m_changeDll, &QPushButton::clicked, this, [this] {
        const QString f = QFileDialog::getOpenFileName(this, "nvngx_dlssnr.dll", QFileInfo(m_s.dllPath).absolutePath(), "DLL (*.dll)");
        if (!f.isEmpty()) useDll(f);
    });
    connect(m_dllDownload, &QPushButton::clicked, this, &MainWindow::downloadDll);
    connect(m_dllUpdate, &QPushButton::clicked, this, &MainWindow::checkDllUpdate);
    connect(m_dllRemove, &QPushButton::clicked, this, &MainWindow::removeDll);
    showDllInfo();
    updateDllButtons();
    return page;
}

// Off runs the network at the window's size; on runs it at the chosen share and DLSS SR or ANR SR (with sub-pixel
// jitter) rebuilds the full size; Original detail keeps the
// capture and adds the network's change to it.
QWidget *MainWindow::buildSuperRes() {
    auto *page = new QWidget;
    auto *v = stagePage(page, tr("Super Resolution"), tr("The network runs smaller and Super Resolution brings the image back to the window's size."));
    m_upscaler = named(new Toggle, "upscaler", tr("Runs the network at a lower resolution and uses the upscaler chosen below (downloaded the first time) to bring it back to the window's size."));
    m_srEngine = named(new Combo, "srEngine", tr("DLSS SR is NVIDIA's; ANR SR is Apex Neural Rendering's, for single-player and offline games only. Original detail keeps the game's own image and adds only what the network changed; it downloads nothing."));
    for (const char *e : {"dlss", "anr", "detail"}) m_srEngine->addItem(srEngineName(e), QString(e));
    m_res = named(new Combo, "resScale");
    for (int p : {33, 50, 58, 67, 100}) m_res->addItem(QString("%1 (%2%)").arg(srModeName(p)).arg(p), p);
    m_autoGpu = named(new Toggle, "autoGpu", tr("Picks the model and the resolution share from the GPU generation. Choosing by hand turns it off."));
    m_srModel = named(new Combo, "srModel", tr("DLSS SR model. Automatic follows NVIDIA: K at Quality and Balanced, M at Performance, L at Ultra Performance."));
    m_srModel->addItem(tr("Automatic"), 0);
    for (int i = 0; i < 4; i++) m_srModel->addItem(tr("Preset %1").arg(QChar('J' + i)), 10 + i);
    v->addWidget(fields({field(tr("Upscaling"), m_upscaler), field(tr("Upscaler"), m_srEngine, 250), field(tr("Resolution"), m_res, 250), field(tr("Auto (GPU)"), m_autoGpu), field(tr("SR model"), m_srModel, 250)}));
    // NVIDIA's file (nvngx_dlss.dll, or the Linux library without Wine), downloaded from its public SDK (first use of Upscaling, or here)
    m_srInfo = textLabel({}, "note"); m_srInfo->setObjectName("srInfo");
    m_srDownload = named(pushButton({}), "srDownload");
    v->addLayout(buttonRow(m_srInfo, {m_srDownload}));
    m_srWarning = textLabel({}, "note", true); m_srWarning->setObjectName("srWarning"); m_srWarning->hide();
    v->addWidget(m_srWarning);
    connect(m_srDownload, &QPushButton::clicked, this, &MainWindow::updateSr);
    showSrInfo();
    return page;
}

QWidget *MainWindow::buildFrameGen() {
    auto *page = new QWidget;
    auto *v = stagePage(page, tr("Frame generation"), tr("In-between frames created from each pair of the game's real frames."));
    m_fg = named(new Toggle, "fg");
    m_mult = named(new Combo, "fgMultiplier");
    for (int i = 2; i <= 6; i++) m_mult->addItem(QString("x%1").arg(i), i);
    m_fgEngine = named(new Combo, "fgEngine", tr("FLOW MFG is made for captured images; DLSS FG is NVIDIA's (downloaded on first use); FSR 3.1 FG is AMD's (x2 only); ANR FG is Apex Neural Rendering's (downloaded on first use)."));
    for (const char *e : {"flow", "dlss", "fsr", "anr"}) m_fgEngine->addItem(engineName(e), QString(e));
    v->addWidget(fields({field(tr("Frame generation"), m_fg), field(tr("Multiplier"), m_mult), field(tr("Generator"), m_fgEngine)}));
    m_fgNote = textLabel({}, "note", true); m_fgNote->setObjectName("fgNote"); m_fgNote->hide();
    v->addWidget(m_fgNote);
    return page;
}

// The HUD: a global switch, then which stats are drawn over the video.
QWidget *MainWindow::buildDisplay() {
    auto *page = new QWidget;
    auto *v = stagePage(page, tr("Display and HUD"), tr("What shows over the video."));
    v->setSpacing(14);
    m_hud = named(new Toggle, "hud", tr("Shows the HUD over the video. Off hides it and keeps the stats you chose."));
    v->addSpacing(14); v->addWidget(field(tr("Show the HUD"), m_hud)); v->addWidget(rule());
    struct Stat { const char *name; QString label, tip; bool Settings::*on; };
    const Stat stats[] = {
        {"hudFps", tr("FPS"), tr("Real frames per second, with the generated ones in parentheses."), &Settings::hudFps},
        {"hudFrameTime", tr("Frame time"), tr("Average time between real frames."), &Settings::hudFrameTime},
        {"hudNet", tr("DLSS time"), tr("Time the DLSS network takes per frame."), &Settings::hudNet},
        {"hudLatency", tr("Input latency"), tr("From the capture to the frame's turn on screen, with the wait for generated frames. The game's own latency before the capture is not counted."), &Settings::hudLatency}};
    QList<QWidget *> cells;
    for (const Stat &s : stats) {
        auto *t = named(new Toggle, s.name, s.tip);
        t->setChecked(m_s.*s.on);
        connect(t, &QCheckBox::toggled, this, [this, on = s.on](bool v) { m_s.*on = v; save(); m_lf->setHud(m_s); });
        cells << field(s.label, t);
    }
    m_hudStats = fields(cells); // one parent: the global switch enables all four at once
    v->addWidget(m_hudStats);
    return page;
}

QWidget *MainWindow::buildDriver() {
    return new NvkPanel(NvkBuilder::instance(), [this] {
        return NvkBuilder::Test{chooseRunner(findRunners(), m_s.winePath, false), validateNgxDll(m_s.dllPath).ok ? m_s.dllPath : QString()};
    }, "title");
}

void MainWindow::showDriver() {
    auto *nvk = NvkBuilder::instance();
    const NvkPatch p = nvk->patch();
    m_bars[Driver]->setVisible(p != NvkPatch::NotNvk); m_nvkRow->setVisible(p != NvkPatch::NotNvk);
    m_nvkNotice->setVisible((p == NvkPatch::Missing || p == NvkPatch::Outdated) && page() != Driver);
    m_nvkNoticeText->setText(nvk->busy() ? tr("Compiling the patched NVK driver. You can keep using the app.")
                             : p == NvkPatch::Outdated ? tr("Your patched NVK driver is outdated. Super Resolution and DLSS FG can fail with it.")
                                                       : tr("DLSS 5 needs a patched NVK driver, and yours does not have the patch."));
    m_nvkNotice->findChild<QPushButton *>("nvkFix")->setText(nvk->busy() ? tr("See progress") : tr("Fix it"));
}

// What belongs to the computer and the app, not to a stage: how the network runs, how the app behaves, the games'
// presets and what a bug report needs.
QWidget *MainWindow::buildPreferences() {
    auto *page = new QWidget;
    auto *v = stagePage(page, tr("Settings"), tr("How the network runs on this computer, and how the app behaves."));
    auto section = [v](const QString &name) {
        v->addWidget(rule());
        v->addWidget(textLabel(name, "strong"));
    };

    section(tr("Running the network"));
    m_withWine = named(new Option(tr("With Proton or Wine"), tr("The most tested way.")), "runWine");
    m_native = named(new Option(tr("Without Proton"), nativeWorkerPath().isEmpty() ? tr("Not included in this build of the app.") : tr("Native on Linux. Experimental.")), "runNative");
    v->addWidget(fields({m_withWine, m_native}));
    m_wine = named(new Combo, "wine", tr("The Wine or Proton the network runs in."));
    m_prefixReset = named(pushButton(tr("Recreate")), "prefixReset", tr("Deletes the app's own Wine prefix; the next start makes a new one, in about a minute. Your games' prefixes are not touched."));
    v->addWidget(fields({field(tr("Proton or Wine"), m_wine, 290), field(tr("The app's Wine prefix"), m_prefixReset)}));
    m_wineNote = textLabel({}, "note", true); m_wineNote->setObjectName("wineNote"); v->addWidget(m_wineNote);
    m_prefixNote = textLabel({}, "note", true); m_prefixNote->setObjectName("prefixNote"); m_prefixNote->hide(); v->addWidget(m_prefixNote);
    auto *nvk = named(pushButton(tr("Open")), "openDriver", tr("Compile or test the patched copy of Mesa's NVK that DLSS 5 needs."));
    connect(nvk, &QPushButton::clicked, this, [this] { showPage(Driver); });
    m_nvkRow = field(tr("Patched NVK"), nvk); v->addWidget(m_nvkRow);
    connect(m_withWine, &QAbstractButton::clicked, this, [this] { pickRunner(m_wine->currentData().toString()); });
    connect(m_native, &QAbstractButton::clicked, this, [this] { pickRunner(kNativeRunner); });
    connect(m_wine, &QComboBox::currentIndexChanged, this, [this] { pickRunner(m_wine->currentData().toString()); });
    connect(m_prefixReset, &QPushButton::clicked, this, [this] {
        m_prefixNote->setText(discardPrefix(defaultPrefixPath()) ? tr("Prefix deleted. The next start with Proton or Wine makes a new one.") : tr("Could not delete the prefix."));
        m_prefixNote->show();
        refresh();
    });

    section(tr("App"));
    auto *lang = named(new Combo, "language");
    for (const auto &[code, name] : languages()) lang->addItem(name, code);
    lang->setCurrentIndex(qMax(0, lang->findData(m_s.language)));
    connect(lang, &QComboBox::currentIndexChanged, this, [this, lang] {
        m_s.language = lang->currentData().toString(); save();
        emit languageRequested(m_s.language);
    });
    auto *start = named(new Toggle, "autostart", tr("Starts in the tray when you log in. The effect stays off until you turn it on."));
    start->setChecked(autostartOn());
    connect(start, &QCheckBox::toggled, this, [start](bool on) {
        setAutostart(on);
        const QSignalBlocker b(start); start->setChecked(autostartOn()); // what is really there
    });
    auto *tray = named(new Toggle, "closeToTray", tr("Closing the window keeps the app and the effect running. Off: closing quits the app."));
    tray->setChecked(m_s.closeToTray);
    connect(tray, &QCheckBox::toggled, this, [this](bool on) { m_s.closeToTray = on; save(); });
    QList<QWidget *> app{field(tr("Language"), lang), field(tr("Open with the system"), start), field(tr("Keep in the tray when closed"), tray)};
    if (const QString kde = QStandardPaths::findExecutable("systemsettings"); !kde.isEmpty()) {
        auto *keys = named(pushButton(tr("Open KDE's shortcuts")), "shortcut", tr("The shortcut that turns the effect on and off belongs to KDE: it is changed in System Settings."));
        connect(keys, &QPushButton::clicked, this, [kde] { QProcess::startDetached(kde, {"kcm_keys"}); });
        app << field(tr("Keyboard shortcut"), keys);
    }
    v->addWidget(fields(app));

    section(tr("Game presets"));
    auto *games = new QWidget; games->setObjectName("games");
    m_games = new QVBoxLayout(games); m_games->setContentsMargins(0, 0, 0, 0); m_games->setSpacing(6);
    v->addWidget(games);

    section(tr("Help with a problem"));
    auto *logs = named(pushButton(tr("Open the logs folder")), "openLogs");
    auto *copy = named(pushButton(tr("Copy system information")), "copyReport", tr("Versions of the app, the system, the driver and the DLLs, to paste in a bug report. Nothing is sent."));
    m_supportNote = textLabel(tr("What to attach to a bug report."), "note");
    v->addLayout(buttonRow(m_supportNote, {logs, copy}));
    connect(logs, &QPushButton::clicked, this, [] { QDir().mkpath(logDir()); QDesktopServices::openUrl(QUrl::fromLocalFile(logDir())); });
    connect(copy, &QPushButton::clicked, this, [this] {
        QGuiApplication::clipboard()->setText(systemReport(runnerFor(m_s).label,
                                                           validateNgxDll(m_s.dllPath).version, srFileVersion(srDllDir(), srNative())));
        m_supportNote->setText(tr("Copied. Paste it in the report."));
    });
    return page;
}

void MainWindow::fillRunners() {
    const QSignalBlocker b(m_wine);
    m_wine->clear();
    for (const WineInfo &w : findWines()) m_wine->addItem(w.label, w.wineBin);
    const QString wished = m_s.winePath.isEmpty() || m_s.winePath == kNativeRunner ? m_s.protonPath : m_s.winePath;
    if (!wished.isEmpty() && m_wine->findData(wished) < 0) m_wine->insertItem(0, tr("%1 (not found)").arg(wished), wished);
    m_wine->setCurrentIndex(m_wine->count() ? qMax(0, m_wine->findData(wished)) : -1);
    showRunner();
}

// What is picked, and, when Live Flow would run something else, what and why.
void MainWindow::showRunner() {
    const QList<WineInfo> runners = findRunners();
    const WineInfo picked = chooseRunner(runners, m_s.winePath, false), used = runnerFor(m_s);
    const bool native = picked.native();
    m_native->setEnabled(!nativeWorkerPath().isEmpty()); m_withWine->setEnabled(m_wine->count() > 0);
    m_native->setChecked(native); m_withWine->setChecked(!native);
    m_wine->setEnabled(!native && m_wine->count() > 0);
    const QString wished = native ? QString(kNativeRunner) : m_wine->currentData().toString();
    QString note;
    if (used.wineBin.isEmpty()) note = tr("No Wine or Proton found. Install a Proton in Steam or the wine package.");
    else if (native && !used.native()) note = tr("Super Resolution is on, so the network runs in %1 for now.").arg(used.label);
    else if (used.wineBin != wished) note = tr("The one you chose is not on this computer any more. %1 is used.").arg(used.label);
    else if (m_s.dlssSr() && !srReady(srDllDir(), used.native())) note = tr("Super Resolution needs another file for this choice. Its download is on the Super Resolution page.");
    m_wineNote->setText(note); m_wineNote->setVisible(!note.isEmpty());
}

void MainWindow::pickRunner(const QString &winePath) {
    if (m_updating || winePath.isEmpty() || winePath == m_s.winePath) { showRunner(); return; }
    if (winePath != kNativeRunner) m_s.protonPath = winePath;
    else if (m_s.protonPath.isEmpty()) m_s.protonPath = m_wine->currentData().toString();
    m_s.winePath = winePath;
    save(); runnerChanged(); showRunner();
}

void MainWindow::fillGames() {
    while (QLayoutItem *i = m_games->takeAt(0)) { if (QWidget *w = i->widget()) { w->hide(); w->deleteLater(); } delete i; }
    for (const QString &game : m_s.games.keys()) {
        auto *remove = pushButton(tr("Remove"), "", "removeGame");
        connect(remove, &QPushButton::clicked, this, [this, game] { removeGamePreset(game); });
        m_games->addWidget(field(game, remove));
    }
    if (m_s.games.isEmpty()) m_games->addWidget(textLabel(tr("None yet. With a game on, use Menu, Save preset for this game."), "note", true));
}

QWidget *MainWindow::fields(const QList<QWidget *> &cells) {
    auto *w = new QWidget;
    auto *g = new QGridLayout(w); g->setContentsMargins(0, 0, 0, 0); g->setHorizontalSpacing(56); g->setVerticalSpacing(14);
    for (int i = 0; i < cells.size(); i++) g->addWidget(cells[i], i, 0);
    m_grids << Grid{g, cells};
    return w;
}

void MainWindow::resizeEvent(QResizeEvent *e) {
    QWidget::resizeEvent(e);
    const int columns = width() < 1100 ? 1 : 2;
    if (columns == m_columns) return;
    m_columns = columns;
    for (const Grid &g : m_grids) {
        for (QWidget *c : g.cells) g.layout->removeWidget(c);
        for (int i = 0; i < g.cells.size(); i++) g.layout->addWidget(g.cells[i], i / columns, i % columns);
        for (int c = 0; c < 2; c++) g.layout->setColumnStretch(c, c < columns);
        g.layout->setHorizontalSpacing(columns == 2 ? 56 : 0);
    }
}

void MainWindow::showPage(int page) { m_bars.value(page, m_bars[Home])->setChecked(true); }
int MainWindow::page() const { return m_pages->currentIndex(); }

void MainWindow::wire() {
    m_updating = true;
    m_mode->setCurrentIndex(m_s.mode == Settings::Mode::Screen);
    fillMonitors();
    fillRunners();
    updateGameActions();
    m_autoGpu->setChecked(m_s.autoGpu);
    m_updating = false;
    showPipeline();
    setHudOn(m_s.hudEnabled);

    connect(m_onOff, &QPushButton::clicked, this, &MainWindow::toggle);
    // home
    connect(m_homeWindow, &QPushButton::clicked, this, &MainWindow::forgetWindow);
    connect(m_homeFg, &Choices::picked, this, [this](int i) { setFrameGen(i > 0, i > 0 ? m_homeFg->itemData(i).toInt() : m_s.fgMultiplier); });
    connect(m_homeHud, &QCheckBox::toggled, this, [this](bool on) {
        if (on && !(m_s.hudFps || m_s.hudFrameTime || m_s.hudNet || m_s.hudLatency)) findChild<QCheckBox *>("hudFps")->setChecked(true); // no stat chosen: nothing would show
        setHudOn(on);
    });
    // capture
    connect(m_mode, &QComboBox::currentIndexChanged, this, [this](int i) {
        m_s.mode = i ? Settings::Mode::Screen : Settings::Mode::Window;
        save(); restartIfOn();
    });
    connect(m_monitor, &QComboBox::currentIndexChanged, this, [this] {
        if (m_monitor->currentIndex() < 0) return;
        m_s.monitor = m_monitor->currentData().toString(); save(); restartIfOn();
    });
    for (auto sig : {&QGuiApplication::screenAdded, &QGuiApplication::screenRemoved})
        connect(qGuiApp, sig, this, [this] { fillMonitors(); });
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, [this] { fillMonitors(); });
    // network
    for (Choices *c : {m_look, m_homeLook}) connect(c, &Choices::picked, this, [this, c](int i) { applyLook(c->itemData(i).toString()); });
    for (QSlider *s : {m_intensity, m_tone, m_structure, m_skin}) connect(s, &QSlider::valueChanged, this, &MainWindow::onSlider);
    connect(m_style, &QComboBox::currentIndexChanged, this, [this] { onSlider(); save(); });
    connect(m_model, &QComboBox::currentIndexChanged, this, [this](int i) { manualGpuChoice(); m_s.model = i; save(); restartIfOn(); });
    connect(m_passes, &QComboBox::currentIndexChanged, this, [this](int i) { m_s.passes = i + 1; m_lf->setPasses(m_s.passes); save(); });
    // Super Resolution
    connect(m_upscaler, &QCheckBox::toggled, this, [this](bool on) {
        if (on && !srEngineReady(m_s.srEngine)) { // first use: download, then turn on
            const QSignalBlocker b(m_upscaler); m_upscaler->setChecked(false);
            downloadSrEngine(m_s.srEngine, [this](bool ok) {
                if (!ok) return;
                const QSignalBlocker b(m_upscaler); m_upscaler->setChecked(true);
                m_s.upscaler = true; save(); showUpscaling(); restartIfOn();
            });
            return;
        }
        m_srWarning->hide();
        m_s.upscaler = on; save(); showUpscaling(); restartIfOn(); // the worker loads DLSS SR at start
    });
    connect(m_srEngine, &QComboBox::currentIndexChanged, this, [this] { chooseSrEngine(m_srEngine->currentData().toString()); });
    connect(m_res, &QComboBox::currentIndexChanged, this, [this] {
        manualGpuChoice();
        if (!m_s.upscaler) return; // showing DLAA (100%) while off; the choice stays for when it is on
        m_s.resScale = m_res->currentData().toInt(); m_lf->setResScale(m_s.netScale()); save();
    });
    connect(m_srModel, &QComboBox::currentIndexChanged, this, [this] { manualGpuChoice(); m_s.srPreset = m_srModel->currentData().toInt(); save(); restartIfOn(); });
    connect(m_autoGpu, &QCheckBox::toggled, this, [this](bool on) {
        m_s.autoGpu = on; save();
        if (on) applyGpuAuto();
    });
    // frame generation
    connect(m_fg, &QCheckBox::toggled, this, [this](bool on) { setFrameGen(on, m_s.fgMultiplier); });
    connect(m_mult, &QComboBox::currentIndexChanged, this, [this](int i) { setFrameGen(m_s.fgEnabled, i + 2); });
    connect(m_fgEngine, &QComboBox::currentIndexChanged, this, [this] { chooseFgEngine(m_fgEngine->currentData().toString()); });
    connect(m_lf, &LiveFlow::notice, this, [this](const QString &m) { m_notice->setText(m); m_notice->setVisible(!m.isEmpty()); });
    connect(m_hud, &QCheckBox::toggled, this, &MainWindow::setHudOn);
    applyGpuAuto();
}

// Everything that only shows the settings and the state: the bars' values, the home page, the look buttons.
void MainWindow::refresh() {
    const bool screen = m_s.mode == Settings::Mode::Screen;
    const bool running = m_lf->state() == LiveFlow::State::Running, on = running || m_lf->state() == LiveFlow::State::Starting;
    const bool measured = running && m_fps >= 0;
    const int mult = m_s.fgEngine == "fsr" ? 2 : m_s.fgMultiplier;
    const QString ms = tr("%1 ms").arg(number(m_netMs, 1)), off = tr("Off"), look = lookDisplay(m_s.look, true);

    const QString values[] = {{}, screen ? tr("Whole screen") : tr("Single window"),
                              measured ? tr("%1, %2", "look, milliseconds").arg(look, ms) : look,
                              m_s.upscaler ? QString("%1 %2%").arg(srModeName(m_s.resScale)).arg(m_s.resScale) + (m_s.srEngine != "dlss" ? ", " + srEngineName(m_s.srEngine) : QString()) : off,
                              m_s.fgEnabled ? QString("x%1, %2").arg(mult).arg(engineName(m_s.fgEngine)) : off,
                              m_s.hudOn() ? tr("With the HUD") : tr("No HUD")};
    const bool active[] = {false, true, true, m_s.upscaler, m_s.fgEnabled, true};
    for (int i = Capture; i <= Display; i++) { m_bars[i]->setValue(values[i]); m_bars[i]->setActive(on && active[i]); }

    m_windowField->setVisible(!screen); m_monitorField->setVisible(screen); m_warning->setVisible(screen);
    m_homeWindow->setVisible(!screen); m_homeScreen->setVisible(screen);
    m_look->setCurrentIndex(m_look->findData(m_s.look)); m_homeLook->setCurrentIndex(m_homeLook->findData(m_s.look));

    m_prefixReset->setEnabled(!on && QFileInfo::exists(defaultPrefixPath())); // not under a running Wine
    { const QSignalBlocker b(m_homeHud); m_homeHud->setChecked(m_s.hudOn()); }

    const QString fps = number(m_fps, 0), shown = number(m_shownFps, 0);
    if (!on) {
        m_status->setText(off);
        m_headline->setText(tr("Ready to turn on"));
        m_sub->setText(screen ? tr("Open the game and click Turn on.")
                     : m_s.restoreToken.isEmpty() ? tr("Open the game and click Turn on. KDE asks which window to use.")
                                                  : tr("Open the game and click Turn on. The window you chose last time is used again."));
    } else if (m_lf->paused()) {
        m_status->setText(tr("Paused"));
        m_headline->setText(tr("Paused"));
        m_sub->setText(tr("The game's window is not in front. The effect comes back when it is."));
    } else if (!measured) {
        m_status->setText(running ? tr("On") : tr("Starting…"));
        m_headline->setText(running ? tr("On") : tr("Starting…"));
        m_sub->setText(m_lf->preparingAnr() ? tr("Preparing ANR. The first time takes about 15 seconds.") : tr("The network is getting ready."));
    } else {
        m_status->setText(m_s.fgEnabled ? tr("%1 fps in the game, %2 fps on screen").arg(fps, shown) : tr("%1 fps on screen").arg(shown));
        m_headline->setText(tr("%1 fps on screen").arg(shown));
        const QString net = tr("The DLSS 5 network takes %1 per frame.").arg(ms);
        m_sub->setText((m_s.fgEnabled ? tr("%1 from the game and %2 generated by %3.").arg(fps, number(qMax(0.0, m_shownFps - m_fps), 0), engineName(m_s.fgEngine))
                                      : tr("Only the game's own frames.")) + " " + net);
    }
}

void MainWindow::showFrameGen() {
    const QSignalBlocker b[] = {QSignalBlocker(m_fg), QSignalBlocker(m_mult), QSignalBlocker(m_fgEngine)};
    const bool fsr = m_s.fgEngine == "fsr"; // x2 only; the choice stays for the other generators
    const int mult = fsr ? 2 : qBound(2, m_s.fgMultiplier, 6);
    m_fg->setChecked(m_s.fgEnabled);
    m_mult->setCurrentIndex(mult - 2); m_mult->setEnabled(m_s.fgEnabled && !fsr);
    m_fgEngine->setCurrentIndex(qMax(0, m_fgEngine->findData(m_s.fgEngine))); m_fgEngine->setEnabled(m_s.fgEnabled && !m_fgDownloading);
    m_homeFg->setCurrentIndex(m_s.fgEnabled ? mult - 1 : 0);
    for (int i = 2; i < m_homeFg->count(); i++) m_homeFg->button(i)->setEnabled(!fsr);
    refresh();
}

void MainWindow::setFrameGen(bool on, int multiplier) {
    const bool was = m_s.fgEnabled;
    if (on == was && multiplier == m_s.fgMultiplier) return;
    m_s.fgEnabled = on; m_s.fgMultiplier = multiplier;
    save(); showFrameGen();
    if (on && !was && m_s.fgEngine == "dlss") chooseFgEngine("dlss"); // may need the restart for dlssg-open
    else if (on || was) applyFrameGen();
}

void MainWindow::applyFrameGen() {
    if (!m_updating && m_lf->state() == LiveFlow::State::Running && !(m_s.fgEnabled && m_lf->needsRestartFor(m_s.fgEngine))) m_lf->changeFrameGen(m_s.fgEnabled, m_s.fgMultiplier, m_s.fgEngine);
    else restartIfOn();
}

void MainWindow::setHudOn(bool on) {
    { const QSignalBlocker b(m_hud); m_hud->setChecked(on); }
    m_hudStats->setEnabled(on);
    if (on != m_s.hudEnabled) { m_s.hudEnabled = on; save(); }
    m_lf->setHud(m_s);
    refresh();
}

void MainWindow::forgetWindow() {
    m_s.restoreToken.clear(); save();
    restartIfOn(); // running: the portal's picker comes up right away
}

MainWindow::~MainWindow() { if (m_saveSoon.isActive()) save(); }

void MainWindow::showState(LiveFlow::State st, const QString &msg) {
    const bool on = st == LiveFlow::State::Running || st == LiveFlow::State::Starting;
    m_fps = -1;
    if (!on) m_notice->hide(); // it was about that run
    m_onOff->setText(on ? tr("Turn off") : tr("Turn on"));
    m_onOff->setProperty("kind", on ? "big" : "primary"); m_onOff->style()->unpolish(m_onOff); m_onOff->style()->polish(m_onOff);
    m_error->setText(msg); m_error->setVisible(st == LiveFlow::State::Error || (!on && !msg.isEmpty()));
    refresh();
}

// At the sidebar's foot: the game's preset and About.
QWidget *MainWindow::appMenuButton() {
    auto *b = new QToolButton; b->setObjectName("appMenu"); b->setText(tr("Menu"));
    b->setCursor(Qt::PointingHandCursor); b->setFocusPolicy(Qt::TabFocus);
    auto *menu = new QMenu(b); menu->setObjectName("appMenuPopup");
    menu->setAttribute(Qt::WA_TranslucentBackground); // its corners are round
    menu->setWindowFlags(menu->windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    m_saveGame = menu->addAction(tr("Save preset for this game"));
    m_delGame = menu->addAction(tr("Remove this game's preset"));
    m_saveGame->setEnabled(false); m_delGame->setEnabled(false);
    connect(m_saveGame, &QAction::triggered, this, [this] { m_s.games[m_gameClass] = m_s.gameProfile(); save(); updateGameActions(); });
    connect(m_delGame, &QAction::triggered, this, [this] { removeGamePreset(m_gameClass); });
    QAction *about = menu->addAction(tr("About"));
    about->setObjectName("aboutAction");
    connect(about, &QAction::triggered, this, [this] { (new AboutDialog(this))->open(); });
    b->setMenu(menu); b->setPopupMode(QToolButton::InstantPopup);
    return b;
}

void MainWindow::fillMonitors() {
    const QSignalBlocker b(m_monitor);
    m_monitor->clear();
    auto name = [](QScreen *s) {
        const QSize px = s->geometry().size() * s->devicePixelRatio();
        return QString("%1  ·  %2×%3").arg(s->name()).arg(px.width()).arg(px.height());
    };
    if (QScreen *p = QGuiApplication::primaryScreen()) m_monitor->addItem(tr("Auto (primary: %1)").arg(p->name()), QString());
    for (QScreen *s : QGuiApplication::screens()) m_monitor->addItem(name(s), s->name());
    int i = m_monitor->findData(m_s.monitor);
    if (i < 0 && !m_s.monitor.isEmpty()) { // remembered, but not connected now: kept, Auto stands in
        m_monitor->addItem(tr("%1 (not connected)").arg(m_s.monitor), m_s.monitor);
        i = m_monitor->count() - 1;
    }
    m_monitor->setCurrentIndex(qMax(0, i));
}

void MainWindow::showInTray() { m_wantsTray = true; if (!m_tray) showMinimized(); }

void MainWindow::bringUp() { m_wantsTray = false; setWindowState(windowState() & ~Qt::WindowMinimized); show(); raise(); activateWindow(); }

void MainWindow::toggle() {
    if (m_lf->state() == LiveFlow::State::Running || m_lf->state() == LiveFlow::State::Starting) m_lf->stop();
    else {
        if (m_s.mode == Settings::Mode::Screen) leaveGame(); // whole screen: no window to key a preset by
        m_lf->start(m_s);
    }
}

void MainWindow::restartIfOn() {
    if (m_updating) return;
    if (m_s.mode == Settings::Mode::Screen) leaveGame();
    if (m_lf->state() == LiveFlow::State::Running || m_lf->state() == LiveFlow::State::Starting) { m_lf->stop(); m_lf->start(m_s); }
}

void MainWindow::onTargetClass(const QString &cls) {
    if (cls == m_gameClass) return;
    const bool restored = dropGamePreset(); // before m_gameClass changes: it tells whose profile is in use
    m_gameClass = cls;
    updateGameActions();
    if (cls.isEmpty() || m_lf->state() != LiveFlow::State::Running) return;
    // the game has a stored preset: it takes over the effect now (a restart covers the fields the worker reads at start)
    if (m_s.games.contains(cls)) applyGamePreset(cls);
    else if (restored) restartIfOn();
}

void MainWindow::leaveGame() {
    dropGamePreset();
    m_gameClass.clear();
    updateGameActions();
}

// Back to the user's own settings when the captured game's profile is in use. One asked for with --game is
// not tied to a window and stays.
bool MainWindow::dropGamePreset() {
    if (m_overrideClass.isEmpty() || m_overrideClass != m_gameClass) return false;
    m_s = globalSettings();
    m_overrideClass.clear();
    showPipeline();
    return true;
}

// In use right now: the user's own settings come back at once.
void MainWindow::removeGamePreset(const QString &game) {
    m_s.games.remove(game);
    const bool inUse = !game.isEmpty() && game == m_overrideClass;
    if (inUse) {
        m_s = globalSettings();
        m_overrideClass.clear();
        showPipeline();
    }
    save(); updateGameActions();
    if (inUse) restartIfOn();
}

void MainWindow::updateGameActions() {
    m_saveGame->setEnabled(!m_gameClass.isEmpty());
    m_delGame->setEnabled(m_s.games.contains(m_gameClass));
    fillGames();
}

void MainWindow::applyGamePreset(const QString &cls) {
    if (!m_s.games.contains(cls) || cls == m_overrideClass) return;
    m_s = globalSettings(); // over the user's settings, not over another game's profile
    m_preGameOverride = m_s;
    m_s.applyGameProfile(m_s.games.value(cls));
    m_overrideClass = cls;
    m_appliedProfile = m_s; // the merged state: from here on, anything the user changes is theirs; the rest is the profile's
    showPipeline();
    restartIfOn();
}

// m_s's pipeline fields into the controls and a running Live Flow. Signals are blocked: these are not the user's
// choices (a combo's handler would turn Auto (GPU) off or start a download).
void MainWindow::showPipeline() {
    const bool was = m_updating; m_updating = true;
    const QSignalBlocker b[] = {QSignalBlocker(m_passes), QSignalBlocker(m_model), QSignalBlocker(m_upscaler), QSignalBlocker(m_srModel), QSignalBlocker(m_srEngine)};
    showParams(m_s.params);
    m_passes->setCurrentIndex(qBound(1, m_s.passes, 3) - 1);
    m_model->setCurrentIndex(m_s.model);
    m_upscaler->setChecked(m_s.upscaler);
    m_srModel->setCurrentIndex(qMax(0, m_srModel->findData(m_s.srPreset)));
    m_srEngine->setCurrentIndex(m_srEngine->findData(m_s.srEngine));
    showUpscaling();
    showSrInfo();
    showFgNote(m_s.fgEngine);
    showFrameGen();
    m_updating = was;
    m_lf->setParams(m_s.params);
    m_lf->setPasses(m_s.passes);
}

// Off: the network runs at full size, so Resolution shows DLAA (100%) and the choices sit greyed out.
void MainWindow::showUpscaling() {
    const QSignalBlocker b(m_res);
    m_res->setCurrentIndex(m_res->findData(m_s.upscaler ? m_s.resScale : 100));
    for (QComboBox *c : {m_res, m_srModel}) {
        const bool on = m_s.upscaler && (c == m_res || m_s.srEngine == "dlss"); // the models are DLSS's
        c->setEnabled(on);
        for (QLabel *l : findChildren<QLabel *>()) if (l->buddy() == c) l->setEnabled(on); // their names grey out with them
    }
    m_lf->setResScale(m_s.netScale());
    refresh();
}

void MainWindow::showParams(const LookParams &p) {
    const bool was = m_updating; m_updating = true;
    m_intensity->setValue(qRound(p.intensity * 100)); m_tone->setValue(qRound(p.localTone * 100));
    m_structure->setValue(qRound(p.localStructure * 100)); m_skin->setValue(qRound(p.skinStructure * 100));
    m_style->setCurrentIndex(p.style);
    m_updating = was;
}

void MainWindow::applyLook(const QString &name) {
    bool found = false;
    const LookParams p = lookByName(name, &found);
    if (!found) return;
    m_s.look = name; m_s.params = p;
    showParams(p);
    m_lf->setParams(p);
    save();
}

void MainWindow::onSlider() {
    if (m_updating) return;
    LookParams p = m_s.params;
    p.intensity = m_intensity->value() / 100.0f; p.localTone = m_tone->value() / 100.0f;
    p.localStructure = m_structure->value() / 100.0f; p.skinStructure = m_skin->value() / 100.0f;
    p.style = m_style->currentIndex();
    m_s.params = clampParams(p); m_s.look = custom();
    m_lf->setParams(m_s.params);
    refresh();
    m_saveSoon.start(); // each write waits for the disk
}

void MainWindow::save() {
    if (m_updating) return;
    m_saveSoon.stop();
    globalSettings().save(m_file);
    refresh();
}

// m_s without the captured game's profile: what is saved, and what returns when the game is left.
Settings MainWindow::globalSettings() const {
    if (m_overrideClass.isEmpty()) return m_s;
    // A captured game's profile is merged into m_s for the session, but the profile's own values
    // must not leak into the stored global settings. A pipeline field still equal to what the
    // profile left there was not touched by the user: write the pre-override value instead.
    Settings toSave = m_s;
    const Settings &ap = m_appliedProfile, &pre = m_preGameOverride;
    if (m_s.look == ap.look) toSave.look = pre.look;
    if (m_s.fgEnabled == ap.fgEnabled) toSave.fgEnabled = pre.fgEnabled;
    if (m_s.fgEngine == ap.fgEngine) toSave.fgEngine = pre.fgEngine;
    if (m_s.fgMultiplier == ap.fgMultiplier) toSave.fgMultiplier = pre.fgMultiplier;
    if (m_s.passes == ap.passes) toSave.passes = pre.passes;
    if (m_s.model == ap.model) toSave.model = pre.model;
    if (m_s.resScale == ap.resScale) toSave.resScale = pre.resScale;
    if (m_s.upscaler == ap.upscaler) toSave.upscaler = pre.upscaler;
    if (m_s.srEngine == ap.srEngine) toSave.srEngine = pre.srEngine;
    if (m_s.srPreset == ap.srPreset) toSave.srPreset = pre.srPreset;
    LookParams &tp = toSave.params;
    if (m_s.params.style == ap.params.style) tp.style = pre.params.style;
    if (m_s.params.autoMask == ap.params.autoMask) tp.autoMask = pre.params.autoMask;
    if (m_s.params.intensity == ap.params.intensity) tp.intensity = pre.params.intensity;
    if (m_s.params.localTone == ap.params.localTone) tp.localTone = pre.params.localTone;
    if (m_s.params.localStructure == ap.params.localStructure) tp.localStructure = pre.params.localStructure;
    if (m_s.params.skinStructure == ap.params.skinStructure) tp.skinStructure = pre.params.skinStructure;
    return toSave;
}

void MainWindow::closeEvent(QCloseEvent *e) {
    if (m_s.closeToTray && m_tray && m_tray->isVisible()) { hide(); e->ignore(); return; } // keeps running in the tray
    QWidget::closeEvent(e);
    if (!m_s.closeToTray) qApp->quit(); // the overlay over a game is a window too: closing this one alone would not end the app
}

bool MainWindow::useDll(const QString &fileOrDir) {
    const NgxInstall r = installNgxDll(fileOrDir, m_ngxDir);
    if (!r.ok) { m_error->setText(r.message); m_error->show(); return false; }
    m_error->hide();
    m_s.dllPath = r.path;
    m_s.dllOrigin = "manual"; // picked by hand: no updater for this one
    save();
    showDllInfo();
    updateDllButtons();
    restartIfOn(); // the worker loads the DLL at start
    return true;
}

void MainWindow::showDllInfo() {
    const NgxDllInfo cur = validateNgxDll(m_s.dllPath);
    m_dllInfo->setText(cur.ok ? QString(tr("nvngx_dlssnr.dll, version %1")).arg(cur.version)
                              : QString(tr("No valid DLL chosen")));
}

// The updater only makes sense for DLLs this app downloaded; manual ones get Change/Remove, and
// removing brings the download option back.
void MainWindow::updateDllButtons() {
    m_dllDownload->setVisible(m_s.dllOrigin.isEmpty());
    m_dllUpdate->setVisible(m_s.dllOrigin == "downloaded");
    m_dllRemove->setVisible(!m_s.dllOrigin.isEmpty());
}

void MainWindow::removeDll() {
    m_s.dllPath.clear();
    m_s.dllOrigin.clear();
    save();
    QFile::remove(m_ngxDir + "/nvngx_dlssnr.dll"); // installNgxDll always copies it there, so it is the app's own copy
    m_dllNote->hide();
    showDllInfo();
    updateDllButtons();
    restartIfOn();
}

void MainWindow::downloadDll() {
    m_dllNote->hide();
    for (QPushButton *b : {m_dllDownload, m_dllUpdate, m_dllRemove, m_changeDll}) if (b) b->setEnabled(false);
    QPointer<MainWindow> guard(this); // the window may die mid-download (language switch, close)
    fetchNrRelease([this, guard](NrRelease rel) {
        if (!guard) return;
        if (!rel.ok) { dllBusyFailed(rel.error); return; }
        m_dllNote->setText(tr("Downloading the DLSS 5 network…")); m_dllNote->show();
        installNrRelease(rel, m_ngxDir, [this, guard](bool ok, const QString &msg) {
            if (!guard) return;
            for (QPushButton *b : {m_dllDownload, m_dllUpdate, m_dllRemove, m_changeDll}) if (b) b->setEnabled(true);
            if (!ok) { m_dllNote->setText(msg); m_dllNote->show(); return; }
            m_s.dllPath = m_ngxDir + "/nvngx_dlssnr.dll";
            m_s.dllOrigin = "downloaded";
            save();
            m_dllNote->setText(msg); m_dllNote->show();
            showDllInfo();
            updateDllButtons();
            restartIfOn();
        });
    });
}

void MainWindow::checkDllUpdate() {
    for (QPushButton *b : {m_dllDownload, m_dllUpdate, m_dllRemove, m_changeDll}) if (b) b->setEnabled(false);
    QPointer<MainWindow> guard(this);
    fetchNrRelease([this, guard](NrRelease rel) {
        if (!guard) return;
        if (!rel.ok) { dllBusyFailed(rel.error); return; }
        if (!versionNewer(dllFileVersion(m_s.dllPath), rel.version)) {
            for (QPushButton *b : {m_dllDownload, m_dllUpdate, m_dllRemove, m_changeDll}) if (b) b->setEnabled(true);
            m_dllNote->setText(tr("The DLSS 5 network is up to date (version %1).").arg(rel.version));
            m_dllNote->show();
            return;
        }
        installNrRelease(rel, m_ngxDir, [this, guard](bool ok, const QString &msg) {
            if (!guard) return;
            for (QPushButton *b : {m_dllDownload, m_dllUpdate, m_dllRemove, m_changeDll}) if (b) b->setEnabled(true);
            m_dllNote->setText(msg); m_dllNote->show();
            if (ok) { m_s.dllOrigin = "downloaded"; save(); showDllInfo(); restartIfOn(); }
        });
    });
}

void MainWindow::dllBusyFailed(const QString &error) {
    for (QPushButton *b : {m_dllDownload, m_dllUpdate, m_dllRemove, m_changeDll}) if (b) b->setEnabled(true);
    m_dllNote->setText(error); m_dllNote->show();
}

// Choosing the model, the resolution or the SR model by hand means the user knows better than the GPU guess.
void MainWindow::manualGpuChoice() {
    if (!m_s.autoGpu) return;
    m_s.autoGpu = false;
    const QSignalBlocker b(m_autoGpu);
    m_autoGpu->setChecked(false);
}

void MainWindow::applyGpuAuto() {
    if (!m_s.autoGpu) return;
    QPointer<MainWindow> guard(this); // nvidia-smi may finish after the window is gone
    detectGpuArchOnce([this, guard](unsigned arch) {
        if (!guard || !m_s.autoGpu) return; // window closed, or the user took manual control meanwhile
        if (!m_overrideClass.isEmpty()) { // a game's profile is in use: the suggestion is for the settings under it
            suggestGpuPipeline(arch, m_preGameOverride.model, m_preGameOverride.resScale, m_preGameOverride.srPreset); save(); return;
        }
        int model = m_s.model, scale = m_s.resScale, sr = m_s.srPreset;
        suggestGpuPipeline(arch, model, scale, sr); // unknown GPU: keeps the stored choice
        if (model == m_s.model && scale == m_s.resScale && sr == m_s.srPreset) return;
        m_s.model = model; m_s.resScale = scale; m_s.srPreset = sr; save();
        {
            const QSignalBlocker b1(m_model), b2(m_res), b3(m_srModel);
            m_srModel->setCurrentIndex(qMax(0, m_srModel->findData(sr)));
            m_model->setCurrentIndex(model);
            m_res->setCurrentIndex(m_res->findData(m_s.upscaler ? scale : 100)); // off shows DLAA, as showUpscaling does
        }
        m_lf->setResScale(m_s.netScale());
        restartIfOn();
    });
}

void MainWindow::updateSr() {
    const QString path = srDllDir() + "/nvngx_dlss.dll";
    auto get = [this](bool ok) { if (ok && m_s.upscaler) restartIfOn(); };
    if (m_s.srEngine == "anr") { downloadSrEngine("anr", get); return; } // only offered while it is missing
    const bool native = srNative();
    if (!srReady(srDllDir(), native)) { downloadSr(get); return; }
    if (native) { m_srWarning->setText(tr("DLSS Super Resolution is up to date.")); m_srWarning->show(); return; } // pinned to the app's version
    if (!m_net) m_net = new QNetworkAccessManager(this);
    m_srDownload->setEnabled(false);
    m_srWarning->setText(tr("Checking for a newer DLSS Super Resolution…")); m_srWarning->show();
    QNetworkRequest q{QUrl(kSrDllApi)};
    q.setRawHeader("Accept", "application/vnd.github+json");
    q.setHeader(QNetworkRequest::UserAgentHeader, "dlss5-liveflow");
    q.setTransferTimeout(QNetworkRequest::DefaultTransferTimeout); // idle timeout: never let a stalled check wedge the buttons
    QNetworkReply *r = m_net->get(q);
    connect(r, &QNetworkReply::finished, this, [this, r, path, get] {
        r->deleteLater();
        m_srDownload->setEnabled(true);
        const QString latest = QJsonDocument::fromJson(r->readAll()).object().value("sha").toString();
        if (r->error() != QNetworkReply::NoError || latest.isEmpty()) {
            m_srWarning->setText(tr("Could not check for updates: ") + r->errorString()); return;
        }
        if (latest == gitBlobSha1(path)) { m_srWarning->setText(tr("DLSS Super Resolution is up to date.")); return; }
        downloadSr(get);
    });
}

void MainWindow::showSrInfo() {
    const bool anr = m_s.srEngine == "anr", anrHere = anr && anrReady();
    const bool detail = m_s.srEngine == "detail";
    m_srDownload->setVisible(!anrHere && !detail); // pinned to the app's version: nothing to update
    if (detail) { m_srInfo->setText(tr("Nothing to download")); return; }
    m_srDownload->setToolTip(anr ? tr("Downloads the ANR SDK (~56 MB) from its release on GitHub, or uses the one in your Downloads folder.")
                                 : tr("Downloads DLSS Super Resolution (~60 MB) from NVIDIA's public DLSS SDK on GitHub."));
    if (anr) {
        m_srInfo->setText(anrHere ? tr("ANR SDK, version %1").arg(kAnrVersion) : tr("ANR SDK, not downloaded"));
        m_srDownload->setText(tr("Download"));
        return;
    }
    const QString version = srFileVersion(srDllDir(), srNative());
    const bool have = !version.isEmpty();
    m_srInfo->setText(have ? tr("DLSS Super Resolution, version %1").arg(version) : tr("DLSS Super Resolution, not downloaded"));
    m_srDownload->setText(have ? tr("Update") : tr("Download"));
}

void MainWindow::downloadFile(const QUrl &url, const QString &path, const QString &what, QLabel *status,
                              std::function<void(bool ok, QString error)> done) {
    status->setText(tr("Downloading %1…").arg(what)); status->show();
    if (!m_net) m_net = new QNetworkAccessManager(this);
    downloadTo(m_net, url, path, [status, what](int percent) { status->setText(tr("Downloading %1… %2%").arg(what).arg(percent)); }, done);
}

// Whether DLSS Super Resolution would run without Wine: the two ways use different files.
bool MainWindow::srNative() const { Settings s = m_s; s.upscaler = true; s.srEngine = "dlss"; return runnerFor(s).native(); }

void MainWindow::runnerChanged() {
    showSrInfo();
    if (!m_s.dlssSr() || srReady(srDllDir(), srNative())) { restartIfOn(); return; }
    downloadSr([this](bool ok) { if (ok) restartIfOn(); });
}

bool MainWindow::srEngineReady(const QString &engine) const { return engine == "detail" || (engine == "anr" ? anrReady() : srReady(srDllDir(), srNative())); }

// With Upscaling on, an engine whose files are missing is downloaded first and the current one stays until then.
void MainWindow::chooseSrEngine(const QString &engine) {
    if (engine == m_s.srEngine) return;
    auto apply = [this, engine] {
        const QSignalBlocker b(m_srEngine);
        m_srEngine->setCurrentIndex(m_srEngine->findData(engine));
        m_srWarning->hide();
        m_s.srEngine = engine; save(); showUpscaling(); showSrInfo(); showRunner();
        if (m_s.upscaler) restartIfOn();
    };
    if (!m_s.upscaler || srEngineReady(engine)) { apply(); return; }
    { const QSignalBlocker b(m_srEngine); m_srEngine->setCurrentIndex(m_srEngine->findData(m_s.srEngine)); }
    downloadSrEngine(engine, [apply](bool ok) { if (ok) apply(); });
}

void MainWindow::downloadSrEngine(const QString &engine, std::function<void(bool ok)> done) {
    m_srEngine->setEnabled(false);
    auto after = [this, done](bool ok) { m_srEngine->setEnabled(true); done(ok); };
    if (engine != "anr") { downloadSr(after); return; }
    m_upscaler->setEnabled(false); m_srDownload->setEnabled(false);
    m_srWarning->setText(tr("Downloading %1…").arg(tr("the ANR SDK (~56 MB)"))); m_srWarning->show();
    if (!m_net) m_net = new QNetworkAccessManager(this);
    installAnr(m_net, anrRoot(), anrLocalArchive(), [this](int percent) { m_srWarning->setText(tr("Downloading %1… %2%").arg(tr("the ANR SDK (~56 MB)")).arg(percent)); },
               [this, after](bool ok, const QString &error) {
        m_upscaler->setEnabled(true); m_srDownload->setEnabled(true);
        showSrInfo();
        if (ok) m_srWarning->hide();
        else { m_srWarning->setText(tr("Could not get the ANR SDK: ") + error); m_srWarning->show(); }
        after(ok);
    });
}

void MainWindow::downloadSr(std::function<void(bool ok)> done) {
    // From NVIDIA's public DLSS SDK, into the app's ngx folder; a failed download keeps the one there.
    m_upscaler->setEnabled(false); m_srDownload->setEnabled(false);
    m_srWarning->setText(tr("Downloading %1…").arg(tr("NVIDIA DLSS Super Resolution (~60 MB)"))); m_srWarning->show();
    if (!m_net) m_net = new QNetworkAccessManager(this);
    downloadSrFile(m_net, srDllDir(), srNative(), [this](int percent) { m_srWarning->setText(tr("Downloading %1… %2%").arg(tr("NVIDIA DLSS Super Resolution (~60 MB)")).arg(percent)); },
                   [this, done](bool ok, const QString &error) {
        m_upscaler->setEnabled(true); m_srDownload->setEnabled(true);
        showSrInfo(); showRunner();
        if (ok) m_srWarning->hide();
        else { m_srWarning->setText(tr("Could not download DLSS Super Resolution: ") + error); m_srWarning->show(); }
        done(ok);
    });
}

void MainWindow::showFgNote(const QString &engine) {
    if (engine == "fsr")
        m_fgNote->setText(tr("AMD FSR 3.1 frame generation, on FLOW MFG's motion estimate. x2 only; the HUD comes out softer "
                             "than with FLOW MFG."));
    if (engine == "anr")
        m_fgNote->setText(tr("ANR frame generation, on FLOW MFG's motion estimate. For single-player and offline games only."));
    m_fgNote->setVisible(engine == "fsr" || engine == "anr");
}

void MainWindow::chooseFgEngine(const QString &engine) {
    auto showNote = [this, engine] { showFgNote(engine); showFrameGen(); };
    if (engine == "anr" && !anrReady()) {
        m_fgDownloading = true; m_fgEngine->setEnabled(false);
        m_fgNote->setText(tr("Downloading %1…").arg(tr("the ANR SDK (~56 MB)"))); m_fgNote->show();
        if (!m_net) m_net = new QNetworkAccessManager(this);
        installAnr(m_net, anrRoot(), anrLocalArchive(), [this](int percent) { m_fgNote->setText(tr("Downloading %1… %2%").arg(tr("the ANR SDK (~56 MB)")).arg(percent)); },
                   [this, engine](bool ok, const QString &error) {
            m_fgDownloading = false; m_fgEngine->setEnabled(m_s.fgEnabled);
            showSrInfo(); // the same files
            if (ok) { chooseFgEngine(engine); return; }
            const QSignalBlocker b(m_fgEngine);
            m_fgEngine->setCurrentIndex(m_fgEngine->findData(m_s.fgEngine));
            m_fgNote->setText(tr("Could not get the ANR SDK: ") + error); m_fgNote->show();
        });
        return;
    }
    if (engine != "dlss") { m_s.fgEngine = engine; save(); showNote(); applyFrameGen(); return; }
    const QString lib = dlssFgDir() + "/" + kFgLibName;
    if (!fgLibValid(dlssFgDir())) {
        m_fgDownloading = true; m_fgEngine->setEnabled(false);
        downloadFile(QUrl(kFgLibUrl), lib, tr("NVIDIA DLSS Frame Generation (~7 MB)"), m_fgNote, [this, engine](bool ok, const QString &error) {
            m_fgDownloading = false; m_fgEngine->setEnabled(m_s.fgEnabled);
            const bool valid = ok && fgLibValid(dlssFgDir());
            if (valid) { chooseFgEngine(engine); return; }
            const QSignalBlocker b(m_fgEngine);
            m_fgEngine->setCurrentIndex(m_fgEngine->findData(m_s.fgEngine));
            m_fgNote->setText(tr("Could not download DLSS Frame Generation: ") + (ok ? QCoreApplication::translate("NgxDll", "Checksum mismatch: the download was rejected.") : error)); m_fgNote->show();
        });
        return;
    }
    m_s.fgEngine = engine; save(); showNote();
    if (m_s.fgEnabled && dlssgOpenNeeded()) {
        // RTX 20/30: dlssg-open has to be in place when the app starts (DlssgOpen.h)
        m_fgNote->setText(tr("Restarting the app to turn DLSS Frame Generation on for this GPU…")); m_fgNote->show();
        m_lf->stop();
        QTimer::singleShot(300, this, [] { QStringList args = QCoreApplication::arguments(); args.removeAll("--tray"); dlssgOpenRelaunch(args); });
        return;
    }
    applyFrameGen();
}

#include "MainWindow.h"
#include <QSignalBlocker>
#include <QPointer>
#include <QFile>
#include <QFileInfo>
#include <QTimer>
#include "DlssgOpen.h"
#include <QScreen>
#include <QJsonObject>
#include <QJsonDocument>
#include "Style.h"
#include "NgxDll.h"
#include "WineEnv.h"
#include "AboutDialog.h"
#include "Language.h"
#include <QActionGroup>
#include <QToolButton>
#include <QFileDialog>
#include <QStandardItemModel>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSaveFile>
#include <QStandardPaths>
#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QGridLayout>
#include <QPainter>
#include <QScrollArea>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QRadioButton>
#include <QSlider>
#include <QStyleHints>
#include <QSystemTrayIcon>
#include <QVariantAnimation>

namespace {
QString custom() { return MainWindow::tr("Custom"); } // the last look: the sliders moved away from every preset
// The look combo shows these translated names; its item data keeps the English key that settings store.
QString lookDisplay(const QString &key) {
    if (key == QLatin1String("Faithful")) return MainWindow::tr("Faithful");
    if (key == QLatin1String("Natural")) return MainWindow::tr("Natural");
    if (key == QLatin1String("Strong / Cinematic")) return MainWindow::tr("Strong / Cinematic");
    if (key == QLatin1String("Extreme / Overdrive")) return MainWindow::tr("Extreme / Overdrive");
    return key;
}
// The grid every card body sits on: two equal columns.
QGridLayout *twoColumns() {
    auto *g = new QGridLayout; g->setHorizontalSpacing(28); g->setVerticalSpacing(12);
    g->setColumnStretch(0, 1); g->setColumnStretch(1, 1);
    g->setColumnMinimumWidth(0, 200); g->setColumnMinimumWidth(1, 200);
    return g;
}
// One cell: its name at the left, the control at the right edge (or filling the rest).
QHBoxLayout *field(const QString &name, QWidget *control, bool fill = false) {
    auto *h = new QHBoxLayout; h->setSpacing(12);
    auto *label = new QLabel(name); label->setBuddy(control);
    h->addWidget(label);
    if (!fill) h->addStretch();
    h->addWidget(control, fill ? 1 : 0);
    return h;
}
QSlider *slider(const char *name, int lo, int hi) {
    auto *s = new Slider;
    s->setObjectName(name); s->setRange(lo, hi);
    return s;
}
}

MainWindow::MainWindow(LiveFlow *lf, const QString &settingsFile, const QString &ngxDir, QWidget *parent)
    : QWidget(parent), m_lf(lf), m_file(settingsFile), m_s(Settings::load(settingsFile)) {
    setWindowTitle("DLSS 5 Live Flow");
    setStyleSheet(appStyleSheet());
    resize(860, 760);
    m_saveSoon.setSingleShot(true); m_saveSoon.setInterval(300);
    connect(&m_saveSoon, &QTimer::timeout, this, &MainWindow::save);
    m_fade = new QVariantAnimation(this);
    m_fade->setDuration(500); m_fade->setEasingCurve(QEasingCurve::InOutCubic);
    connect(m_fade, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) { m_darkness = v.toReal(); update(); });
    connect(m_fade, &QVariantAnimation::finished, this, [this] { m_bg[!m_dark] = {}; });
    setDarkBackground(systemIsDark(), false);
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] { setDarkBackground(systemIsDark()); });

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 12, 0, 0);
    // top bar: title, state, on/off
    auto *topRow = new QHBoxLayout; topRow->setContentsMargins(16, 0, 16, 0);
    auto *top = new QFrame; top->setObjectName("topBar");
    auto *topL = new QHBoxLayout(top); topL->setContentsMargins(20, 5, 5, 5);
    auto *title = new QLabel("DLSS 5  ·  LIVE FLOW"); title->setObjectName("topTitle");
    m_status = new QLabel(tr("Off")); m_status->setObjectName("status");
    m_onOff = new QPushButton(tr("Turn on")); m_onOff->setObjectName("onOff"); m_onOff->setCursor(Qt::PointingHandCursor);
    topL->addWidget(title); topL->addSpacing(16); topL->addWidget(m_status, 1); topL->addWidget(m_onOff);
    QWidget *menuButton = appMenuButton();
    topRow->addWidget(menuButton, 0, Qt::AlignVCenter); topRow->addStretch(); topRow->addWidget(top, 0); topRow->addStretch();
    topRow->addSpacing(menuButton->sizeHint().width()); // keeps the bar centred
    top->setMinimumWidth(560);
    outer->addLayout(topRow);

    auto *scroll = new QScrollArea; scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame);
    auto *page = new QWidget; page->setObjectName("scrollBody");
    auto *col = new QVBoxLayout(page); col->setContentsMargins(0, 12, 0, 16);
    auto *center = new QHBoxLayout; center->addStretch();
    auto *cards = new QVBoxLayout; cards->setSpacing(12);
    center->addLayout(cards, 0); center->addStretch();
    col->addLayout(center); col->addStretch();
    scroll->setWidget(page);
    outer->addWidget(scroll);

    m_error = new QLabel; m_error->setObjectName("error"); m_error->setWordWrap(true); m_error->hide();
    cards->addWidget(m_error);

    // CAPTURA
    auto *cap = new Card(tr("Capture"));
    auto *capRow = new QHBoxLayout;
    auto *segment = new QFrame; segment->setObjectName("segment");
    auto *segL = new QHBoxLayout(segment); segL->setContentsMargins(3, 3, 3, 3); segL->setSpacing(0);
    m_window = new Pill(tr("Single window")); m_window->setObjectName("modeWindow");
    m_screen = new Pill(tr("Whole screen")); m_screen->setObjectName("modeScreen");
    segL->addWidget(m_window); segL->addWidget(m_screen);
    auto *change = new QPushButton(tr("Change window")); change->setObjectName("changeWindow"); change->setCursor(Qt::PointingHandCursor);
    change->setToolTip(tr("Forgets the chosen window: KDE asks again on the next start."));
    // Whole screen: which monitor (Auto = the primary, whichever it is at start)
    m_monitor = new Combo; m_monitor->setObjectName("monitor");
    m_monitor->setToolTip(tr("The monitor captured in whole-screen mode. Auto always takes the primary monitor."));
    m_monitor->setMinimumWidth(260);
    fillMonitors();
    connect(m_monitor, &QComboBox::currentIndexChanged, this, [this] {
        if (m_monitor->currentIndex() < 0) return;
        m_s.monitor = m_monitor->currentData().toString(); save(); restartIfOn();
    });
    for (auto sig : {&QGuiApplication::screenAdded, &QGuiApplication::screenRemoved})
        connect(qGuiApp, sig, this, [this] { fillMonitors(); });
    connect(qGuiApp, &QGuiApplication::primaryScreenChanged, this, [this] { fillMonitors(); });
    m_monitorField = new QWidget; m_monitorField->setObjectName("monitorField");
    { auto *h = new QHBoxLayout(m_monitorField); h->setContentsMargins(0, 0, 0, 0); h->setSpacing(12);
      h->addWidget(new QLabel(tr("Monitor"))); h->addWidget(m_monitor); }
    m_changeWindow = change;
    capRow->addWidget(segment); capRow->addStretch(); capRow->addWidget(change); capRow->addWidget(m_monitorField);
    connect(change, &QPushButton::clicked, this, [this] {
        m_s.restoreToken.clear(); save();
        restartIfOn(); // running: the portal's picker comes up right away
    });
    m_warning = new QLabel(tr("In whole-screen mode the effect does not show in recordings or streams (Sunshine/OBS)."));
    m_warning->setObjectName("screenWarning"); m_warning->setWordWrap(true);
    cap->body()->addLayout(capRow); cap->body()->addWidget(m_warning);

    // HUD / OVERLAY: a global switch in the header, then which stats are drawn over the video
    auto *hudCard = new Card(tr("HUD / Overlay"));
    const std::pair<QString, bool Settings::*> hudFields[] = {
        {tr("FPS"), &Settings::hudFps}, {tr("Frame time"), &Settings::hudFrameTime},
        {tr("DLSS time"), &Settings::hudNet}, {tr("Input latency"), &Settings::hudLatency}};
    const QStringList hudTips = {
        tr("Real frames per second, with the generated ones in parentheses."),
        tr("Average time between real frames."),
        tr("Time the DLSS network takes per frame."),
        tr("Capture to processed frame: the game's own latency before capture is not counted.")};
    const QStringList hudNames = {"hudFps", "hudFrameTime", "hudNet", "hudLatency"};
    auto *hudStats = new QWidget; // one parent: the global switch enables all four stats at once
    auto *hudGrid = twoColumns(); hudGrid->setContentsMargins(0, 0, 0, 0); hudStats->setLayout(hudGrid);
    for (int i = 0; i < 4; i++) {
        auto *t = new Toggle; t->setObjectName(hudNames[i]);
        t->setToolTip(hudTips[i]);
        t->setChecked(m_s.*(hudFields[i].second));
        bool Settings::*fld = hudFields[i].second;
        connect(t, &QCheckBox::toggled, this, [this, fld](bool on) { m_s.*fld = on; save(); m_lf->setHud(m_s); });
        hudGrid->addLayout(field(hudFields[i].first, t), i / 2, i % 2);
    }
    hudCard->body()->addWidget(hudStats);
    auto *hud = new Toggle; hud->setObjectName("hud");
    hud->setToolTip(tr("Shows the HUD over the video. Off hides it and keeps the stats you chose."));
    hud->setChecked(m_s.hudEnabled); hudStats->setEnabled(m_s.hudEnabled);
    connect(hud, &QCheckBox::toggled, this, [this, hudStats](bool on) { m_s.hudEnabled = on; hudStats->setEnabled(on); save(); m_lf->setHud(m_s); });
    hudCard->setHeadSwitch(tr("HUD"), hud);

    // EFEITO: look and passes, then a 2x2 grid of sliders with their value, as the original
    auto *eff = new Card(tr("Effect")); eff->setObjectName("effectCard");
    m_look = new Combo; m_look->setObjectName("look");
    for (const auto &l : looks()) m_look->addItem(lookDisplay(l.first), l.first);
    m_look->addItem(custom());
    m_passes = new Combo; m_passes->setObjectName("passes");
    for (int i = 1; i <= 3; i++) m_passes->addItem(QString("%1x").arg(i), i);
    m_passes->setToolTip(tr("How many times the network runs on each frame. Each extra pass costs another full network run."));
    auto *grid = twoColumns();
    m_style = new Combo; m_style->setObjectName("style"); // DLSSNR.Style, as the original's Modelo
    for (const QString &n : {tr("Default"), tr("Natural"), tr("Cinematic")}) m_style->addItem(n);
    grid->addLayout(field(tr("Look"), m_look, true), 0, 0); grid->addLayout(field(tr("Style"), m_style), 0, 1);
    m_intensity = slider("intensity", 0, 300); m_tone = slider("localTone", 0, 200);
    m_structure = slider("localStructure", 0, 200); m_skin = slider("skinStructure", -100, 250);
    const std::pair<QString, QSlider *> items[] = {{tr("Intensity"), m_intensity}, {tr("Local tone"), m_tone},
                                                        {tr("Local structure"), m_structure}, {tr("Skin structure"), m_skin}};
    for (int i = 0; i < 4; i++) {
        QSlider *sl = items[i].second;
        auto *value = new QLabel; value->setObjectName(sl->objectName() + "Value"); value->setProperty("role", "value");
        value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        connect(sl, &QSlider::valueChanged, value, [value](int v) { value->setText(QString::number(v / 100.0, 'f', 2)); });
        auto *head = new QHBoxLayout; head->addWidget(new QLabel(items[i].first)); head->addStretch(); head->addWidget(value);
        auto *cell = new QVBoxLayout; cell->setSpacing(6); cell->addLayout(head); cell->addWidget(sl);
        grid->addLayout(cell, 1 + i / 2, i % 2);
    }
    eff->body()->addLayout(grid);
    m_back = new QPushButton(tr("Back to the look")); m_back->setObjectName("flat"); m_back->setCursor(Qt::PointingHandCursor);
    eff->body()->addWidget(m_back, 0, Qt::AlignHCenter);

    // GERAÇÃO DE QUADROS
    auto *fgCard = new Card(tr("Frame generation"));
    m_fg = new Toggle; m_fg->setObjectName("fg");
    m_mult = new Combo; m_mult->setObjectName("fgMultiplier");
    for (int i = 2; i <= 6; i++) m_mult->addItem(QString("x%1").arg(i), i);
    for (QComboBox *c : {m_passes, m_mult}) c->setFixedWidth(104); // the toggle's width: one right-hand column of controls
    m_style->setFixedWidth(170); // fits "Cinematográfico", the longest style name across languages
    auto *fgGrid = twoColumns();
    m_fgEngine = new Combo; m_fgEngine->setObjectName("fgEngine");
    m_fgEngine->addItem("FLOW MFG", QString("flow"));
    m_fgEngine->addItem("NVIDIA DLSS FG", QString("dlss"));
    m_fgEngine->addItem("AMD FSR 3.1 FG", QString("fsr"));
    m_fgEngine->setToolTip(tr("FLOW MFG is made for captured images; DLSS FG is NVIDIA's (downloaded on first use); FSR 3.1 FG is AMD's (x2 only)."));
    m_fgEngine->setMinimumWidth(180);
    fgGrid->addLayout(field(tr("Frame generation"), m_fg), 0, 0); fgGrid->addLayout(field(tr("Multiplier"), m_mult), 0, 1);
    fgGrid->addLayout(field(tr("Generator"), m_fgEngine, true), 1, 0, 1, 2);
    fgCard->body()->addLayout(fgGrid);
    m_fgNote = new QLabel; m_fgNote->setObjectName("hint"); m_fgNote->setWordWrap(true); m_fgNote->hide();
    fgCard->body()->addWidget(m_fgNote);

    // REDE: the DLSS 5 DLL in use, replaceable any time
    m_ngxDir = ngxDir.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/ngx" : ngxDir;
    auto *netCard = new Card(tr("DLSS 5 network"));
    auto *netRow = new QHBoxLayout;
    m_dllInfo = new QLabel; m_dllInfo->setObjectName("dllInfo");
    netRow->addWidget(m_dllInfo); netRow->addStretch();
    auto dllBtn = [netRow](const char *name, const QString &text, const QString &tip) {
        auto *b = new QPushButton(text); b->setObjectName(name); b->setCursor(Qt::PointingHandCursor); b->setToolTip(tip);
        netRow->addWidget(b); return b;
    };
    // The updater only shows for DLLs this app downloaded; manual ones get Change/Remove only.
    m_dllDownload = dllBtn("dllDownload", tr("Download"), tr("Downloads the latest nvngx_dlssnr.dll from the app's releases, verified by SHA256SUMS."));
    m_dllUpdate = dllBtn("dllUpdate", tr("Update"), tr("Checks the app's releases for a newer nvngx_dlssnr.dll."));
    m_dllRemove = dllBtn("dllRemove", tr("Remove"), tr("Forgets the DLL. The download option comes back."));
    m_changeDll = dllBtn("changeDll", tr("Change DLL"), tr("Picks another nvngx_dlssnr.dll (or the folder holding it)."));
    connect(m_changeDll, &QPushButton::clicked, this, [this] {
        const QString f = QFileDialog::getOpenFileName(this, "nvngx_dlssnr.dll", QFileInfo(m_s.dllPath).absolutePath(), "DLL (*.dll)");
        if (!f.isEmpty()) useDll(f);
    });
    connect(m_dllDownload, &QPushButton::clicked, this, &MainWindow::downloadDll);
    connect(m_dllUpdate, &QPushButton::clicked, this, &MainWindow::checkDllUpdate);
    connect(m_dllRemove, &QPushButton::clicked, this, &MainWindow::removeDll);
    m_dllNote = new QLabel; m_dllNote->setObjectName("dllNote"); m_dllNote->setWordWrap(true); m_dllNote->hide();
    netCard->body()->addLayout(netRow);
    netCard->body()->addWidget(m_dllNote);
    showDllInfo();
    updateDllButtons();
    m_model = new Combo; m_model->setObjectName("model");
    m_model->addItem(tr("Fast"), 0); m_model->addItem(tr("Quality"), 1);
    m_model->setFixedWidth(132); // fits tr("Quality")
    m_model->setToolTip(tr("The 310.9.16 DLL has two models. Quality costs about twice the network time per frame."));
    m_model->setCurrentIndex(m_s.model);
    connect(m_model, &QComboBox::currentIndexChanged, this, [this](int i) {
        manualGpuChoice(); m_s.model = i; save(); restartIfOn();
    });

    // DLSS SR: NVIDIA's nvngx_dlss.dll, downloaded from its public SDK (first use of Upscaling, or here)
    auto *srRow = new QHBoxLayout;
    m_srInfo = new QLabel; m_srInfo->setObjectName("srInfo");
    m_srDownload = new QPushButton; m_srDownload->setObjectName("srDownload"); m_srDownload->setCursor(Qt::PointingHandCursor);
    m_srDownload->setToolTip(tr("Downloads nvngx_dlss.dll (~60 MB) from NVIDIA's public DLSS SDK on GitHub."));
    srRow->addWidget(m_srInfo); srRow->addStretch(); srRow->addWidget(m_srDownload);
    netCard->body()->addLayout(srRow);
    showSrInfo();
    connect(m_srDownload, &QPushButton::clicked, this, &MainWindow::updateSr);
    // Wine / Proton: where the network runs; DLSS SR needs a Proton (its DXVK-NVAPI)
    auto *wine = new Combo; wine->setObjectName("wine");
    wine->setToolTip(tr("The Wine or Proton the network runs in. DLSS Super Resolution needs a Proton."));
    for (const WineInfo &w : findWines())
        wine->addItem(w.label, w.wineBin);
    if (const int i = wine->findData(m_s.winePath); i >= 0) wine->setCurrentIndex(i);
    else if (!m_s.winePath.isEmpty()) wine->insertItem(0, m_s.winePath, m_s.winePath), wine->setCurrentIndex(0);
    connect(wine, &QComboBox::currentIndexChanged, this, [this, wine] { m_s.winePath = wine->currentData().toString(); save(); restartIfOn(); });
    netCard->body()->addLayout(field(tr("Wine / Proton"), wine, true));
    auto *netGrid = twoColumns();
    netGrid->addLayout(field(tr("Model"), m_model), 0, 0); netGrid->addLayout(field(tr("Passes"), m_passes), 0, 1);
    // Upscaling: off runs the network at the window's size; on runs it at the chosen share and DLSS SR
    // (with sub-pixel jitter) rebuilds the full size.
    m_upscaler = new Toggle; m_upscaler->setObjectName("upscaler");
    m_upscaler->setToolTip(tr("Runs the network at a lower resolution and uses NVIDIA DLSS Super Resolution (downloaded the first time) to bring it back to the window's size."));
    m_upscaler->setChecked(m_s.upscaler);
    m_res = new Combo; m_res->setObjectName("resScale");
    for (auto [n, p] : {std::pair{tr("Ultra Performance (33%)"), 33}, {tr("Performance (50%)"), 50}, {tr("Balanced (58%)"), 58},
                        {tr("Quality (67%)"), 67}, {QString("DLAA (100%)"), 100}}) // DLAA is NVIDIA's abbreviation, stays as-is
        m_res->addItem(n, p);
    netGrid->addLayout(field(tr("Upscaling"), m_upscaler), 1, 0); netGrid->addLayout(field(tr("Resolution"), m_res, true), 1, 1);
    auto *srModel = new Combo; srModel->setObjectName("srModel");
    srModel->setToolTip(tr("DLSS SR model. Automatic follows NVIDIA: K at Quality and Balanced, M at Performance, L at Ultra Performance."));
    for (auto [n, p] : {std::pair{tr("Automatic"), 0}, {tr("Preset %1").arg(QLatin1String("J")), 10}, {tr("Preset %1").arg(QLatin1String("K")), 11}, {tr("Preset %1").arg(QLatin1String("L")), 12}, {tr("Preset %1").arg(QLatin1String("M")), 13}}) srModel->addItem(n, p);
    srModel->setCurrentIndex(qMax(0, srModel->findData(m_s.srPreset)));
    netGrid->addLayout(field(tr("SR model"), srModel, true), 2, 1);
    connect(srModel, &QComboBox::currentIndexChanged, this, [this, srModel] { manualGpuChoice(); m_s.srPreset = srModel->currentData().toInt(); save(); restartIfOn(); });
    netCard->body()->addLayout(netGrid);
    m_srWarning = new QLabel; m_srWarning->setObjectName("srWarning"); m_srWarning->setWordWrap(true); m_srWarning->hide();
    netCard->body()->addWidget(m_srWarning);
    connect(m_res, &QComboBox::currentIndexChanged, this, [this] {
        manualGpuChoice();
        if (!m_s.upscaler) return; // showing DLAA (100%) while off; the choice stays for when it is on
        m_s.resScale = m_res->currentData().toInt(); m_lf->setResScale(m_s.netScale()); save();
    });
    connect(m_upscaler, &QCheckBox::toggled, this, [this](bool on) {
        if (on && !isSrDll(srDllDir() + "/nvngx_dlss.dll")) { // first use: download, then turn on
            const QSignalBlocker b(m_upscaler); m_upscaler->setChecked(false);
            downloadSr([this](bool ok) {
                if (!ok) return;
                const QSignalBlocker b(m_upscaler); m_upscaler->setChecked(true);
                m_s.upscaler = true; save(); showUpscaling(); restartIfOn();
            });
            return;
        }
        m_srWarning->hide();
        m_s.upscaler = on; save(); showUpscaling(); restartIfOn(); // the worker loads DLSS SR at start
    });
    m_autoGpu = new Toggle; m_autoGpu->setObjectName("autoGpu");
    m_autoGpu->setToolTip(tr("Picks the model and the resolution share from the GPU generation. Choosing by hand turns it off."));
    m_autoGpu->setChecked(m_s.autoGpu);
    netGrid->addLayout(field(tr("Auto (GPU)"), m_autoGpu), 2, 0);
    connect(m_autoGpu, &QCheckBox::toggled, this, [this](bool on) {
        m_s.autoGpu = on; save();
        if (on) applyGpuAuto();
    });

    for (Card *c : {cap, hudCard, eff, fgCard, netCard}) { c->setFixedWidth(620); cards->addWidget(c); }
    applyGpuAuto();
    showUpscaling();
    auto *hint = new QLabel(tr("Ctrl+Alt+L turns it on and off from anywhere. Closing the window keeps the app in the tray."));
    hint->setObjectName("hint"); hint->setAlignment(Qt::AlignCenter);
    cards->addWidget(hint, 0, Qt::AlignHCenter);

    // initial state from the settings
    m_updating = true;
    (m_s.mode == Settings::Mode::Screen ? m_screen : m_window)->setChecked(true);
    m_changeWindow->setVisible(m_s.mode != Settings::Mode::Screen); m_monitorField->setVisible(m_s.mode == Settings::Mode::Screen);
    m_warning->setVisible(m_s.mode == Settings::Mode::Screen);
    const int li = m_look->findData(m_s.look);
    m_look->setCurrentIndex(li >= 0 ? li : m_look->count() - 1);
    m_presetName = li >= 0 && m_s.look != custom() ? m_s.look : "Natural";
    showParams(m_s.params);
    m_fg->setChecked(m_s.fgEnabled);
    m_fgEngine->setCurrentIndex(qMax(0, m_fgEngine->findData(m_s.fgEngine)));
    showFgNote(m_s.fgEngine);
    m_mult->setCurrentIndex(qBound(2, m_s.fgMultiplier, 6) - 2);
    m_passes->setCurrentIndex(qBound(1, m_s.passes, 3) - 1);
    m_updating = false;
    m_lf->setParams(m_s.params);
    m_lf->setPasses(m_s.passes);
    m_lf->setHud(m_s);

    connect(m_onOff, &QPushButton::clicked, this, &MainWindow::toggle);
    connect(m_look, &QComboBox::currentIndexChanged, this, &MainWindow::applyLook);
    for (QSlider *s : {m_intensity, m_tone, m_structure, m_skin}) connect(s, &QSlider::valueChanged, this, &MainWindow::onSlider);
    connect(m_style, &QComboBox::currentIndexChanged, this, [this] { onSlider(); save(); });
    connect(m_back, &QPushButton::clicked, this, [this] { m_look->setCurrentIndex(m_look->findData(m_presetName)); applyLook(m_look->currentIndex()); });
    connect(m_screen, &QRadioButton::toggled, this, [this](bool screen) {
        m_warning->setVisible(screen);
        m_changeWindow->setVisible(!screen); m_monitorField->setVisible(screen);
        m_s.mode = screen ? Settings::Mode::Screen : Settings::Mode::Window;
        save(); restartIfOn();
    });
    connect(m_passes, &QComboBox::currentIndexChanged, this, [this](int i) { m_s.passes = i + 1; m_lf->setPasses(m_s.passes); save(); });
    connect(m_fg, &QCheckBox::toggled, this, [this](bool on) {
        m_s.fgEnabled = on; save();
        if (on && m_s.fgEngine == "dlss") chooseFgEngine("dlss"); else restartIfOn(); // may need the restart for dlssg-open
    });
    connect(m_fgEngine, &QComboBox::currentIndexChanged, this, [this] { chooseFgEngine(m_fgEngine->currentData().toString()); });
    connect(m_lf, &LiveFlow::notice, this, [this](const QString &m) { m_fgNote->setText(m); m_fgNote->show(); });
    connect(m_mult, &QComboBox::currentIndexChanged, this, [this](int i) { m_s.fgMultiplier = i + 2; save(); if (m_s.fgEnabled) restartIfOn(); });

    // Resolution and SR model start at the same x whatever the language: their names as wide as the wider one
    // (measured here, with the window's style and font applied)
    QList<QLabel *> names;
    for (QLabel *l : findChildren<QLabel *>())
        if (l->buddy() && (l->buddy()->objectName() == "resScale" || l->buddy()->objectName() == "srModel")) { l->ensurePolished(); names << l; }
    int nameWidth = 0;
    for (QLabel *l : names) nameWidth = qMax(nameWidth, l->sizeHint().width());
    for (QLabel *l : names) l->setFixedWidth(nameWidth);
    // the buttons at the card's right edge (Change DLL, Download/Update) as one column, whatever their text
    QList<QPushButton *> edge = {findChild<QPushButton *>("changeDll"), m_srDownload};
    int edgeWidth = 0;
    for (QPushButton *b : edge) {
        b->ensurePolished();
        for (const QString &t : {b->text(), tr("Download"), tr("Update")}) edgeWidth = qMax(edgeWidth, b->fontMetrics().horizontalAdvance(t));
    }
    for (QPushButton *b : edge) b->setFixedWidth(qMax(edgeWidth + 40, b->sizeHint().width()));
    connect(m_lf, &LiveFlow::stateChanged, this, &MainWindow::showState);
    connect(m_lf, &LiveFlow::targetClass, this, &MainWindow::onTargetClass);
    showState(m_lf->state(), {}); // a window made again (another language) while Live Flow runs
    connect(m_lf, &LiveFlow::stats, this, [this](double fps, double ms, QSize size) {
        m_status->setText(QString(tr("%1 fps · %2 ms per frame · %3×%4")).arg(fps, 0, 'f', 0).arg(ms, 0, 'f', 1).arg(size.width()).arg(size.height()));
    });
    connect(m_lf, &LiveFlow::restoreTokenChanged, this, [this](const QByteArray &t) { m_s.restoreToken = t; save(); });

    if (QSystemTrayIcon::isSystemTrayAvailable()) {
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
}

MainWindow::~MainWindow() { if (m_saveSoon.isActive()) save(); }

void MainWindow::showState(LiveFlow::State st, const QString &msg) {
    const bool on = st == LiveFlow::State::Running || st == LiveFlow::State::Starting;
    m_onOff->setText(on ? tr("Turn off") : tr("Turn on"));
    m_onOff->setProperty("on", on); m_onOff->style()->unpolish(m_onOff); m_onOff->style()->polish(m_onOff);
    m_error->setText(msg); m_error->setVisible(st == LiveFlow::State::Error || (!on && !msg.isEmpty()));
    if (st == LiveFlow::State::Starting) m_status->setText(tr("Starting…"));
    else if (!on) m_status->setText(tr("Off"));
}

// The round button at the top left: Language and About.
QWidget *MainWindow::appMenuButton() {
    auto *b = new QToolButton; b->setObjectName("appMenu");
    b->setFixedSize(40, 40); b->setCursor(Qt::PointingHandCursor); b->setToolTip(tr("Menu"));
    QPixmap icon(QSize(18, 18) * devicePixelRatioF()); icon.setDevicePixelRatio(devicePixelRatioF()); icon.fill(Qt::transparent);
    { QPainter p(&icon); p.setRenderHint(QPainter::Antialiasing);
      p.setPen(QPen(QColor(255, 255, 255, 225), 2, Qt::SolidLine, Qt::RoundCap));
      for (int y : {4, 9, 14}) p.drawLine(QPointF(2, y), QPointF(y == 9 ? 12 : 16, y)); }
    b->setIcon(QIcon(icon)); b->setIconSize(QSize(18, 18));
    auto *menu = new QMenu(b); menu->setObjectName("appMenuPopup");
    menu->setAttribute(Qt::WA_TranslucentBackground);
    menu->setWindowFlags(menu->windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    QMenu *lang = menu->addMenu(tr("Language"));
    lang->setAttribute(Qt::WA_TranslucentBackground);
    lang->setWindowFlags(lang->windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    auto *group = new QActionGroup(lang);
    for (const auto &[code, name] : languages()) {
        QAction *a = lang->addAction(name); a->setCheckable(true); a->setChecked(code == m_s.language); a->setData(code);
        group->addAction(a);
        connect(a, &QAction::triggered, this, [this, code] {
            if (code == m_s.language) return;
            m_s.language = code; save();
            emit languageRequested(code);
        });
    }
    menu->addSeparator();
    m_saveGame = menu->addAction(tr("Save preset for this game"));
    m_delGame = menu->addAction(tr("Remove this game's preset"));
    m_saveGame->setEnabled(false); m_delGame->setEnabled(false);
    connect(m_saveGame, &QAction::triggered, this, [this] { m_s.games[m_gameClass] = m_s.gameProfile(); save(); updateGameActions(); });
    connect(m_delGame, &QAction::triggered, this, [this] { m_s.games.remove(m_gameClass); save(); updateGameActions(); });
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

void MainWindow::bringUp() { showNormal(); raise(); activateWindow(); }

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

void MainWindow::updateGameActions() {
    m_saveGame->setEnabled(!m_gameClass.isEmpty());
    m_delGame->setEnabled(m_s.games.contains(m_gameClass));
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
    auto *srModel = findChild<QComboBox *>("srModel"); // a constructor local
    const QSignalBlocker b[] = {QSignalBlocker(m_fg), QSignalBlocker(m_fgEngine), QSignalBlocker(m_mult), QSignalBlocker(m_passes),
                                QSignalBlocker(m_model), QSignalBlocker(m_upscaler), QSignalBlocker(srModel)};
    const int li = m_look->findData(m_s.look);
    m_look->setCurrentIndex(li >= 0 ? li : m_look->count() - 1);
    m_presetName = li >= 0 && m_s.look != custom() ? m_s.look : "Natural";
    showParams(m_s.params);
    m_fg->setChecked(m_s.fgEnabled);
    m_fgEngine->setCurrentIndex(qMax(0, m_fgEngine->findData(m_s.fgEngine)));
    showFgNote(m_s.fgEngine);
    m_mult->setCurrentIndex(qBound(2, m_s.fgMultiplier, 6) - 2);
    m_passes->setCurrentIndex(qBound(1, m_s.passes, 3) - 1);
    m_model->setCurrentIndex(m_s.model);
    m_upscaler->setChecked(m_s.upscaler);
    srModel->setCurrentIndex(qMax(0, srModel->findData(m_s.srPreset)));
    showUpscaling();
    m_updating = was;
    m_lf->setParams(m_s.params);
    m_lf->setPasses(m_s.passes);
}

// Off: the network runs at full size, so Resolution shows DLAA (100%) and both choices sit greyed out.
void MainWindow::showUpscaling() {
    const QSignalBlocker b(m_res);
    m_res->setCurrentIndex(m_res->findData(m_s.upscaler ? m_s.resScale : 100));
    for (const char *name : {"resScale", "srModel"}) {
        auto *c = findChild<QComboBox *>(name);
        c->setEnabled(m_s.upscaler);
        for (QLabel *l : findChildren<QLabel *>()) if (l->buddy() == c) l->setEnabled(m_s.upscaler); // their names grey out with them
    }
    m_lf->setResScale(m_s.netScale());
}

void MainWindow::showParams(const LookParams &p) {
    const bool was = m_updating; m_updating = true;
    m_intensity->setValue(qRound(p.intensity * 100)); m_tone->setValue(qRound(p.localTone * 100));
    m_structure->setValue(qRound(p.localStructure * 100)); m_skin->setValue(qRound(p.skinStructure * 100));
    m_style->setCurrentIndex(p.style);
    m_updating = was;
}

void MainWindow::applyLook(int index) {
    if (m_updating) return;
    const QVariant data = m_look->itemData(index);
    if (!data.isValid()) return; // the Custom item carries no preset data
    const QString name = data.toString();
    bool found = false;
    LookParams p = lookByName(name, &found);
    if (!found) return;
    m_presetName = name;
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
    const bool was = m_updating; m_updating = true;
    m_look->setCurrentText(custom());
    m_updating = was;
    m_lf->setParams(m_s.params);
    m_saveSoon.start(); // each write waits for the disk
}

void MainWindow::save() {
    if (m_updating) return;
    m_saveSoon.stop();
    globalSettings().save(m_file);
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
    if (m_tray && m_tray->isVisible()) { hide(); e->ignore(); return; } // keeps running in the tray
    QWidget::closeEvent(e);
}

void MainWindow::setDarkBackground(bool dark, bool animate) {
    if (dark == m_dark && animate) return;
    m_dark = dark;
    m_fade->stop();
    if (!animate) { m_darkness = dark; m_bg[!dark] = {}; update(); return; }
    m_fade->setStartValue(m_darkness); m_fade->setEndValue(dark ? 1.0 : 0.0); // from where it is: a change mid-fade turns back
    m_fade->start();
}

bool MainWindow::backgroundAnimating() const { return m_fade->state() == QAbstractAnimation::Running; }

const QPixmap &MainWindow::background(bool dark) {
    // shortcut: drawn again at every new size (11 ms at 860x820, 44 ms at 4K); scale the old one while resizing if that ever drags
    QPixmap &pm = m_bg[dark];
    if (pm.deviceIndependentSize() != QSizeF(size()) || pm.devicePixelRatio() != devicePixelRatioF())
        pm = renderBackground(dark, size(), devicePixelRatioF());
    return pm;
}

void MainWindow::paintEvent(QPaintEvent *) {
    QPainter p(this);
    if (m_darkness < 1) p.drawPixmap(0, 0, background(false));
    p.setOpacity(m_darkness);
    if (m_darkness > 0) p.drawPixmap(0, 0, background(true));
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
    m_dllInfo->setText(cur.ok ? QString(tr("nvngx_dlssnr.dll  ·  version %1")).arg(cur.version)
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
        if (QComboBox *sm = findChild<QComboBox *>("srModel")) {
            const QSignalBlocker b(sm);
            sm->setCurrentIndex(qMax(0, sm->findData(sr)));
        }
        {
            const QSignalBlocker b1(m_model), b2(m_res);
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
    if (!isSrDll(path)) { downloadSr(get); return; }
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
    const QString path = srDllDir() + "/nvngx_dlss.dll";
    const bool have = isSrDll(path);
    m_srInfo->setText(have ? tr("DLSS Super Resolution  ·  version %1").arg(dllFileVersion(path)) : tr("DLSS Super Resolution  ·  not downloaded"));
    m_srDownload->setText(have ? tr("Update") : tr("Download"));
}

void MainWindow::downloadFile(const QUrl &url, const QString &path, const QString &what, QLabel *status,
                              std::function<void(bool ok, QString error)> done) {
    status->setText(tr("Downloading %1…").arg(what)); status->show();
    if (!m_net) m_net = new QNetworkAccessManager(this);
    QDir().mkpath(QFileInfo(path).absolutePath());
    auto *file = new QSaveFile(path, this);
    file->open(QIODevice::WriteOnly);
    QNetworkRequest rq{url};
    rq.setTransferTimeout(QNetworkRequest::DefaultTransferTimeout); // idle timeout: a stalled download aborts instead of leaving the buttons disabled
    QNetworkReply *r = m_net->get(rq);
    connect(r, &QNetworkReply::readyRead, this, [r, file] { file->write(r->readAll()); });
    connect(r, &QNetworkReply::downloadProgress, this, [status, what](qint64 got, qint64 total) {
        if (total > 0) status->setText(tr("Downloading %1… %2%").arg(what).arg(got * 100 / total));
    });
    connect(r, &QNetworkReply::finished, this, [r, file, done] {
        r->deleteLater();
        file->write(r->readAll());
        const bool ok = r->error() == QNetworkReply::NoError && file->commit();
        if (!ok) file->cancelWriting();
        file->deleteLater();
        done(ok, r->errorString());
    });
}

void MainWindow::downloadSr(std::function<void(bool ok)> done) {
    // nvngx_dlss.dll from NVIDIA's public DLSS SDK, into the app's ngx folder; a failed download keeps the one there.
    m_upscaler->setEnabled(false); m_srDownload->setEnabled(false);
    const QString path = srDllDir() + "/nvngx_dlss.dll";
    downloadFile(QUrl(kSrDllUrl), path, tr("NVIDIA DLSS Super Resolution (~60 MB)"), m_srWarning, [this, path, done](bool ok, const QString &error) {
        ok = ok && isSrDll(path);
        m_upscaler->setEnabled(true); m_srDownload->setEnabled(true);
        showSrInfo();
        if (ok) m_srWarning->hide();
        else { m_srWarning->setText(tr("Could not download DLSS Super Resolution: ") + error); m_srWarning->show(); }
        done(ok);
    });
}

void MainWindow::showFgNote(const QString &engine) {
    if (engine == "fsr")
        m_fgNote->setText(tr("AMD FSR 3.1 frame generation, on FLOW MFG's motion estimate. x2 only; the HUD comes out softer "
                             "than with FLOW MFG."));
    m_fgNote->setVisible(engine == "fsr");
}

void MainWindow::chooseFgEngine(const QString &engine) {
    auto showNote = [this, engine] { showFgNote(engine); };
    if (engine != "dlss") { m_s.fgEngine = engine; save(); showNote(); restartIfOn(); return; }
    const QString lib = dlssFgDir() + "/" + kFgLibName;
    if (!fgLibValid(dlssFgDir())) {
        m_fgEngine->setEnabled(false);
        downloadFile(QUrl(kFgLibUrl), lib, tr("NVIDIA DLSS Frame Generation (~7 MB)"), m_fgNote, [this, engine](bool ok, const QString &error) {
            m_fgEngine->setEnabled(true);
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
        QTimer::singleShot(300, this, [] { dlssgOpenRelaunch(QCoreApplication::arguments()); });
        return;
    }
    restartIfOn();
}

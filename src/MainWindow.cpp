#include "MainWindow.h"
#include "Style.h"
#include "NgxDll.h"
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
const QString kCustom = "Personalizado";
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
    m_status = new QLabel("Desligado"); m_status->setObjectName("status");
    m_onOff = new QPushButton("Ligar"); m_onOff->setObjectName("onOff"); m_onOff->setCursor(Qt::PointingHandCursor);
    topL->addWidget(title); topL->addSpacing(16); topL->addWidget(m_status, 1); topL->addWidget(m_onOff);
    topRow->addStretch(); topRow->addWidget(top, 0); topRow->addStretch();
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
    auto *cap = new Card("Captura");
    auto *capRow = new QHBoxLayout;
    auto *segment = new QFrame; segment->setObjectName("segment");
    auto *segL = new QHBoxLayout(segment); segL->setContentsMargins(3, 3, 3, 3); segL->setSpacing(0);
    m_window = new Pill("Janela específica"); m_window->setObjectName("modeWindow");
    m_screen = new Pill("Tela inteira"); m_screen->setObjectName("modeScreen");
    segL->addWidget(m_window); segL->addWidget(m_screen);
    auto *change = new QPushButton("Trocar janela"); change->setObjectName("changeWindow"); change->setCursor(Qt::PointingHandCursor);
    change->setToolTip("Esquece a janela escolhida: o KDE pergunta de novo ao ligar.");
    capRow->addWidget(segment); capRow->addStretch(); capRow->addWidget(change);
    connect(change, &QPushButton::clicked, this, [this] {
        m_s.restoreToken.clear(); save();
        restartIfOn(); // running: the portal's picker comes up right away
    });
    m_warning = new QLabel("No modo tela inteira o efeito não aparece em gravações nem no streaming (Sunshine/OBS).");
    m_warning->setObjectName("screenWarning"); m_warning->setWordWrap(true);
    cap->body()->addLayout(capRow); cap->body()->addWidget(m_warning);

    // EFEITO: look and passes, then a 2x2 grid of sliders with their value, as the original
    auto *eff = new Card("Efeito"); eff->setObjectName("effectCard");
    m_look = new Combo; m_look->setObjectName("look");
    for (const auto &l : looks()) m_look->addItem(l.first);
    m_look->addItem(kCustom);
    m_passes = new Combo; m_passes->setObjectName("passes");
    for (int i = 1; i <= 3; i++) m_passes->addItem(QString("%1x").arg(i), i);
    m_passes->setToolTip("Quantas vezes a rede é aplicada sobre o quadro. Cada passada a mais custa outra execução inteira da rede.");
    auto *grid = twoColumns();
    m_style = new Combo; m_style->setObjectName("style"); // DLSSNR.Style, as the original's Modelo
    for (const char *n : {"Padrão", "Natural", "Cinematic"}) m_style->addItem(n);
    grid->addLayout(field("Visual", m_look, true), 0, 0); grid->addLayout(field("Estilo", m_style), 0, 1);
    m_intensity = slider("intensity", 0, 300); m_tone = slider("localTone", 0, 200);
    m_structure = slider("localStructure", 0, 200); m_skin = slider("skinStructure", -100, 250);
    const std::pair<const char *, QSlider *> items[] = {{"Intensidade", m_intensity}, {"Tom local", m_tone},
                                                        {"Estrutura local", m_structure}, {"Estrutura da pele", m_skin}};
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
    m_back = new QPushButton("Voltar ao visual"); m_back->setObjectName("flat"); m_back->setCursor(Qt::PointingHandCursor);
    eff->body()->addWidget(m_back, 0, Qt::AlignHCenter);

    // GERAÇÃO DE QUADROS
    auto *fgCard = new Card("Geração de quadros  ·  FLOW MFG");
    m_fg = new Toggle; m_fg->setObjectName("fg");
    m_mult = new Combo; m_mult->setObjectName("fgMultiplier");
    for (int i = 2; i <= 6; i++) m_mult->addItem(QString("x%1").arg(i), i);
    for (QComboBox *c : {m_passes, m_mult}) c->setFixedWidth(104); // the toggle's width: one right-hand column of controls
    m_style->setFixedWidth(132); // fits "Cinematic"
    auto *fgGrid = twoColumns();
    fgGrid->addLayout(field("FLOW MFG", m_fg), 0, 0); fgGrid->addLayout(field("Multiplicador", m_mult), 0, 1);
    fgCard->body()->addLayout(fgGrid);

    // REDE: the DLSS 5 DLL in use, replaceable any time
    m_ngxDir = ngxDir.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/ngx" : ngxDir;
    auto *netCard = new Card("Rede do DLSS 5");
    auto *netRow = new QHBoxLayout;
    m_dllInfo = new QLabel; m_dllInfo->setObjectName("dllInfo");
    const NgxDllInfo cur = validateNgxDll(m_s.dllPath);
    m_dllInfo->setText(cur.ok ? QString("nvngx_dlssnr.dll  ·  versão %1").arg(cur.version) : QString("Nenhuma DLL válida escolhida"));
    auto *changeDll = new QPushButton("Trocar DLL"); changeDll->setObjectName("changeDll"); changeDll->setCursor(Qt::PointingHandCursor);
    changeDll->setToolTip("Escolhe outra nvngx_dlssnr.dll (ou a pasta que a contém).");
    netRow->addWidget(m_dllInfo); netRow->addStretch(); netRow->addWidget(changeDll);
    auto *model = new Combo; model->setObjectName("model");
    model->addItem("Rápido", 0); model->addItem("Qualidade", 1);
    model->setFixedWidth(132); // fits "Qualidade"
    model->setToolTip("A DLL 310.9.16 traz dois modelos. O de qualidade custa cerca de 2x o tempo da rede por quadro.");
    model->setCurrentIndex(m_s.model);
    connect(model, &QComboBox::currentIndexChanged, this, [this](int i) { m_s.model = i; save(); restartIfOn(); });

    netCard->body()->addLayout(netRow);
    auto *netGrid = twoColumns();
    netGrid->addLayout(field("Modelo", model), 0, 0); netGrid->addLayout(field("Passadas", m_passes), 0, 1);
    // Upscaling: off runs the network at the window's size; on runs it at the chosen share and DLSS SR
    // (with sub-pixel jitter) rebuilds the full size.
    m_upscaler = new Toggle; m_upscaler->setObjectName("upscaler");
    m_upscaler->setToolTip("Roda a rede numa resolução menor e usa o DLSS Super Resolution da NVIDIA (baixado na primeira vez) para voltar ao tamanho da janela.");
    m_upscaler->setChecked(m_s.upscaler);
    auto *res = new Combo; res->setObjectName("resScale");
    for (auto [n, p] : {std::pair{"Ultra Performance (33%)", 33}, {"Performance (50%)", 50}, {"Equilibrado (58%)", 58},
                        {"Qualidade (67%)", 67}, {"DLAA (100%)", 100}})
        res->addItem(n, p);
    netGrid->addLayout(field("Upscaling", m_upscaler), 1, 0); netGrid->addLayout(field("Resolução", res, true), 1, 1);
    auto *srModel = new Combo; srModel->setObjectName("srModel");
    srModel->setToolTip("Modelo do DLSS SR. Automático segue a NVIDIA: K em Qualidade e Equilibrado, M em Performance, L em Ultra Performance.");
    for (auto [n, p] : {std::pair{"Automático", 0}, {"Preset J", 10}, {"Preset K", 11}, {"Preset L", 12}, {"Preset M", 13}}) srModel->addItem(n, p);
    srModel->setCurrentIndex(qMax(0, srModel->findData(m_s.srPreset)));
    netGrid->addLayout(field("Modelo SR", srModel, true), 2, 1);
    connect(srModel, &QComboBox::currentIndexChanged, this, [this, srModel] { m_s.srPreset = srModel->currentData().toInt(); save(); restartIfOn(); });
    netCard->body()->addLayout(netGrid);
    m_srWarning = new QLabel; m_srWarning->setObjectName("srWarning"); m_srWarning->setWordWrap(true); m_srWarning->hide();
    netCard->body()->addWidget(m_srWarning);
    connect(res, &QComboBox::currentIndexChanged, this, [this, res] {
        if (!m_s.upscaler) return; // showing DLAA (100%) while off; the choice stays for when it is on
        m_s.resScale = res->currentData().toInt(); m_lf->setResScale(m_s.netScale()); save();
    });
    // Off: the network runs at full size, so Resolução shows DLAA (100%) and both choices sit greyed out.
    auto applyUp = [this, res, srModel, netCard] {
        const QSignalBlocker b(res);
        res->setCurrentIndex(res->findData(m_s.upscaler ? m_s.resScale : 100));
        res->setEnabled(m_s.upscaler); srModel->setEnabled(m_s.upscaler);
        for (QLabel *l : netCard->findChildren<QLabel *>()) // their names grey out with them (the card may not be in the window yet)
            if (l->buddy() == res || l->buddy() == srModel) l->setEnabled(m_s.upscaler);
        m_lf->setResScale(m_s.netScale());
        if (!m_srBusy && m_srWarning->text().startsWith("Baixando")) m_srWarning->hide();
    };
    connect(m_upscaler, &QCheckBox::toggled, this, [this, applyUp](bool on) {
        if (on && !isSrDll(srDllDir() + "/nvngx_dlss.dll")) { downloadSr(applyUp); return; }
        m_srWarning->hide();
        m_s.upscaler = on; save(); applyUp(); restartIfOn(); // the worker loads DLSS SR at start
    });
    applyUp();
    connect(changeDll, &QPushButton::clicked, this, [this] {
        const QString f = QFileDialog::getOpenFileName(this, "nvngx_dlssnr.dll", QFileInfo(m_s.dllPath).absolutePath(), "DLL (*.dll)");
        if (!f.isEmpty()) useDll(f);
    });

    for (Card *c : {cap, eff, fgCard, netCard}) { c->setFixedWidth(620); cards->addWidget(c); }
    auto *hint = new QLabel("Ctrl+Alt+L liga e desliga de qualquer lugar. Fechar a janela deixa o app na bandeja.");
    hint->setObjectName("hint"); hint->setAlignment(Qt::AlignCenter);
    cards->addWidget(hint, 0, Qt::AlignHCenter);

    // initial state from the settings
    m_updating = true;
    (m_s.mode == Settings::Mode::Screen ? m_screen : m_window)->setChecked(true);
    m_warning->setVisible(m_s.mode == Settings::Mode::Screen);
    const int li = m_look->findText(m_s.look);
    m_look->setCurrentIndex(li >= 0 ? li : m_look->count() - 1);
    m_presetName = li >= 0 && m_s.look != kCustom ? m_s.look : "Natural";
    showParams(m_s.params);
    m_fg->setChecked(m_s.fgEnabled);
    m_mult->setCurrentIndex(qBound(2, m_s.fgMultiplier, 6) - 2);
    m_passes->setCurrentIndex(qBound(1, m_s.passes, 3) - 1);
    m_updating = false;
    m_lf->setParams(m_s.params);
    m_lf->setPasses(m_s.passes);

    connect(m_onOff, &QPushButton::clicked, this, &MainWindow::toggle);
    connect(m_look, &QComboBox::currentIndexChanged, this, &MainWindow::applyLook);
    for (QSlider *s : {m_intensity, m_tone, m_structure, m_skin}) connect(s, &QSlider::valueChanged, this, &MainWindow::onSlider);
    connect(m_style, &QComboBox::currentIndexChanged, this, &MainWindow::onSlider);
    connect(m_back, &QPushButton::clicked, this, [this] { m_look->setCurrentText(m_presetName); applyLook(m_look->currentIndex()); });
    connect(m_screen, &QRadioButton::toggled, this, [this](bool screen) {
        m_warning->setVisible(screen);
        m_s.mode = screen ? Settings::Mode::Screen : Settings::Mode::Window;
        save(); restartIfOn();
    });
    connect(m_passes, &QComboBox::currentIndexChanged, this, [this](int i) { m_s.passes = i + 1; m_lf->setPasses(m_s.passes); save(); });
    connect(m_fg, &QCheckBox::toggled, this, [this](bool on) { m_s.fgEnabled = on; save(); restartIfOn(); });
    connect(m_mult, &QComboBox::currentIndexChanged, this, [this](int i) { m_s.fgMultiplier = i + 2; save(); if (m_s.fgEnabled) restartIfOn(); });

    connect(m_lf, &LiveFlow::stateChanged, this, [this](LiveFlow::State st, const QString &msg) {
        const bool on = st == LiveFlow::State::Running || st == LiveFlow::State::Starting;
        m_onOff->setText(on ? "Desligar" : "Ligar");
        m_onOff->setProperty("on", on); m_onOff->style()->unpolish(m_onOff); m_onOff->style()->polish(m_onOff);
        m_error->setText(msg); m_error->setVisible(st == LiveFlow::State::Error || (!on && !msg.isEmpty()));
        if (st == LiveFlow::State::Starting) m_status->setText("Ligando…");
        else if (!on) m_status->setText("Desligado");
    });
    connect(m_lf, &LiveFlow::stats, this, [this](double fps, double ms, QSize size) {
        m_status->setText(QString("%1 fps · %2 ms por quadro · %3×%4").arg(fps, 0, 'f', 0).arg(ms, 0, 'f', 1).arg(size.width()).arg(size.height()));
    });
    connect(m_lf, &LiveFlow::restoreTokenChanged, this, [this](const QByteArray &t) { m_s.restoreToken = t; save(); });

    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        m_tray = new QSystemTrayIcon(appIcon(), this);
        auto *menu = new QMenu(this);
        menu->addAction("Ligar/Desligar", this, &MainWindow::toggle);
        menu->addAction("Abrir", this, [this] { showNormal(); raise(); activateWindow(); });
        menu->addAction("Sair", qApp, &QApplication::quit);
        m_tray->setContextMenu(menu);
        m_tray->setToolTip("DLSS 5 Live Flow");
        connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
            if (r == QSystemTrayIcon::Trigger) { if (isVisible()) hide(); else { showNormal(); raise(); activateWindow(); } }
        });
        m_tray->show();
    }
}

void MainWindow::toggle() {
    if (m_lf->state() == LiveFlow::State::Running || m_lf->state() == LiveFlow::State::Starting) m_lf->stop();
    else m_lf->start(m_s);
}

void MainWindow::restartIfOn() {
    if (m_updating) return;
    if (m_lf->state() == LiveFlow::State::Running || m_lf->state() == LiveFlow::State::Starting) { m_lf->stop(); m_lf->start(m_s); }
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
    const QString name = m_look->itemText(index);
    if (name == kCustom) return;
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
    m_s.params = clampParams(p); m_s.look = kCustom;
    const bool was = m_updating; m_updating = true;
    m_look->setCurrentText(kCustom);
    m_updating = was;
    m_lf->setParams(m_s.params);
    save();
}

void MainWindow::save() {
    if (!m_updating) m_s.save(m_file);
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
    save();
    const NgxDllInfo info = validateNgxDll(r.path);
    m_dllInfo->setText(QString("nvngx_dlssnr.dll  ·  versão %1").arg(info.version));
    restartIfOn(); // the worker loads the DLL at start
    return true;
}

void MainWindow::downloadSr(std::function<void()> done) {
    // nvngx_dlss.dll from NVIDIA's public DLSS SDK, into the app's ngx folder; the toggle turns on once it's there.
    m_srBusy = true; m_upscaler->setEnabled(false);
    m_srWarning->setText("Baixando o DLSS Super Resolution da NVIDIA (~60 MB)…"); m_srWarning->show();
    if (!m_net) m_net = new QNetworkAccessManager(this);
    QDir().mkpath(srDllDir());
    auto *file = new QSaveFile(srDllDir() + "/nvngx_dlss.dll", this);
    file->open(QIODevice::WriteOnly);
    QNetworkReply *r = m_net->get(QNetworkRequest(QUrl(kSrDllUrl)));
    connect(r, &QNetworkReply::readyRead, this, [r, file] { file->write(r->readAll()); });
    connect(r, &QNetworkReply::downloadProgress, this, [this](qint64 got, qint64 total) {
        if (total > 0) m_srWarning->setText(QString("Baixando o DLSS Super Resolution da NVIDIA… %1%").arg(got * 100 / total));
    });
    connect(r, &QNetworkReply::finished, this, [this, r, file, done] {
        r->deleteLater();
        file->write(r->readAll());
        const bool ok = r->error() == QNetworkReply::NoError && file->commit() && isSrDll(srDllDir() + "/nvngx_dlss.dll");
        if (!ok) file->cancelWriting();
        file->deleteLater();
        m_srBusy = false; m_upscaler->setEnabled(true);
        const QSignalBlocker b(m_upscaler);
        m_upscaler->setChecked(ok);
        m_s.upscaler = ok; save();
        done();
        if (!ok) { m_srWarning->setText("Não consegui baixar o DLSS Super Resolution: " + r->errorString()); m_srWarning->show(); }
        else restartIfOn();
    });
}

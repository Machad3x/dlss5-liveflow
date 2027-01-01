#include "OptiPanel.h"
#include "Style.h"
#include "WineEnv.h"
#include <QButtonGroup>
#include <QClipboard>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFutureWatcher>
#include <QGuiApplication>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QPushButton>
#include <QSignalBlocker>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent>
#include <algorithm>

namespace {
QVBoxLayout *column(QWidget *w, int spacing) {
    auto *l = new QVBoxLayout(w); l->setContentsMargins(0, 0, 0, 0); l->setSpacing(spacing);
    return l;
}
// A choice: its name at the left, the control after it.
QWidget *line(const QString &name, QWidget *control) {
    auto *w = new QWidget; auto *h = new QHBoxLayout(w); h->setContentsMargins(0, 0, 0, 0); h->setSpacing(16);
    auto *label = new QLabel(name); label->setBuddy(control); label->setFixedWidth(160); label->setWordWrap(true);
    control->setAccessibleName(name); control->setMaximumWidth(460);
    if (auto *c = qobject_cast<QComboBox *>(control)) { c->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed); c->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon); c->setMinimumContentsLength(6); }
    h->addWidget(label); h->addWidget(control, 1000);
    h->addStretch(1);
    return w;
}
QString bytes(qint64 n) { return QLocale().formattedDataSize(n, n < (1 << 30) ? 0 : 1, QLocale::DataSizeTraditionalFormat); }
QPixmap rounded(const QImage &img, QSize size, qreal dpr) {
    QPixmap pm(size * dpr); pm.setDevicePixelRatio(dpr); pm.fill(Qt::transparent);
    QPainter p(&pm); p.setRenderHint(QPainter::Antialiasing); p.setRenderHint(QPainter::SmoothPixmapTransform);
    QPainterPath shape; shape.addRoundedRect(QRectF(QPointF(), QSizeF(size)), 8, 8);
    p.setClipPath(shape);
    if (img.isNull()) p.fillRect(QRect(QPoint(), size), QColor("#36424b")); else p.drawImage(QRect(QPoint(), size), img);
    return pm;
}
}

GameCard::GameCard(const SteamGame &game, bool installed, QWidget *parent)
    : QAbstractButton(parent), m_banner(rounded(game.banner, {230, 107}, devicePixelRatioF())), m_installed(installed), m_plain(game.banner.isNull()) {
    setText(game.name); setAccessibleName(game.name); setToolTip(game.name);
    if (installed) setAccessibleDescription(OptiPanel::tr("With OptiScaler"));
    setCursor(Qt::PointingHandCursor); setAttribute(Qt::WA_Hover); setFocusPolicy(Qt::TabFocus); setFixedSize(sizeHint());
}

void GameCard::paintEvent(QPaintEvent *) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    const QRectF pic(0, 0, 230, 107);
    p.drawPixmap(0, 0, m_banner);
    const bool focus = hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange);
    if (underMouse() || focus) { p.setPen(QPen(QColor(focus ? "#76b900" : "#eef2f4"), 2)); p.setBrush(Qt::NoBrush); p.drawRoundedRect(pic.adjusted(1, 1, -1, -1), 8, 8); }
    if (m_installed) p.drawPixmap(192, 8, checkMark(devicePixelRatioF()));
    QFont f = font(); p.setPen(QColor("#eef2f4"));
    if (m_plain) { f.setPixelSize(20); p.setFont(f); p.drawText(pic.adjusted(14, 30, -14, -6), Qt::AlignCenter | Qt::TextWordWrap, text()); }
    f.setPixelSize(15); p.setFont(f);
    p.drawText(QRectF(2, 112, 226, 26), Qt::AlignVCenter | Qt::AlignLeft, p.fontMetrics().elidedText(text(), Qt::ElideRight, 226));
}

void OptiPanel::resizeEvent(QResizeEvent *) { // side by side, a narrow window cuts their names
    m_sources->setDirection(width() < 560 ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
}

OptiPanel::OptiPanel(QWidget *parent) : QWidget(parent) {
    auto *v = column(this, 0);

    m_library = new QWidget; v->addWidget(m_library);
    auto *l = column(m_library, 24);
    auto *head = new QVBoxLayout; head->setSpacing(8);
    head->addWidget(textLabel("OptiScaler", "title"));
    head->addWidget(textLabel(tr("Puts DLSS 5 inside the game itself, without capturing the screen. Pick a game."), "note", true));
    l->addLayout(head);
    m_search = new QLineEdit; m_search->setObjectName("optiSearch"); m_search->setPlaceholderText(tr("Search")); m_search->setAccessibleName(tr("Search")); m_search->setClearButtonEnabled(true); m_search->setFixedWidth(260);
    auto *folder = pushButton(tr("Choose a game folder"), "", "optiFolder"), *again = pushButton(tr("Search again"), "", "optiRescan");
    auto *tools = new Flow(12); tools->addWidget(m_search); tools->addWidget(folder); tools->addWidget(again);
    l->addLayout(tools);
    m_found = textLabel({}, "note", true); m_found->setObjectName("optiFound"); l->addWidget(m_found);
    m_cards = new QWidget; m_flow = new Flow(18, 14, m_cards); l->addWidget(m_cards);
    m_clear = pushButton({}, "", "optiClear");
    m_clear->setToolTip(tr("The downloads are kept to install in another game without getting them again. The games are not touched."));
    auto *foot = new Flow(12); foot->addWidget(m_clear); l->addLayout(foot);

    m_game = new QWidget; m_game->hide(); v->addWidget(m_game);
    auto *g = column(m_game, 22);
    auto *back = pushButton(tr("All games"), "", "optiBack");
    auto *backRow = new Flow(12); backRow->addWidget(back); g->addLayout(backRow);
    m_banner = new QLabel; m_banner->setFixedSize(230, 107);
    m_name = textLabel({}, "title", true); m_name->setObjectName("optiName");
    m_state = textLabel({}, "lead", true); m_state->setObjectName("optiState");
    auto *title = new QHBoxLayout; title->setSpacing(22);
    auto *names = new QVBoxLayout; names->setSpacing(6); names->addStretch(1); names->addWidget(m_name); names->addWidget(m_state); names->addStretch(1);
    title->addWidget(m_banner); title->addLayout(names, 1);
    g->addLayout(title);

    m_exeDir = new Combo; m_exeDir->setObjectName("optiExeDir"); m_exeDir->setToolTip(tr("The folder of the game's own .exe, where OptiScaler goes."));
    auto *other = pushButton(tr("Other folder"), "", "optiOther");
    auto *program = new QVBoxLayout; program->setSpacing(10); program->addWidget(line(tr("Game's program"), m_exeDir));
    auto *otherRow = new QHBoxLayout; otherRow->setContentsMargins(176, 0, 0, 0); otherRow->addWidget(other); otherRow->addStretch(1); program->addLayout(otherRow); // under the list: beside it, the narrowest window has no room
    g->addLayout(program);
    m_folderNote = textLabel({}, "error", true); m_folderNote->setObjectName("optiFolderNote"); m_folderNote->hide(); g->addWidget(m_folderNote);

    g->addWidget(rule());
    m_sourceF5 = new Option("OptiScaler F5", tr("Kernels and DLSS 5 DLL of your choice")); m_sourceF5->setObjectName("optiF5"); m_sourceF5->setToolTip("github.com/janblade/OptiScaler-F5-DLSSNR-Multipass");
    m_sourceUnlocked = new Option("DLSS Unlocked", tr("Comes with the DLSS 5 DLL")); m_sourceUnlocked->setObjectName("optiUnlocked"); m_sourceUnlocked->setToolTip("github.com/ShyVortex/dlss-unlocked");
    m_sources = new QHBoxLayout; m_sources->setSpacing(18); m_sources->addWidget(m_sourceF5); m_sources->addWidget(m_sourceUnlocked); g->addLayout(m_sources);
    auto *group = new QButtonGroup(this);
    for (Option *o : {m_sourceF5, m_sourceUnlocked}) { o->setCheckable(true); group->addButton(o); connect(o, &QAbstractButton::clicked, this, [this] { fetchRelease(); }); }
    m_sourceF5->setChecked(true);

    m_f5 = new QWidget; auto *f5 = column(m_f5, 14);
    m_channel = new Choices; m_channel->setObjectName("optiChannel");
    m_channel->addItem("Stable (Latest)", "stable"); m_channel->addItem("Nightly (Pre-release)", "nightly"); m_channel->setCurrentIndex(0);
    f5->addWidget(line(tr("Version"), m_channel));
    m_runtime = new Combo; m_runtime->setObjectName("optiRuntime"); m_runtime->setToolTip(tr("nvngx_dlssnr.dll, which OptiScaler F5 does not bring. It is downloaded and checked."));
    f5->addWidget(line(tr("DLSS 5 DLL"), m_runtime));
    m_runtimeNote = textLabel({}, "note", true); m_runtimeNote->setObjectName("optiRuntimeNote"); f5->addWidget(m_runtimeNote);
    g->addWidget(m_f5);
    m_proxy = new Combo; m_proxy->setObjectName("optiProxy"); m_proxy->setToolTip(tr("The name the game loads OptiScaler by. Try another one when OptiScaler does not open, or when a mod already uses this one."));
    for (const char *p : kOptiProxies) m_proxy->addItem(p, QString(p));
    g->addWidget(line(tr("Load as"), m_proxy));
    m_release = textLabel({}, "note", true); m_release->setObjectName("optiRelease");
    m_retry = pushButton(tr("Try again"), "", "optiRetry");
    g->addWidget(m_release);
    auto *retry = new Flow(12); retry->addWidget(m_retry); g->addLayout(retry);

    auto *packs = new QWidget; m_packs = column(packs, 4);
    m_packsTitle = textLabel({}, "strong"); g->addWidget(m_packsTitle);
    m_packsNote = textLabel({}, "note", true); m_packsNote->setObjectName("optiPacksNote"); g->addWidget(m_packsNote);
    g->addWidget(packs);

    g->addWidget(rule());
    m_error = textLabel({}, "error", true); m_error->setObjectName("optiError"); g->addWidget(m_error);
    m_job = new QWidget; auto *j = column(m_job, 12);
    m_stage = textLabel({}, "lead"); m_stage->setObjectName("optiStage"); m_percent = textLabel({}, "lead"); m_bar = new Progress;
    auto *jl = new QHBoxLayout; jl->addWidget(m_stage); jl->addStretch(1); jl->addWidget(m_percent); j->addLayout(jl); j->addWidget(m_bar);
    g->addWidget(m_job);
    m_install = pushButton({}, "primary", "optiInstall"); m_cancel = pushButton(tr("Cancel"), "", "optiCancel"); m_remove = pushButton(tr("Remove"), "", "optiRemove");
    m_remove->setToolTip(tr("Takes OptiScaler out and puts the game's own files back."));
    m_size = textLabel({}, "muted"); m_size->setObjectName("optiSize");
    auto *buttons = new Flow(12);
    for (QWidget *w : {static_cast<QWidget *>(m_install), static_cast<QWidget *>(m_cancel), static_cast<QWidget *>(m_remove), static_cast<QWidget *>(m_size)}) buttons->addWidget(w);
    g->addLayout(buttons);

    m_done = new QWidget; auto *d = column(m_done, 12);
    d->addWidget(textLabel(tr("To finish"), "strong"));
    d->addWidget(textLabel(tr("1. Put this in the game's launch options in Steam. What is already there goes before %command%, which appears only once."), "", true));
    m_options = textLabel({}, "", true); m_options->setObjectName("optiOptions"); m_options->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    d->addWidget(m_options);
    auto *copy = pushButton(tr("Copy"), "", "optiCopy"); m_steam = pushButton(tr("Open the game's properties in Steam"), "", "optiSteam");
    auto *copyRow = new Flow(12); copyRow->addWidget(copy); copyRow->addWidget(m_steam); d->addLayout(copyRow);
    d->addWidget(textLabel(tr("2. In the game, turn DLSS on, press Insert and turn on Neural Rendering. Kernels are picked on its Kernels page."), "", true));
    d->addWidget(textLabel(tr("3. Keep Live Flow's own effect off in this game, or the image goes through the network twice."), "", true));
    g->addWidget(m_done);

    connect(m_search, &QLineEdit::textChanged, this, &OptiPanel::fillCards);
    connect(again, &QPushButton::clicked, this, &OptiPanel::scan);
    connect(folder, &QPushButton::clicked, this, [this] {
        const QString dir = QFileDialog::getExistingDirectory(this, tr("Choose a game folder"), QDir::homePath());
        if (!dir.isEmpty()) openGame({{}, QFileInfo(dir).fileName(), dir, {}});
    });
    connect(other, &QPushButton::clicked, this, [this] {
        const QString dir = QFileDialog::getExistingDirectory(this, tr("The folder of the game's .exe"), exeDir().isEmpty() ? m_current.dir : exeDir());
        if (dir.isEmpty()) return;
        addExeDir(dir, {}); m_exeDir->setCurrentIndex(m_exeDir->findData(dir));
        m_folderNote->hide();
        exeDirChanged();
    });
    connect(back, &QPushButton::clicked, this, [this] { m_ask++; m_looking = false; m_game->hide(); m_library->show(); fillCards(); });
    connect(m_clear, &QPushButton::clicked, OptiScaler::instance(), &OptiScaler::clearDownloads);
    connect(m_exeDir, &QComboBox::currentIndexChanged, this, &OptiPanel::exeDirChanged);
    connect(m_channel, &Choices::picked, this, [this] { fetchRelease(); });
    connect(m_retry, &QPushButton::clicked, this, [this] { fetchRelease(true); });
    for (QComboBox *c : {m_runtime, m_proxy}) connect(c, &QComboBox::currentIndexChanged, this, &OptiPanel::refresh);
    connect(m_install, &QPushButton::clicked, this, [this] { OptiScaler::instance()->install(request()); });
    connect(m_cancel, &QPushButton::clicked, OptiScaler::instance(), &OptiScaler::cancel);
    connect(m_remove, &QPushButton::clicked, this, [this] { OptiScaler::instance()->remove(m_current.dir, exeDir()); m_installed = optiInstalled(exeDir()); m_foreign = foreignOptiScaler(exeDir()); refresh(); });
    connect(copy, &QPushButton::clicked, this, [this] { QGuiApplication::clipboard()->setText(m_options->text()); });
    connect(m_steam, &QPushButton::clicked, this, [this] { QDesktopServices::openUrl(QUrl("steam://gameproperties/" + m_current.appId)); });
    connect(OptiScaler::instance(), &OptiScaler::changed, this, [this] {
        const bool busy = OptiScaler::instance()->busy();
        if (m_wasBusy && !busy) m_installed = optiInstalled(exeDir());
        m_wasBusy = busy;
        refresh();
    });
    refresh();
}

void OptiPanel::setCard(int rtx) {
    m_rtx = rtx;
    if (m_game->isVisible()) showRelease();
}

void OptiPanel::showEvent(QShowEvent *e) {
    QWidget::showEvent(e);
    if (m_scanned) return;
    scan();
    QPointer<OptiPanel> guard(this);
    detectGpuArchOnce([this, guard](unsigned arch) {
        if (!guard) return;
        setCard(arch == 0x160 ? 20 : arch == 0x170 ? 30 : arch == 0x190 ? 40 : arch == 0x1B0 ? 50 : 0);
    });
    lookAtAppDll([this, guard] { if (guard && m_game->isVisible()) showRelease(); });
}

void OptiPanel::scan() {
    m_scanned = true;
    m_found->setText(tr("Looking for your Steam games…")); m_found->show();
    auto *w = new QFutureWatcher<QList<SteamGame>>(this);
    connect(w, &QFutureWatcherBase::finished, this, [this, w] { setGames(w->result()); w->deleteLater(); });
    w->setFuture(QtConcurrent::run([] { return findSteamGames(); }));
}

void OptiPanel::setGames(const QList<SteamGame> &games) { m_scanned = true; m_games = games; fillCards(); }

void OptiPanel::fillCards() {
    while (QLayoutItem *i = m_flow->takeAt(0)) { i->widget()->hide(); i->widget()->deleteLater(); delete i; }
    const QHash<QString, QString> installs = OptiScaler::installs();
    QList<SteamGame> all;
    for (auto it = installs.begin(); it != installs.end(); ++it) // the folders the user chose
        if (std::none_of(m_games.begin(), m_games.end(), [&](const SteamGame &g) { return g.dir == it.key(); })) all << SteamGame{{}, QFileInfo(it.key()).fileName(), it.key(), {}};
    all << m_games;
    int shown = 0;
    for (const SteamGame &g : all) {
        if (!g.name.contains(m_search->text().trimmed(), Qt::CaseInsensitive)) continue;
        auto *c = new GameCard(g, installs.contains(g.dir));
        connect(c, &QAbstractButton::clicked, this, [this, g] { openGame(g); });
        m_flow->addWidget(c); c->show(); shown++;
    }
    m_found->setText(all.isEmpty() ? tr("No Steam game found on this computer. Choose the game's folder.") : tr("No game with this name."));
    m_found->setVisible(!shown);
    refresh();
}

void OptiPanel::openGame(const SteamGame &game) {
    m_current = game;
    m_library->hide(); m_game->show();
    m_banner->setPixmap(rounded(game.banner, {230, 107}, devicePixelRatioF())); m_banner->setVisible(!game.banner.isNull());
    m_name->setText(game.name);
    { const QSignalBlocker b(m_exeDir); m_exeDir->clear(); }
    m_folderNote->hide();
    m_looking = true; m_installed = {}; m_foreign.clear();
    const int ask = ++m_ask;
    auto *w = new QFutureWatcher<GameFolder>(this);
    connect(w, &QFutureWatcherBase::finished, this, [this, w, ask, dir = game.dir] { if (ask == m_ask) showGameFolder(dir, w->result()); w->deleteLater(); });
    w->setFuture(QtConcurrent::run([dir = game.dir] { return inspectGame(dir); }));
    refresh();
}

void OptiPanel::addExeDir(const QString &dir, const QString &exe) {
    const QSignalBlocker b(m_exeDir);
    if (m_exeDir->findData(dir) >= 0) return;
    const QString rel = QDir(m_current.dir).relativeFilePath(dir);
    m_exeDir->addItem((rel == "." ? QFileInfo(dir).fileName() : rel.startsWith("..") ? dir : rel) + (exe.isEmpty() ? QString() : " (" + exe + ')'), dir);
}

void OptiPanel::showGameFolder(const QString &gameDir, const GameFolder &found) {
    m_looking = false;
    for (const GameExe &e : found.exes) addExeDir(e.dir, e.exe);
    if (const QString at = OptiScaler::installs().value(gameDir); !at.isEmpty()) {
        addExeDir(at, {});
        const QSignalBlocker b(m_exeDir); m_exeDir->setCurrentIndex(m_exeDir->findData(at));
    }
    m_folderNote->setText(found.antiCheat ? tr("This game has an anti-cheat. OptiScaler can stop it from opening or get your account banned: do not use it online.")
                                          : tr("No 64-bit Windows program found here. OptiScaler does not work in native Linux games. If this is a Windows game, choose the folder of its .exe."));
    m_folderNote->setVisible(found.antiCheat || m_exeDir->count() == 0);
    exeDirChanged();
}

void OptiPanel::exeDirChanged() {
    m_installed = exeDir().isEmpty() ? QJsonObject() : optiInstalled(exeDir());
    QString proxy = m_installed.value("proxy").toString();
    if (!m_installed.isEmpty()) {
        (m_installed.value("source") == "unlocked" ? m_sourceUnlocked : m_sourceF5)->setChecked(true);
        if (const int c = m_channel->findData(m_installed.value("channel").toString()); c >= 0) m_channel->setCurrentIndex(c);
    }
    m_foreign = m_installed.isEmpty() && !exeDir().isEmpty() ? foreignOptiScaler(exeDir()) : QString();
    if (!m_foreign.isEmpty()) proxy = m_foreign;
    { const QSignalBlocker b(m_proxy); m_proxy->setCurrentIndex(qMax(0, m_proxy->findData(proxy))); }
    fetchRelease();
}

QString OptiPanel::source() const { return m_sourceUnlocked->isChecked() ? "unlocked" : "f5"; }
QString OptiPanel::channel() const { return source() == "unlocked" ? "stable" : m_channel->itemData(m_channel->currentIndex()).toString(); }
QString OptiPanel::exeDir() const { return m_exeDir->currentData().toString(); }

void OptiPanel::fetchRelease(bool again) {
    m_rel = {};
    showRelease();
    QPointer<OptiPanel> guard(this);
    OptiScaler::instance()->fetch(source(), channel(), again, [this, guard](const OptiRelease &r) {
        if (!guard || r.source != source() || r.channel != channel()) return; // another one was picked meanwhile
        m_rel = r;
        showRelease();
    });
}

// The release's packs and, for F5, the DLLs that run on this card. What the game has now comes checked.
void OptiPanel::showRelease() {
    const bool f5 = source() == "f5", same = m_installed.value("source") == source();
    m_f5->setVisible(f5);
    const bool known = m_rel.ok;
    m_retry->setVisible(!known && !m_rel.error.isEmpty());
    m_release->setText(known ? tr("%1, published on %2").arg(m_rel.main.name, QLocale().toString(QDateTime::fromString(m_rel.date, Qt::ISODate).toLocalTime().date(), QLocale::ShortFormat))
                       : m_rel.error.isEmpty() ? tr("Asking GitHub for the release…") : tr("Could not get the release: %1").arg(m_rel.error));
    {
        const QSignalBlocker b(m_runtime);
        m_runtime->clear();
        for (const OptiRuntime &r : optiRuntimes()) if (!m_rtx || r.series.contains(m_rtx)) {
            QStringList cards; for (int s : r.series) cards << QString::number(s);
            m_runtime->addItem(QString("%1 (RTX %2%3)").arg(r.name, cards.join(", "), r.untested ? ", " + tr("untested") : QString()), QString(r.id));
        }
        m_runtime->addItem(tr("None, I will copy it myself"), QString());
        if (!m_rtx) m_runtime->setCurrentIndex(m_runtime->findData("310.9.16-shortfuse")); // runs on the most cards
        for (const OptiRuntime &r : optiRuntimes()) if (m_rtx && appDllSha256() == r.dllSha256 && r.series.contains(m_rtx)) m_runtime->setCurrentIndex(m_runtime->findData(QString(r.id))); // here already, and known to run
        if (same && f5) m_runtime->setCurrentIndex(qMax(0, m_runtime->findData(m_installed.value("runtime").toString())));
    }
    while (QLayoutItem *i = m_packs->takeAt(0)) { i->widget()->hide(); i->widget()->deleteLater(); delete i; }
    m_packChecks.clear();
    const QJsonArray had = same ? m_installed.value("packs").toArray() : QJsonArray();
    bool base = false;
    for (const OptiPack &p : m_rel.packs) {
        const bool fits = p.fits(m_rtx); // another card's is shown all the same: the release has it, and its absence reads as a fault
        auto *t = new Toggle; t->setObjectName("optiPack_" + p.id); t->setAccessibleName(p.name);
        t->setChecked(fits && had.contains(p.id)); t->setEnabled(fits);
        connect(t, &QCheckBox::toggled, this, &OptiPanel::refresh);
        auto *row = new QWidget; auto *h = new QHBoxLayout(row); h->setContentsMargins(0, 4, 0, 4); h->setSpacing(16);
        auto *name = new QLabel(p.name); name->setBuddy(t); name->setEnabled(fits);
        h->addWidget(t); h->addWidget(name);
        const QString about = !fits ? tr("Does not run on RTX %1").arg(m_rtx) : p.file.ok() ? bytes(p.file.size) : source() == "f5" ? tr("Comes with OptiScaler") : QString();
        if (!about.isEmpty()) h->addWidget(textLabel(about, "note"));
        h->addStretch(1);
        m_packs->addWidget(row); row->show();
        m_packChecks << std::pair{p, t};
        base |= fits && p.base;
    }
    m_packsTitle->setText(f5 ? tr("Optional kernels and weights") : tr("Optional parts"));
    m_packsTitle->setVisible(!m_packChecks.isEmpty());
    m_packsNote->setText(tr("Sets marked RTX 30+ also need wilsjo2's kernels (%1), downloaded once. Their authors tested them only on RTX 50.").arg(bytes(optiKernelBase().size)));
    m_packsNote->setVisible(f5 && base);
    refresh();
}

OptiRequest OptiPanel::request() const {
    OptiRequest r{m_current.dir, exeDir(), m_proxy->currentData().toString(), m_rel, {}, source() == "f5" ? m_runtime->currentData().toString() : QString()};
    for (const auto &[pack, toggle] : m_packChecks) if (toggle->isChecked()) r.packs << pack;
    return r;
}

void OptiPanel::refresh() {
    using S = OptiScaler::Stage;
    auto *o = OptiScaler::instance();
    const bool busy = o->busy(), mine = o->gameDir() == m_current.dir, here = !exeDir().isEmpty(), have = !m_installed.isEmpty();
    const qint64 kept = OptiScaler::downloadedBytes();
    m_clear->setText(tr("Delete the downloads (%1)").arg(bytes(kept))); m_clear->setVisible(kept > 0); m_clear->setEnabled(!busy);

    const QString name = m_installed.value("source") == "unlocked" ? "DLSS Unlocked" : "OptiScaler F5", tag = m_installed.value("tag").toString();
    const bool current = have && m_rel.ok && m_installed.value("sha256") == m_rel.main.sha256;
    const bool newer = have && m_rel.ok && !current && m_installed.value("source") == m_rel.source && m_installed.value("channel") == m_rel.channel;
    m_state->setText(m_looking ? tr("Looking for the game's program…")
                     : have ? (newer ? tr("%1 %2 installed. There is a newer one.") : tr("%1 %2 installed")).arg(name, tag)
                     : !have && !m_foreign.isEmpty() ? tr("Has an OptiScaler installed by hand as %1. Installing here puts it aside.").arg(m_foreign) : tr("Without OptiScaler"));
    m_runtimeNote->setText(m_runtime->currentData().toString().isEmpty() ? tr("Without nvngx_dlssnr.dll in the game's folder, DLSS 5 does not turn on.")
                                                                         : tr("Only NVIDIA's own file is signed. The others were changed by the community to run on older cards."));
    m_job->setVisible(busy);
    m_stage->setText((mine ? QString() : QFileInfo(o->gameDir()).fileName() + ": ") + (o->stage() == S::Download ? tr("Downloading") : o->stage() == S::Unpack ? tr("Checking and unpacking") : tr("Copying to the game")));
    m_percent->setText(o->percent() < 0 ? QString() : QString("%1%").arg(o->percent())); m_bar->setValue(o->percent());
    m_error->setText(o->error()); m_error->setVisible(o->stage() == S::Failed && mine);
    m_install->setText(!have ? tr("Install") : newer ? tr("Update") : tr("Apply")); m_install->setVisible(!busy); m_install->setEnabled(here && m_rel.ok);
    m_cancel->setVisible(o->stage() == S::Download); m_remove->setVisible(have && !busy);
    qint64 size = 0;
    if (m_rel.ok) for (const OptiFile &f : request().downloads()) if (!OptiScaler::downloaded(f)) size += f.size;
    m_size->setText(size ? tr("Downloads %1. Close the game first.").arg(bytes(size)) : tr("Already downloaded. Close the game first."));
    m_size->setVisible(!busy && m_rel.ok);
    for (QWidget *w : {static_cast<QWidget *>(m_exeDir), static_cast<QWidget *>(m_f5), static_cast<QWidget *>(m_proxy), static_cast<QWidget *>(m_sourceF5), static_cast<QWidget *>(m_sourceUnlocked)}) w->setEnabled(!busy);
    for (const auto &[pack, toggle] : m_packChecks) toggle->setEnabled(!busy && pack.fits(m_rtx));
    m_done->setVisible(have && !busy);
    m_options->setText(optiLaunchOptions(m_installed.value("proxy").toString(), m_installed.value("packs").toArray().contains("repatch")));
    m_steam->setVisible(!m_current.appId.isEmpty());
}

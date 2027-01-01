#include "Style.h"
#include <QButtonGroup>
#include <QFontDatabase>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStyle>
#include <QSvgRenderer>
#include <cmath>

namespace {
const QColor kText("#eef2f4"), kInk("#14191d"), kGreen("#76b900"), kOnGreen("#10150a"), kBar("#36424b"), kBarHover("#414e58"),
    kTrack("#46525b"), kBorder("#56616b"), kMuted("#c3ccd2"), kDim("#b3bec6"), kLineOff("#59656f");
const qreal kKnob = 20; // slider handle
const qreal kSlant = std::tan(qDegreesToRadians(14.0));

// Focus is shown only when it came from the keyboard, as the desktop styles do.
bool focusRing(const QWidget *w) { return w->hasFocus() && w->window()->testAttribute(Qt::WA_KeyboardFocusChange); }

// A rounded rectangle leaning right by 14 degrees around its middle.
QPainterPath slanted(const QRectF &r, qreal radius) {
    QPainterPath p; p.addRoundedRect(r, radius, radius);
    return QTransform(1, 0, -kSlant, 1, kSlant * r.center().y(), 0).map(p);
}

QFont sized(QFont f, int px, bool semibold = false) {
    f.setPixelSize(px); f.setWeight(semibold ? QFont::DemiBold : QFont::Normal);
    return f;
}
}

StageBar::StageBar(const QString &name, bool plain, QWidget *parent) : QAbstractButton(parent), m_plain(plain) {
    setText(name); setAccessibleName(name);
    setCheckable(true); setAutoExclusive(true);
    setCursor(Qt::PointingHandCursor); setAttribute(Qt::WA_Hover);
    setSizePolicy(QSizePolicy::Expanding, plain ? QSizePolicy::Fixed : QSizePolicy::Preferred);
    setMaximumHeight(sizeHint().height());
}

QSize StageBar::sizeHint() const { return {320, m_plain ? 60 : 84}; }
QSize StageBar::minimumSizeHint() const { return {240, m_plain ? 60 : 62}; } // a short window: thinner bars

void StageBar::setValue(const QString &value) {
    if (value == m_value) return;
    m_value = value; setAccessibleDescription(value); update();
}

void StageBar::setActive(bool active) { if (active != m_active) { m_active = active; update(); } }

void StageBar::paintEvent(QPaintEvent *) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    const qreal h = height() - (m_plain ? 0 : 8); // 8: the gap to the next bar
    const QRectF bar(-30, 0, width() + (isChecked() ? 20 : 2), h);
    const QPainterPath shape = slanted(bar, 8);
    const bool hover = underMouse() && isEnabled();
    if (isChecked()) p.fillPath(shape, kText);
    else if (!m_plain || hover) p.fillPath(shape, hover ? kBarHover : kBar);
    if (focusRing(this)) { p.setPen(QPen(isChecked() ? kGreen : kText, 3)); p.drawPath(slanted(bar.adjusted(2, 2, -2, -2), 6)); }
    const QRectF text(28, 0, bar.right() - 28 - 26, h);
    p.setPen(isChecked() ? kInk : isEnabled() ? kText : kDim);
    const QFont big = sized(font(), 18, true), small = sized(font(), 15);
    if (m_value.isEmpty()) {
        p.setFont(big); p.drawText(text, Qt::AlignVCenter | Qt::AlignLeft, text.width() > 0 ? QFontMetrics(big).elidedText(QAbstractButton::text(), Qt::ElideRight, int(text.width())) : QString());
    } else {
        const int a = QFontMetrics(big).height(), b = QFontMetrics(small).height();
        const qreal top = (h - a - b) / 2;
        p.setFont(big); p.drawText(QRectF(text.left(), top, text.width(), a), Qt::AlignVCenter | Qt::AlignLeft, QFontMetrics(big).elidedText(QAbstractButton::text(), Qt::ElideRight, int(text.width())));
        p.setFont(small); p.drawText(QRectF(text.left(), top + a, text.width(), b), Qt::AlignVCenter | Qt::AlignLeft, QFontMetrics(small).elidedText(m_value, Qt::ElideRight, int(text.width())));
    }
    if (!m_plain) p.fillRect(QRectF(0, 0, 6, m_last ? h : height()), m_active ? kGreen : kLineOff);
}

Toggle::Toggle(QWidget *parent) : QCheckBox(parent) {
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void Toggle::paintEvent(QPaintEvent *) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled()) p.setOpacity(0.45);
    const QRectF r((width() - 46) / 2.0, (height() - 26) / 2.0, 46, 26);
    p.setPen(Qt::NoPen); p.setBrush(isChecked() ? kGreen : kTrack); p.drawRoundedRect(r, 13, 13);
    p.setBrush(isChecked() ? kOnGreen : kText);
    p.drawEllipse(QRectF(r.left() + (isChecked() ? 24 : 4), r.top() + 4, 18, 18));
    if (focusRing(this)) { p.setBrush(Qt::NoBrush); p.setPen(QPen(kText, 2)); p.drawRoundedRect(r.adjusted(-1, -1, 1, 1), 14, 14); }
}

Slider::Slider(QWidget *parent) : QSlider(Qt::Horizontal, parent) { setCursor(Qt::PointingHandCursor); }

void Slider::paintEvent(QPaintEvent *) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled()) p.setOpacity(0.45);
    const qreal y = height() / 2.0;
    const int x = QStyle::sliderPositionFromValue(minimum(), maximum(), sliderPosition(), qMax(0, width() - int(kKnob)));
    p.setPen(Qt::NoPen);
    p.setBrush(kTrack); p.drawRoundedRect(QRectF(0, y - 3, width(), 6), 3, 3);
    p.setBrush(kGreen); p.drawRoundedRect(QRectF(0, y - 3, x + kKnob / 2, 6), 3, 3);
    if (focusRing(this)) p.setPen(QPen(kText, 2));
    p.drawEllipse(QRectF(x, y - kKnob / 2, kKnob, kKnob).adjusted(1, 1, -1, -1));
}

void Slider::moveTo(qreal x) {
    setSliderPosition(QStyle::sliderValueFromPosition(minimum(), maximum(), qRound(x - kKnob / 2), qMax(1, width() - int(kKnob))));
}

void Slider::mousePressEvent(QMouseEvent *e) {
    if (e->button() != Qt::LeftButton) return;
    setSliderDown(true); moveTo(e->position().x());
}

void Slider::mouseMoveEvent(QMouseEvent *e) { if (isSliderDown()) moveTo(e->position().x()); }

void Slider::mouseReleaseEvent(QMouseEvent *) { setSliderDown(false); }

Combo::Combo(QWidget *parent) : QComboBox(parent) {
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon); // a long name (a Proton's) elides, not widens
    setMinimumContentsLength(8);
}

void Combo::paintEvent(QPaintEvent *e) {
    QComboBox::paintEvent(e);
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled()) p.setOpacity(0.45);
    const QPointF c(width() - 18, height() / 2.0 + 0.5);
    p.setPen(QPen(kText, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolyline(QPolygonF{{c.x() - 4.5, c.y() - 2.25}, {c.x(), c.y() + 2.25}, {c.x() + 4.5, c.y() - 2.25}});
}

void Combo::wheelEvent(QWheelEvent *e) { e->ignore(); }

QSize Flow::sizeHint() const {
    QSize s(0, 0);
    for (QLayoutItem *i : m_items) if (!i->isEmpty()) s = {s.width() + (s.width() ? m_h : 0) + i->sizeHint().width(), qMax(s.height(), i->sizeHint().height())};
    return s;
}

QSize Flow::minimumSize() const {
    QSize s(0, 0);
    for (QLayoutItem *i : m_items) if (!i->isEmpty()) s = s.expandedTo(i->minimumSize());
    return s;
}

int Flow::place(const QRect &r, bool move) const {
    int y = r.y();
    for (qsizetype a = 0; a < m_items.size();) { // a line: what fits, each item centred on its height
        QList<QLayoutItem *> line; int w = 0, h = 0;
        for (; a < m_items.size(); a++) {
            QLayoutItem *i = m_items[a];
            if (i->isEmpty()) continue;
            const QSize s = i->sizeHint();
            if (!line.isEmpty() && w + m_h + s.width() > r.width()) break;
            w += (line.isEmpty() ? 0 : m_h) + s.width(); h = qMax(h, s.height()); line << i;
        }
        if (line.isEmpty()) break;
        if (move) for (int x = r.x(); QLayoutItem *i : line) {
            const QSize s = i->sizeHint();
            i->setGeometry({x, y + (h - s.height()) / 2, qMin(s.width(), r.width()), s.height()}); x += s.width() + m_h;
        }
        y += h + m_v;
    }
    return qMax(0, y - r.y() - m_v);
}

Choices::Choices(QWidget *parent) : QWidget(parent), m_group(new QButtonGroup(this)) {
    new Flow(8, 8, this);
    connect(m_group, &QButtonGroup::idClicked, this, &Choices::picked);
}

void Choices::addItem(const QString &text, const QVariant &data) {
    auto *b = pushButton(text, "choice"); b->setCheckable(true);
    b->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    layout()->addWidget(b);
    m_group->addButton(b, int(m_data.size()));
    m_data << data;
}

int Choices::count() const { return int(m_data.size()); }
int Choices::currentIndex() const { return m_group->checkedId(); }
QPushButton *Choices::button(int i) const { return static_cast<QPushButton *>(m_group->button(i)); }

void Choices::setCurrentIndex(int i) {
    m_group->setExclusive(false); // an exclusive group cannot go back to none
    for (int k = 0; k < count(); k++) button(k)->setChecked(k == i);
    m_group->setExclusive(true);
}

Option::Option(const QString &name, const QString &note, QWidget *parent) : QAbstractButton(parent), m_note(note) {
    setText(name); setAccessibleName(name); setAccessibleDescription(note);
    setCheckable(true); setAutoExclusive(true); setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void Option::paintEvent(QPaintEvent *) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled()) p.setOpacity(0.6);
    p.setPen(QPen(isChecked() || focusRing(this) ? kText : kBorder, 2)); p.setBrush(isChecked() ? QBrush(kBar) : QBrush(Qt::NoBrush));
    p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 8, 8);
    const QPointF c(33, height() / 2.0);
    p.setBrush(Qt::NoBrush);
    if (isChecked()) { p.setPen(QPen(kGreen, 7)); p.drawEllipse(c, 7.5, 7.5); } else { p.setPen(QPen(QColor("#8b97a0"), 2)); p.drawEllipse(c, 10, 10); }
    const QFont big = sized(font(), 18, true), small = sized(font(), 16);
    const int a = QFontMetrics(big).height(), b = QFontMetrics(small).height(), w = width() - 60 - 22;
    const qreal top = (height() - a - b) / 2.0;
    p.setPen(kText); p.setFont(big); p.drawText(QRectF(60, top, w, a), Qt::AlignVCenter, QFontMetrics(big).elidedText(text(), Qt::ElideMiddle, w));
    p.setPen(kMuted); p.setFont(small); p.drawText(QRectF(60, top + a, w, b), Qt::AlignVCenter, QFontMetrics(small).elidedText(m_note, Qt::ElideRight, w));
}

Progress::Progress(QWidget *parent) : QWidget(parent) { setFixedHeight(14); }

void Progress::setValue(int percent) { m_value = percent; run(); update(); }

void Progress::run() {
    const bool sweep = m_value < 0 && isVisible();
    if (sweep && !m_timer) m_timer = startTimer(20);
    if (!sweep && m_timer) { killTimer(m_timer); m_timer = 0; }
}

void Progress::paintEvent(QPaintEvent *) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    const QPainterPath track = slanted(QRectF(2, 0, width() - 4, height()), 3);
    p.fillPath(track, kTrack);
    p.setClipPath(track);
    const qreal w = width();
    if (m_value >= 0) p.fillPath(slanted(QRectF(-10, 0, 10 + w * qMin(100, m_value) / 100, height()), 0), kGreen);
    else p.fillPath(slanted(QRectF(-w * 0.3 + w * 1.3 * m_phase / 100, 0, w * 0.3, height()), 0), kGreen);
}

Compare::Compare(QWidget *parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setAccessibleName(tr("Compare before and after the network"));
    QSizePolicy sp(QSizePolicy::Expanding, QSizePolicy::Preferred); sp.setHeightForWidth(true); setSizePolicy(sp);
}

void Compare::setBefore(const QImage &img) { m_before = img; m_beforePm = {}; update(); }

void Compare::setAfter(const QImage &img) {
    m_after = img; m_afterPm = {};
    setCursor(hasAfter() ? Qt::SplitHCursor : Qt::ArrowCursor);
    update();
}

void Compare::setSplit(qreal s) { m_split = qBound(0.0, s, 1.0); update(); }

const QPixmap &Compare::scaled(const QImage &img, QPixmap &cache) {
    const QSize px = size() * devicePixelRatioF();
    if (cache.size() != px && !img.isNull()) {
        const QImage big = img.scaled(px, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        cache = QPixmap::fromImage(big.copy((big.width() - px.width()) / 2, (big.height() - px.height()) / 2, px.width(), px.height()));
        cache.setDevicePixelRatio(devicePixelRatioF());
    }
    return cache;
}

void Compare::paintEvent(QPaintEvent *) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    QPainterPath round; round.addRoundedRect(QRectF(rect()), 8, 8);
    p.setClipPath(round);
    p.drawPixmap(0, 0, scaled(m_before, m_beforePm));
    p.setFont(sized(font(), 15));
    auto tag = [&](const QString &t, bool right) {
        const int w = p.fontMetrics().horizontalAdvance(t) + 24, h = p.fontMetrics().height() + 8;
        const QRectF r(right ? width() - 12 - w : 12, height() - 12 - h, w, h);
        p.setPen(Qt::NoPen); p.setBrush(QColor(20, 25, 29, 209)); p.drawRoundedRect(r, 4, 4);
        p.setPen(kText); p.drawText(r, Qt::AlignCenter, t);
    };
    if (hasAfter()) {
        const qreal x = m_split * width();
        p.save(); p.setClipRect(QRectF(x, 0, width() - x, height()), Qt::IntersectClip);
        p.drawPixmap(0, 0, scaled(m_after, m_afterPm)); p.restore();
        p.fillRect(QRectF(x - 1.5, 0, 3, height()), kText);
        const QPointF c(qBound(20.0, x, width() - 20.0), height() / 2.0);
        p.setPen(Qt::NoPen); p.setBrush(kText); p.drawEllipse(c, 20, 20);
        p.setPen(QPen(kInk, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.setBrush(Qt::NoBrush);
        for (int s : {-1, 1}) p.drawPolyline(QPolygonF{{c.x() + s * 4, c.y() - 6}, {c.x() + s * 10, c.y()}, {c.x() + s * 4, c.y() + 6}});
        tag(tr("After"), true);
    }
    tag(tr("Before"), false);
    if (focusRing(this)) { p.setPen(QPen(kGreen, 6)); p.setBrush(Qt::NoBrush); p.drawPath(round); }
}

void Compare::mousePressEvent(QMouseEvent *e) { if (hasAfter() && e->button() == Qt::LeftButton) setSplit(e->position().x() / width()); }
void Compare::mouseMoveEvent(QMouseEvent *e) { if (hasAfter() && e->buttons() & Qt::LeftButton) setSplit(e->position().x() / width()); }

void Compare::keyPressEvent(QKeyEvent *e) {
    if (hasAfter() && (e->key() == Qt::Key_Left || e->key() == Qt::Key_Right)) setSplit(m_split + (e->key() == Qt::Key_Left ? -0.05 : 0.05));
    else QWidget::keyPressEvent(e);
}

QLabel *textLabel(const QString &text, const char *role, bool wrap) {
    auto *l = new QLabel(text); l->setProperty("role", role); l->setWordWrap(wrap);
    if (wrap) l->setMinimumWidth(1); // the layout decides the width, not the longest line
    return l;
}

QPushButton *pushButton(const QString &text, const char *kind, const char *name) {
    auto *b = new QPushButton(text); b->setProperty("kind", kind); b->setObjectName(name);
    b->setCursor(Qt::PointingHandCursor); b->setFocusPolicy(Qt::TabFocus); b->setAutoDefault(false);
    return b;
}

QFrame *rule() { auto *f = new QFrame; f->setProperty("role", "rule"); return f; }

QHBoxLayout *upTo(QWidget *w, int width) {
    auto *h = new QHBoxLayout; h->setContentsMargins(0, 0, 0, 0); h->setSpacing(0);
    w->setMaximumWidth(width);
    h->addWidget(w, 1000); h->addStretch(1);
    return h;
}

QWidget *appHeader(qreal dpr) {
    const int size = 34;
    QPixmap pm(QSize(size, size) * dpr); pm.setDevicePixelRatio(dpr); pm.fill(Qt::transparent);
    { QPainter p(&pm); QSvgRenderer(QString(":/icons/mark.svg")).render(&p, QRectF(0, 0, size, size)); }
    auto *w = new QWidget;
    auto *h = new QHBoxLayout(w); h->setContentsMargins(28, 26, 24, 20); h->setSpacing(12);
    auto *mark = new QLabel; mark->setPixmap(pm); mark->setFixedSize(size, size);
    auto *name = new QLabel("DLSS 5 Live Flow"); name->setObjectName("appName");
    h->addWidget(mark); h->addWidget(name, 1);
    return w;
}

QPixmap checkMark(qreal dpr) {
    QPixmap pm(QSize(30, 30) * dpr); pm.setDevicePixelRatio(dpr); pm.fill(Qt::transparent);
    QPainter p(&pm); p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen); p.setBrush(kGreen); p.drawEllipse(QRectF(0, 0, 30, 30));
    p.setPen(QPen(kOnGreen, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.setBrush(Qt::NoBrush);
    p.drawPolyline(QPolygonF{{8.5, 15.5}, {13, 20}, {21.5, 10.5}});
    return pm;
}

QString appStyleSheet() {
    static const bool fonts = [] { // Saira, bundled (assets/fonts); Chinese falls back to the system's font
        for (const char *f : {":/fonts/Saira-Regular.ttf", ":/fonts/Saira-SemiBold.ttf"}) QFontDatabase::addApplicationFont(f);
        return true;
    }();
    Q_UNUSED(fonts);
    return R"(
QWidget { color: #eef2f4; font-family: "Saira"; font-size: 16px; }
MainWindow, SetupWizard, AboutDialog { background: #20272d; }
QScrollArea, #page, #stages { background: transparent; border: none; }
#sidebar { background: #283138; }
#appName { font-size: 20px; font-weight: 600; }
QLabel[role="display"] { font-size: 48px; font-weight: 600; letter-spacing: -1px; }
QLabel#headline { font-size: 60px; font-weight: 600; letter-spacing: -1px; }
QLabel[role="title"] { font-size: 30px; font-weight: 600; }
QLabel[role="lead"] { color: #c3ccd2; font-size: 18px; }
QLabel[role="muted"] { color: #c3ccd2; }
QLabel[role="note"] { color: #b3bec6; font-size: 15px; }
QLabel[role="credit"] { color: #a9b4bc; font-size: 14px; }
QLabel[role="strong"] { font-size: 20px; font-weight: 600; }
QLabel[role="error"] { color: #ffb4a8; font-size: 18px; }
QLabel:disabled { color: #7d8993; }
QFrame[role="rule"] { background: #46525b; border: none; max-height: 1px; min-height: 1px; }
QPushButton { background: transparent; border: 1px solid #56616b; border-radius: 6px; padding: 0 18px; min-height: 38px; font-size: 15px; }
QPushButton:hover { background: #2f3a42; }
QPushButton:focus { border-color: #eef2f4; }
QPushButton:disabled { color: #7d8993; border-color: #46525b; }
QPushButton[kind="choice"] { min-height: 42px; font-size: 16px; }
QPushButton[kind="choice"]:checked { background: #eef2f4; border-color: #eef2f4; color: #14191d; }
QPushButton[kind="choice"]:checked:focus { border: 2px solid #76b900; padding: 0 17px; min-height: 40px; }
QPushButton[kind="big"], QPushButton[kind="primary"] { border: 2px solid transparent; min-height: 48px; padding: 0 28px; font-size: 17px; font-weight: 600; }
QPushButton[kind="big"] { background: #36424b; }
QPushButton[kind="big"]:hover { background: #414e58; }
QPushButton[kind="primary"] { background: #76b900; color: #10150a; }
QPushButton[kind="primary"]:hover { background: #84cc06; }
QPushButton[kind="big"]:focus, QPushButton[kind="primary"]:focus { border-color: #eef2f4; }
QPushButton[kind="big"]:disabled, QPushButton[kind="primary"]:disabled { background: #36424b; color: #a9b4bc; }
QPushButton[kind="quiet"] { border-color: transparent; padding: 0 8px; }
QPushButton[kind="quiet"]:focus { border-color: #eef2f4; }
QToolButton#appMenu { background: transparent; border: 1px solid transparent; border-radius: 6px; padding: 0 8px; min-height: 40px; }
QToolButton#appMenu:hover { background: #36424b; }
QToolButton#appMenu:focus { border-color: #eef2f4; }
QToolButton#appMenu::menu-indicator { image: none; width: 0; }
QLineEdit { background: #2a333a; border: 1px solid #56616b; border-radius: 6px; padding: 0 12px; min-height: 38px; font-size: 15px; }
QLineEdit:focus { border-color: #eef2f4; }
QComboBox { background: #2a333a; border: 1px solid #56616b; border-radius: 6px; padding: 0 34px 0 14px; min-height: 38px; font-size: 15px; }
QComboBox:hover { background: #2f3a42; }
QComboBox:focus { border-color: #eef2f4; }
QComboBox:disabled { color: #7d8993; border-color: #46525b; }
QComboBox::drop-down { border: none; width: 0; }
QComboBox QAbstractItemView { background: #2a333a; border: 1px solid #56616b; selection-background-color: #46525b; selection-color: #eef2f4; outline: none; padding: 4px; }
QComboBox QAbstractItemView::item { min-height: 34px; padding: 0 10px; }
QMenu { background: #2a333a; border: 1px solid #56616b; border-radius: 8px; padding: 6px; }
QMenu::item { padding: 8px 28px 8px 30px; border-radius: 6px; }
QMenu::item:selected { background: #46525b; }
QMenu::item:disabled { color: #7d8993; }
QMenu::indicator { width: 14px; height: 14px; left: 9px; }
QMenu::indicator:checked { image: url(:/icons/check.svg); }
QMenu::right-arrow { image: url(:/icons/chevron-right.svg); width: 10px; height: 10px; right: 10px; }
QMenu#appMenuPopup::item { padding-left: 16px; }
QMenu::separator { height: 1px; background: #46525b; margin: 4px 8px; }
QAbstractScrollArea::corner { background: #20272d; border: none; }
QScrollBar:vertical { background: #20272d; width: 10px; margin: 0; }
QScrollBar:horizontal { background: #20272d; height: 10px; margin: 0; }
QScrollBar::handle { background: #46525b; border-radius: 5px; min-height: 30px; min-width: 30px; }
QScrollBar::handle:hover { background: #59656f; }
QScrollBar::add-line, QScrollBar::sub-line, QScrollBar::add-page, QScrollBar::sub-page { background: none; border: none; width: 0; height: 0; }
QPlainTextEdit { background: #181d22; border: 1px solid #46525b; border-radius: 6px; padding: 8px; font-family: monospace; font-size: 13px; }
#nvkCommand, #optiOptions { background: #181d22; border-radius: 6px; padding: 12px; font-family: monospace; font-size: 14px; }
#nvkNotice, #notice { background: #3a3420; border-left: 4px solid #e0b43c; }
QToolTip { background: #2a333a; color: #eef2f4; border: 1px solid #56616b; padding: 6px; font-size: 14px; }
)";
}

QIcon appIconFallback() { return QIcon(":/icons/dlss5-liveflow.svg"); }
QIcon appIcon() { return QIcon::fromTheme("dlss5-liveflow", appIconFallback()); }

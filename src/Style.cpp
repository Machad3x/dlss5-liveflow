#include "Style.h"
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStyle>
#include <QStyleHints>
#include <QSvgRenderer>
#include <QToolButton>
#include <QVBoxLayout>

namespace {
const qreal kTrack = 20; // slider track height

// Focus is shown only when it came from the keyboard, as the desktop styles do.
bool focusRing(const QWidget *w) { return w->hasFocus() && w->window()->testAttribute(Qt::WA_KeyboardFocusChange); }

void chevron(QPainter &p, QPointF c, bool up, const QColor &color) {
    const qreal d = up ? -1.75 : 1.75;
    p.setPen(QPen(color, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.setBrush(Qt::NoBrush);
    p.drawPolyline(QPolygonF{{c.x() - 3.5, c.y() - d}, {c.x(), c.y() + d}, {c.x() + 3.5, c.y() - d}});
}

// The round fold button of a card; its arrowType says which way the chevron points.
class FoldButton : public QToolButton {
public:
    FoldButton() { setFixedSize(20, 20); setCursor(Qt::PointingHandCursor); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QColor(255, 255, 255, focusRing(this) ? 170 : 40)); p.setBrush(QColor(0, 0, 0, underMouse() ? 60 : 120));
        p.drawEllipse(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5));
        chevron(p, QRectF(rect()).center(), arrowType() == Qt::UpArrow, Qt::white);
    }
};
}

Card::Card(const QString &title, QWidget *parent) : QFrame(parent) {
    setObjectName("card");
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(16, 10, 16, 10); outer->setSpacing(0);
    auto *head = new QHBoxLayout;
    auto *label = new QLabel(title.toUpper());
    label->setObjectName("cardTitle"); label->setAlignment(Qt::AlignCenter);
    m_fold = new FoldButton; m_fold->setObjectName("cardFold"); m_fold->setArrowType(Qt::UpArrow);
    m_headLeft = new QHBoxLayout; m_headLeft->addStretch();
    m_headRight = new QHBoxLayout; m_headRight->setSpacing(12); m_headRight->addStretch(); m_headRight->addWidget(m_fold);
    head->addLayout(m_headLeft, 1); head->addWidget(label); head->addLayout(m_headRight, 1);
    outer->addLayout(head);
    m_body = new QWidget;
    m_bodyLayout = new QVBoxLayout(m_body);
    m_bodyLayout->setContentsMargins(0, 10, 0, 6); m_bodyLayout->setSpacing(12);
    outer->addWidget(m_body);
    connect(m_fold, &QToolButton::clicked, this, [this] { setCollapsed(!collapsed()); });
}

void Card::setHeadSwitch(const QString &name, QWidget *control) {
    auto *label = new QLabel(name); label->setBuddy(control);
    m_headLeft->insertWidget(0, label);
    m_headRight->insertWidget(1, control); // between the stretch and the fold button
}

void Card::setCollapsed(bool c) {
    m_body->setVisible(!c);
    m_fold->setArrowType(c ? Qt::DownArrow : Qt::UpArrow);
}

bool Card::collapsed() const { return m_body->isHidden(); }

Toggle::Toggle(QWidget *parent) : QCheckBox(parent) { setCursor(Qt::PointingHandCursor); }

void Toggle::paintEvent(QPaintEvent *) {
    QPainter p(this);
    if (!isEnabled()) p.setOpacity(0.4);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
    p.setPen(QColor(255, 255, 255, focusRing(this) ? 170 : 40)); p.setBrush(QColor(0, 0, 0, 130));
    p.drawRoundedRect(r, r.height() / 2, r.height() / 2);
    const QRectF off(r.left() + 3, r.top() + 3, r.width() / 2 - 3, r.height() - 6), on = off.translated(r.width() / 2 - 3, 0);
    p.setPen(Qt::NoPen); p.setBrush(QColor(255, 255, 255, 55));
    p.drawRoundedRect(isChecked() ? on : off, off.height() / 2, off.height() / 2);
    QFont f = font(); f.setPointSizeF(f.pointSizeF() * 0.9); p.setFont(f);
    p.setPen(isChecked() ? QColor(255, 255, 255, 120) : Qt::white); p.drawText(off, Qt::AlignCenter, tr("Off"));
    p.setPen(isChecked() ? Qt::white : QColor(255, 255, 255, 120)); p.drawText(on, Qt::AlignCenter, tr("On"));
}

Pill::Pill(const QString &text, QWidget *parent) : QRadioButton(text, parent) { setCursor(Qt::PointingHandCursor); }

QSize Pill::sizeHint() const { return {fontMetrics().horizontalAdvance(text()) + 32, 22}; }

void Pill::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    p.setPen(focusRing(this) ? QColor(255, 255, 255, 170) : QColor(Qt::transparent));
    p.setBrush(QColor(255, 255, 255, isChecked() ? 55 : 0));
    p.drawRoundedRect(r, r.height() / 2, r.height() / 2);
    p.setPen(isChecked() ? Qt::white : QColor(255, 255, 255, underMouse() ? 200 : 130));
    p.drawText(rect(), Qt::AlignCenter, text());
}

Slider::Slider(QWidget *parent) : QSlider(Qt::Horizontal, parent) { setCursor(Qt::PointingHandCursor); }

void Slider::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF track(0.5, (height() - kTrack) / 2, width() - 1, kTrack);
    p.setPen(QColor(255, 255, 255, focusRing(this) ? 170 : 26)); p.setBrush(QColor(0, 0, 0, 120));
    p.drawRoundedRect(track, kTrack / 2, kTrack / 2);
    // the fill ends in the round handle, so the minimum is a full circle
    const int x = QStyle::sliderPositionFromValue(minimum(), maximum(), sliderPosition(), qMax(0, width() - int(kTrack)));
    const QRectF fill(track.left(), track.top(), x + kTrack - 1, kTrack);
    p.setPen(Qt::NoPen); p.setBrush(QColor(236, 240, 244, isEnabled() ? 225 : 90));
    p.drawRoundedRect(fill, kTrack / 2, kTrack / 2);
    p.setBrush(QColor(20, 26, 32, 110)); // grip dots
    for (int i = -1; i <= 1; i++) p.drawEllipse(QPointF(fill.right() - kTrack / 2 + i * 4, fill.center().y()), 1, 1);
}

void Slider::moveTo(qreal x) {
    setSliderPosition(QStyle::sliderValueFromPosition(minimum(), maximum(), qRound(x - kTrack / 2), qMax(1, width() - int(kTrack))));
}

void Slider::mousePressEvent(QMouseEvent *e) {
    if (e->button() != Qt::LeftButton) return;
    setSliderDown(true); moveTo(e->position().x());
}

void Slider::mouseMoveEvent(QMouseEvent *e) { if (isSliderDown()) moveTo(e->position().x()); }

void Slider::mouseReleaseEvent(QMouseEvent *) { setSliderDown(false); }

void Combo::paintEvent(QPaintEvent *e) {
    QComboBox::paintEvent(e);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    chevron(p, QPointF(width() - 17, height() / 2.0), false, QColor(255, 255, 255, isEnabled() ? 190 : 60));
}

QPixmap renderBackground(bool dark, QSize size, qreal dpr) {
    QPixmap pm(size * dpr);
    pm.setDevicePixelRatio(dpr);
    QSvgRenderer svg(QString(dark ? ":/wallpaper/dark.svg" : ":/wallpaper/light.svg"));
    const QSizeF s = QSizeF(svg.defaultSize()).scaled(size, Qt::KeepAspectRatioByExpanding);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    svg.render(&p, QRectF(QPointF((size.width() - s.width()) / 2, (size.height() - s.height()) / 2), s));
    return pm;
}

bool systemIsDark() {
    const Qt::ColorScheme scheme = QGuiApplication::styleHints()->colorScheme();
    if (scheme == Qt::ColorScheme::Unknown) return QGuiApplication::palette().color(QPalette::Window).lightness() < 128;
    return scheme == Qt::ColorScheme::Dark;
}

QString appStyleSheet() {
    // every control is 28px tall, so rows line up; sliders, pills, toggles and fold buttons paint themselves
    return R"(
QWidget { color: #e8ecf0; font-size: 10pt; }
QScrollArea, #scrollBody { background: transparent; border: none; }
Card { background: rgba(26, 31, 38, 200); border: 1px solid rgba(255, 255, 255, 28); border-radius: 14px; }
#cardTitle { color: rgba(255, 255, 255, 150); font-size: 8pt; letter-spacing: 2px; }
#topBar { background: rgba(26, 31, 38, 215); border: 1px solid rgba(255, 255, 255, 28); border-radius: 20px; }
QToolButton#appMenu { background: rgba(26, 31, 38, 215); border: 1px solid rgba(255, 255, 255, 28); border-radius: 20px; }
QToolButton#appMenu:hover { background: rgba(48, 56, 66, 230); border-color: rgba(255, 255, 255, 60); }
QToolButton#appMenu::menu-indicator { image: none; width: 0; }
QMenu { background: rgba(26, 31, 38, 245); border: 1px solid rgba(255, 255, 255, 34); border-radius: 12px; padding: 6px; color: #e8ecf0; }
QMenu::item { padding: 8px 28px 8px 30px; border-radius: 8px; }
QMenu::item:selected { background: rgba(255, 255, 255, 30); }
QMenu::indicator { width: 14px; height: 14px; left: 9px; }
QMenu::indicator:checked { image: url(:/icons/check.svg); }
QMenu::right-arrow { image: url(:/icons/chevron-right.svg); width: 10px; height: 10px; right: 10px; }
QMenu#appMenuPopup::item { padding-left: 16px; }
QMenu::separator { height: 1px; background: rgba(255, 255, 255, 30); margin: 4px 8px; }
QLabel#aboutName { color: white; font-size: 20px; font-weight: bold; }
QFrame#aboutCard { background: rgba(26, 31, 38, 225); border: 1px solid rgba(255, 255, 255, 28); border-radius: 16px; }
QFrame#aboutCard QLabel { color: rgba(232, 236, 240, 220); background: transparent; }
QFrame#aboutCard QLabel#aboutNote { color: rgba(255, 255, 255, 140); font-size: 9pt; }
#topTitle { font-weight: bold; letter-spacing: 1px; }
#segment { background: rgba(0, 0, 0, 130); border: 1px solid rgba(255, 255, 255, 40); border-radius: 14px; }
Pill { font-size: 9pt; }
QLabel[role="value"] { color: rgba(255, 255, 255, 200); }
#hint, #status, #screenWarning, #srWarning { color: rgba(255, 255, 255, 150); font-size: 9pt; }
#hint { background: rgba(26, 31, 38, 200); border-radius: 13px; padding: 5px 14px; } /* it sits on the background, light or dark */
#error { color: #ff8a80; }
QPushButton { background: rgba(255, 255, 255, 30); border: 1px solid rgba(255, 255, 255, 40); border-radius: 14px; padding: 0 18px; min-height: 26px; }
QPushButton:hover { background: rgba(255, 255, 255, 50); }
QPushButton:focus { border-color: rgba(255, 255, 255, 170); }
QPushButton#onOff { background: rgba(255, 255, 255, 215); color: #1b2027; font-weight: bold; padding: 0 24px; min-width: 62px; }
QPushButton#onOff[on="true"] { background: rgba(255, 255, 255, 40); color: white; }
QPushButton#flat { background: transparent; border-color: transparent; color: rgba(255, 255, 255, 150); font-size: 9pt; }
QPushButton#flat:hover, QPushButton#flat:focus { color: white; }
QComboBox { background: rgba(0, 0, 0, 120); border: 1px solid rgba(255, 255, 255, 40); border-radius: 14px; padding: 0 12px; min-height: 26px; }
QComboBox:focus { border-color: rgba(255, 255, 255, 170); }
QComboBox:disabled { color: rgba(232, 236, 240, 90); background: rgba(0, 0, 0, 60); border-color: rgba(255, 255, 255, 18); }
QLabel:disabled { color: rgba(232, 236, 240, 90); }
QComboBox::drop-down { border: none; width: 28px; }
QComboBox QAbstractItemView { background: #232930; color: #e8ecf0; selection-background-color: #3a4450; border: 1px solid #3a4450; }
QToolTip { background: #232930; color: #e8ecf0; border: 1px solid #3a4450; }
)";
}

QIcon appIconFallback() { return QIcon(":/icons/dlss5-liveflow.svg"); }
QIcon appIcon() { return QIcon::fromTheme("dlss5-liveflow", appIconFallback()); }

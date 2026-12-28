#pragma once
#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QIcon>
#include <QPixmap>
#include <QRadioButton>
#include <QSlider>
#include <QStringList>

class QLabel; class QToolButton; class QHBoxLayout; class QVBoxLayout;

// The look of the original app's Live Flow page: translucent dark cards over the app's own background.

// A card with a centred upper-case title that folds its body away.
class Card : public QFrame {
    Q_OBJECT
public:
    Card(const QString &title, QWidget *parent = nullptr);
    QVBoxLayout *body() const { return m_bodyLayout; }
    void setHeadSwitch(const QString &name, QWidget *control); // the whole card's switch, in reach while it is folded
    void setCollapsed(bool collapsed);
    bool collapsed() const;
private:
    QWidget *m_body;
    QVBoxLayout *m_bodyLayout;
    QToolButton *m_fold;
    QHBoxLayout *m_headLeft, *m_headRight; // same width, so the title stays centred on the card
};

// An "Off | On" pill switch (a checkbox underneath: toggled/isChecked as usual).
class Toggle : public QCheckBox {
    Q_OBJECT
public:
    explicit Toggle(QWidget *parent = nullptr);
    QSize sizeHint() const override { return {104, 28}; }
protected:
    void paintEvent(QPaintEvent *) override;
    bool hitButton(const QPoint &) const override { return true; }
};

// One segment of a pill selector (a radio button underneath); put the group inside a QFrame named "segment".
class Pill : public QRadioButton {
public:
    explicit Pill(const QString &text, QWidget *parent = nullptr);
    QSize sizeHint() const override;
protected:
    void paintEvent(QPaintEvent *) override;
    bool hitButton(const QPoint &) const override { return true; }
};

// The original's slider: a wide rounded track filled in white up to the value. A click jumps to the spot.
class Slider : public QSlider {
public:
    explicit Slider(QWidget *parent = nullptr);
    QSize sizeHint() const override { return {160, 22}; }
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
private:
    void moveTo(qreal x);
};

// A combo box with a chevron (the stylesheet cannot draw one without an image file).
class Combo : public QComboBox {
public:
    using QComboBox::QComboBox;
protected:
    void paintEvent(QPaintEvent *e) override;
};

// The app's background (assets/wallpaper, dark or light), cropped to fill size; dpr is the screen's pixel ratio.
QPixmap renderBackground(bool dark, QSize size, qreal dpr = 1);
// Whether the system's colour scheme is dark (the palette decides when the platform does not say).
bool systemIsDark();
QString appStyleSheet();
// The app icon: the installed theme icon dlss5-liveflow, else the SVG built into the binary.
QIcon appIcon();
QIcon appIconFallback();

#pragma once
#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QIcon>
#include <QImage>
#include <QLayout>
#include <QPushButton>
#include <QSlider>
#include <QVariant>

class QButtonGroup; class QFrame; class QHBoxLayout; class QLabel;

// The app's look: a slate window, the frame's path as slanted bars down the left side, NVIDIA green for what is
// on. One theme, whatever the system's colour scheme.

// A slanted bar of the sidebar: a stage's name with its current value under it, and the frame's line along the
// window's left edge, green while the frame goes through that stage.
class StageBar : public QAbstractButton {
    Q_OBJECT
public:
    // plain: a one-line bar without the line or a background of its own (Home)
    explicit StageBar(const QString &name, bool plain = false, QWidget *parent = nullptr);
    void setValue(const QString &value);
    QString value() const { return m_value; }
    void setActive(bool active); // the line's colour
    bool isActive() const { return m_active; }
    void setLast(bool last) { m_last = last; update(); } // the line stops at the bar's end
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
protected:
    void paintEvent(QPaintEvent *) override;
private:
    QString m_value;
    bool m_plain, m_active = false, m_last = false;
};

// An on/off switch (a checkbox underneath: toggled/isChecked as usual).
class Toggle : public QCheckBox {
    Q_OBJECT
public:
    explicit Toggle(QWidget *parent = nullptr);
    QSize sizeHint() const override { return {50, 30}; } // the switch and its focus ring
    QSize minimumSizeHint() const override { return sizeHint(); }
protected:
    void paintEvent(QPaintEvent *) override;
    bool hitButton(const QPoint &) const override { return true; }
};

// A thin track filled in green up to a round handle. A click jumps to the spot.
class Slider : public QSlider {
public:
    explicit Slider(QWidget *parent = nullptr);
    QSize sizeHint() const override { return {160, 30}; }
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
private:
    void moveTo(qreal x);
};

// A combo box with a chevron (the stylesheet cannot draw one without an image file). The wheel scrolls the page,
// not the choice.
class Combo : public QComboBox {
public:
    explicit Combo(QWidget *parent = nullptr);
protected:
    void paintEvent(QPaintEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
};

// Widgets side by side, going on in a new line where the width ends.
class Flow : public QLayout {
public:
    explicit Flow(int horizontal, int vertical = 8, QWidget *parent = nullptr) : QLayout(parent), m_h(horizontal), m_v(vertical) { setContentsMargins(0, 0, 0, 0); }
    ~Flow() override { while (QLayoutItem *i = takeAt(0)) delete i; }
    void addItem(QLayoutItem *item) override { m_items << item; }
    int count() const override { return int(m_items.size()); }
    QLayoutItem *itemAt(int i) const override { return m_items.value(i); }
    QLayoutItem *takeAt(int i) override { return i >= 0 && i < m_items.size() ? m_items.takeAt(i) : nullptr; }
    Qt::Orientations expandingDirections() const override { return {}; }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int w) const override { return place({0, 0, w, 0}, false); }
    void setGeometry(const QRect &r) override { QLayout::setGeometry(r); place(r, true); }
    QSize sizeHint() const override;    // all in one line
    QSize minimumSize() const override; // the largest item
private:
    int place(const QRect &r, bool move) const; // returns the height used
    QList<QLayoutItem *> m_items;
    int m_h, m_v;
};

// A row of buttons, one of them pressed, or none (currentIndex -1: the value matches no button).
class Choices : public QWidget {
    Q_OBJECT
public:
    explicit Choices(QWidget *parent = nullptr);
    void addItem(const QString &text, const QVariant &data);
    int count() const;
    int currentIndex() const;
    void setCurrentIndex(int i); // shows it; picked() is only for the user's clicks
    QVariant itemData(int i) const { return m_data.value(i); }
    int findData(const QVariant &data) const { return int(m_data.indexOf(data)); }
    QPushButton *button(int i) const;
signals:
    void picked(int index);
private:
    QButtonGroup *m_group;
    QList<QVariant> m_data;
};

// A big option of a list, one of them picked: its name with a note under it (a radio button underneath).
class Option : public QAbstractButton {
public:
    Option(const QString &name, const QString &note, QWidget *parent = nullptr);
    QSize sizeHint() const override { return {400, 80}; }
protected:
    void paintEvent(QPaintEvent *) override;
private:
    QString m_note;
};

// A slanted progress bar; -1 = working, with no percentage to show.
class Progress : public QWidget {
    Q_OBJECT
public:
    explicit Progress(QWidget *parent = nullptr);
    void setValue(int percent);
    int value() const { return m_value; }
    QSize sizeHint() const override { return {200, 14}; }
protected:
    void paintEvent(QPaintEvent *) override;
    void timerEvent(QTimerEvent *) override { m_phase = (m_phase + 1) % 100; update(); }
    void showEvent(QShowEvent *) override { run(); }
    void hideEvent(QHideEvent *) override { run(); }
private:
    void run(); // the sweep's timer, only while it is seen
    int m_value = 0, m_phase = 0, m_timer = 0;
};

// The same picture before and after the network, with a divider to drag (or the arrow keys).
class Compare : public QWidget {
    Q_OBJECT
public:
    explicit Compare(QWidget *parent = nullptr);
    void setBefore(const QImage &img);
    void setAfter(const QImage &img); // null: only the before is shown, without a divider
    bool hasAfter() const { return !m_after.isNull(); }
    qreal split() const { return m_split; }
    void setSplit(qreal s);
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int w) const override { return w * 9 / 16; }
    QSize sizeHint() const override { return {760, 427}; }
    QSize minimumSizeHint() const override { return {320, 180}; }
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
private:
    const QPixmap &scaled(const QImage &img, QPixmap &cache);
    QImage m_before, m_after;
    QPixmap m_beforePm, m_afterPm; // at the widget's size
    qreal m_split = 0.5;
};

// Label roles the stylesheet knows: "display" (setup and home headline), "title" (a page's), "lead", "muted", "strong".
QLabel *textLabel(const QString &text, const char *role, bool wrap = false);
// kind: "" an outlined button, "primary" the green one, "big" its grey sibling, "quiet" text only. A mouse click
// does not leave it focused, so the focus border always means the keyboard.
QPushButton *pushButton(const QString &text, const char *kind = "", const char *name = "");
QFrame *rule(); // a hairline
// w up to `width` wide, at the left. Its height is worked out for the width it really gets (a maximum width alone
// leaves the layout asking for the height of a wider one).
QHBoxLayout *upTo(QWidget *w, int width);
QWidget *appHeader(qreal dpr); // the sidebar's top: the logo and the app's name
QPixmap checkMark(qreal dpr);         // a green disc with a tick: done
QString appStyleSheet();
// The app icon: the installed theme icon dlss5-liveflow, else the SVG built into the binary.
QIcon appIcon();
QIcon appIconFallback();

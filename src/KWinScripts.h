#pragma once
#include <QObject>
#include <QRect>
#include <QSize>

// KWin scripts, generated here and loaded through org.kde.KWin /Scripting.
QString excludeScript(qint64 pid); // hides this process's non-normal windows (the overlay) from every capture
// Follows the captured window: the portal only gives a PipeWire node, so the script picks the normal
// window with caption `title` (any caption when empty) whose client or frame size equals `size` (logical or device pixels),
// preferring the active one, and reports its geometry to org.dlss5.LiveFlow /LiveFlow targetGeometry.
// The overlay counts as visible only while that window is the active one.
QString followScript(const QString &title, QSize size);

class KWinScripts : public QObject {
    Q_OBJECT
public:
    explicit KWinScripts(QObject *parent = nullptr);
    ~KWinScripts() override;
    bool loadExclude();
    void unloadExclude();
    bool loadFollow(const QString &title, QSize size);
    void unloadFollow();
signals:
    void targetMissing(); // no window has the captured size: there is nowhere to put the overlay
    void targetGeometry(QRect logicalRect, bool visible);
    void targetClass(QString resourceClass); // the captured window's class, for per-game presets
private:
    bool load(const QString &name, const QString &source);
    void unload(const QString &name);
    QObject *m_receiver = nullptr;
};

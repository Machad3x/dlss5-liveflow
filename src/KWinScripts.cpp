#include "KWinScripts.h"
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDir>
#include <QSaveFile>
#include <QStandardPaths>

static const char *kExclude = "dlss5-lf-exclude";
static const char *kFollow = "dlss5-lf-follow";

static QString jsString(const QString &s) {
    QString o = "\"";
    for (const QChar c : s) {
        if (c == '"' || c == '\\') o += '\\', o += c;
        else if (c == '\n') o += "\\n";
        else if (c == '\r') o += "\\r";
        else if (c.unicode() < 0x20) o += QString("\\u%1").arg(int(c.unicode()), 4, 16, QChar('0'));
        else o += c;
    }
    return o + "\"";
}

QString excludeScript(qint64 pid) {
    return QString(R"(// DLSS 5 Live Flow: keep the overlay out of every capture so it never feeds back into itself.
// Layer-shell surfaces report normalWindow=true; they are the only unmovable, switcher-less windows we create.
function mark(w) { if (w.pid == %1 && !w.moveable && w.skipSwitcher) w.excludeFromCapture = true; }
workspace.windowList().forEach(mark);
workspace.windowAdded.connect(mark);
)").arg(pid);
}

QString followScript(const QString &title, QSize size) {
    return QString(R"(// DLSS 5 Live Flow: report the captured window's geometry so the overlay can sit on top of it.
const TITLE = %1, W = %2, H = %3;
// Plasma 6.3+ streams a window in device pixels, its geometry here is logical: try the size both ways. No size: any window.
function sameSize(r, w) {
    return W <= 0 || [1, w.output ? w.output.devicePixelRatio : 1].some(s => Math.abs(r.width * s - W) <= 1 && Math.abs(r.height * s - H) <= 1);
}
function pick() {
    const c = workspace.windowList().filter(w => w.normalWindow && (TITLE === "" || w.caption === TITLE) &&
                                                 (sameSize(w.clientGeometry, w) || sameSize(w.frameGeometry, w)));
    if (c.indexOf(workspace.activeWindow) >= 0) return workspace.activeWindow;
    return c.length ? c[c.length - 1] : null;
}
const target = pick();
// what the stream shows, decided once: after a resize neither size matches W x H any more
const useFrame = target && sameSize(target.frameGeometry, target) && !sameSize(target.clientGeometry, target);
// The overlay stays above everything, so it shows only while the captured window has focus.
function focused() { return workspace.activeWindow === target; }
// Plasma 6.5+ streams the window's popups with it: one reaching past the window's edge makes the picture larger than
// the window, and the overlay would squeeze it in. The window shows as it is until the popup is gone.
function ours(w) { for (let p = w.popupWindow ? w.transientFor : null; p; p = p.transientFor) if (p === target) return true; return false; }
function popupOutside() {
    const f = target.frameGeometry;
    return workspace.windowList().some(w => ours(w) && (w.frameGeometry.x < f.x || w.frameGeometry.y < f.y ||
        w.frameGeometry.x + w.frameGeometry.width > f.x + f.width || w.frameGeometry.y + w.frameGeometry.height > f.y + f.height));
}
function report() {
    if (!target) { callDBus("org.dlss5.LiveFlow", "/LiveFlow", "org.dlss5.LiveFlow", "targetMissing"); return; }
    const g = useFrame ? target.frameGeometry : target.clientGeometry;
    callDBus("org.dlss5.LiveFlow", "/LiveFlow", "org.dlss5.LiveFlow", "targetGeometry",
             Math.round(g.x), Math.round(g.y), Math.round(g.width), Math.round(g.height), !target.minimized && focused() && !popupOutside());
    callDBus("org.dlss5.LiveFlow", "/LiveFlow", "org.dlss5.LiveFlow", "targetClass", target.resourceClass || "");
}
if (target) {
    target.frameGeometryChanged.connect(report);
    target.minimizedChanged.connect(report);
    workspace.windowActivated.connect(report);
    workspace.windowAdded.connect(w => { if (ours(w)) { w.frameGeometryChanged.connect(report); w.closed.connect(report); report(); } });
    workspace.windowRemoved.connect(report);
    target.closed.connect(() => callDBus("org.dlss5.LiveFlow", "/LiveFlow", "org.dlss5.LiveFlow", "targetGeometry", 0, 0, 0, 0, false));
}
report();
)").arg(jsString(title)).arg(size.width()).arg(size.height());
}

namespace {
class Receiver : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.dlss5.LiveFlow")
public:
    explicit Receiver(KWinScripts *owner) : QObject(owner), m_owner(owner) {}
public slots:
    Q_SCRIPTABLE void targetGeometry(int x, int y, int w, int h, bool visible) { emit m_owner->targetGeometry(QRect(x, y, w, h), visible); }
    Q_SCRIPTABLE void targetGeometry(double x, double y, double w, double h, bool visible) {
        targetGeometry(qRound(x), qRound(y), qRound(w), qRound(h), visible);
    }
    Q_SCRIPTABLE void targetMissing() { emit m_owner->targetMissing(); }
    Q_SCRIPTABLE void targetClass(const QString &c) { emit m_owner->targetClass(c); }
private:
    KWinScripts *m_owner;
};
} // namespace

KWinScripts::KWinScripts(QObject *parent) : QObject(parent) {
    m_receiver = new Receiver(this);
    auto bus = QDBusConnection::sessionBus();
    bus.registerService("org.dlss5.LiveFlow");
    bus.registerObject("/LiveFlow", m_receiver, QDBusConnection::ExportScriptableSlots);
}

KWinScripts::~KWinScripts() {
    unloadFollow();
    unloadExclude();
    QDBusConnection::sessionBus().unregisterObject("/LiveFlow");
    QDBusConnection::sessionBus().unregisterService("org.dlss5.LiveFlow");
}

bool KWinScripts::load(const QString &name, const QString &source) {
    unload(name);
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/kwin";
    QDir().mkpath(dir);
    QSaveFile f(dir + "/" + name + ".js");
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(source.toUtf8());
    if (!f.commit()) return false;
    auto bus = QDBusConnection::sessionBus();
    QDBusMessage m = QDBusMessage::createMethodCall("org.kde.KWin", "/Scripting", "org.kde.kwin.Scripting", "loadScript");
    m.setArguments({f.fileName(), name});
    const QDBusReply<int> id = bus.call(m);
    if (!id.isValid() || id.value() < 0) return false;
    const QDBusMessage run = bus.call(QDBusMessage::createMethodCall("org.kde.KWin", QString("/Scripting/Script%1").arg(id.value()), "org.kde.kwin.Script", "run"));
    return run.type() != QDBusMessage::ErrorMessage;
}

void KWinScripts::unload(const QString &name) {
    QDBusMessage m = QDBusMessage::createMethodCall("org.kde.KWin", "/Scripting", "org.kde.kwin.Scripting", "unloadScript");
    m.setArguments({name});
    QDBusConnection::sessionBus().call(m);
}

bool KWinScripts::loadExclude() { return load(kExclude, excludeScript(QCoreApplication::applicationPid())); }
void KWinScripts::unloadExclude() { unload(kExclude); }
bool KWinScripts::loadFollow(const QString &title, QSize size) { return load(kFollow, followScript(title, size)); }
void KWinScripts::unloadFollow() { unload(kFollow); }

#include "KWinScripts.moc"

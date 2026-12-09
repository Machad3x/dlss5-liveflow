#pragma once
#include <QObject>
#include <QTimer>

class QScreen;
struct wl_event_queue; struct wl_registry; struct zkde_screencast_unstable_v1; struct zkde_screencast_stream_unstable_v1;

// KWin's own screencast (zkde_screencast_unstable_v1): a PipeWire feed of one chosen monitor, no portal
// dialog. KWin offers it only to apps whose .desktop file asks for it (X-KDE-Wayland-Interfaces), so an
// uninstalled build falls back to the portal.
class KWinScreencast : public QObject {
    Q_OBJECT
public:
    explicit KWinScreencast(QObject *parent = nullptr);
    ~KWinScreencast() override;
    bool available() const { return m_manager; }
    // Starts the feed; ready(node) or failed(message) follows, closed() when KWin ends it.
    bool streamOutput(QScreen *screen);
    void stop();
signals:
    void ready(quint32 node);
    void failed(const QString &message);
    void closed();
public: // the C listeners Wayland calls back

    static void onGlobal(void *self, wl_registry *r, uint32_t name, const char *iface, uint32_t version);
    static void onGlobalRemove(void *, wl_registry *, uint32_t) {}
    static void onClosed(void *self, zkde_screencast_stream_unstable_v1 *);
    static void onCreated(void *self, zkde_screencast_stream_unstable_v1 *, uint32_t node);
    static void onFailed(void *self, zkde_screencast_stream_unstable_v1 *, const char *error);
private:
    void dispatch();
    struct wl_display *m_display = nullptr;
    wl_event_queue *m_queue = nullptr;
    void *m_displayWrapper = nullptr;
    wl_registry *m_registry = nullptr;
    zkde_screencast_unstable_v1 *m_manager = nullptr;
    zkde_screencast_stream_unstable_v1 *m_stream = nullptr;
    QTimer m_poll; // our queue's events: Qt's Wayland thread reads them in, we dispatch them here
};

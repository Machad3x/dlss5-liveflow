#include "KWinScreencast.h"
#include "zkde-screencast-unstable-v1-client-protocol.h"
#include <QCoreApplication>
#include <QGuiApplication>
#include <QScreen>
#include <QSocketNotifier>
#include <QTimer>
#include <qguiapplication_platform.h>
#include <qscreen_platform.h>
#include <wayland-client.h>
#include <cstdio>
#include <functional>
#include <unistd.h>

namespace {
// The Wayland side, run in the helper process. Our own event queue: Qt's Wayland thread reads the events
// in, we dispatch them on a timer.
struct Cast {
    Cast();
    ~Cast();
    bool available() const { return m_manager; }
    bool streamOutput(QScreen *screen);
    void stop();
    static void onGlobal(void *self, wl_registry *r, uint32_t name, const char *iface, uint32_t version);
    static void onGlobalRemove(void *, wl_registry *, uint32_t) {}
    static void onClosed(void *self, zkde_screencast_stream_unstable_v1 *);
    static void onCreated(void *self, zkde_screencast_stream_unstable_v1 *, uint32_t node);
    static void onFailed(void *self, zkde_screencast_stream_unstable_v1 *, const char *error);
    void dispatch();
    std::function<void(quint32)> onReady;
    std::function<void(const QString &)> onFail;
    std::function<void()> onEnd;
    wl_display *m_display = nullptr;
    wl_event_queue *m_queue = nullptr;
    void *m_displayWrapper = nullptr;
    wl_registry *m_registry = nullptr;
    zkde_screencast_unstable_v1 *m_manager = nullptr;
    zkde_screencast_stream_unstable_v1 *m_stream = nullptr;
    QTimer m_poll;
};

Cast::Cast() {
    auto *app = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (!app || !(m_display = app->display())) return;
    m_queue = wl_display_create_queue(m_display);
    m_displayWrapper = wl_proxy_create_wrapper(m_display);
    wl_proxy_set_queue(static_cast<wl_proxy *>(m_displayWrapper), m_queue);
    m_registry = wl_display_get_registry(static_cast<wl_display *>(m_displayWrapper));
    static const wl_registry_listener listener = {&Cast::onGlobal, &Cast::onGlobalRemove};
    wl_registry_add_listener(m_registry, &listener, this);
    wl_display_roundtrip_queue(m_display, m_queue);
    m_poll.setInterval(50);
    QObject::connect(&m_poll, &QTimer::timeout, [this] { dispatch(); });
}

Cast::~Cast() {
    stop();
    if (m_manager) zkde_screencast_unstable_v1_destroy(m_manager);
    if (m_registry) wl_registry_destroy(m_registry);
    if (m_displayWrapper) wl_proxy_wrapper_destroy(m_displayWrapper);
    if (m_queue) { wl_display_flush(m_display); wl_event_queue_destroy(m_queue); }
}

void Cast::onGlobal(void *self, wl_registry *r, uint32_t name, const char *iface, uint32_t version) {
    auto *k = static_cast<Cast *>(self);
    if (qstrcmp(iface, zkde_screencast_unstable_v1_interface.name) == 0 && !k->m_manager)
        // version 5: the node arrives in `created` (6 replaces it with a serial)
        k->m_manager = static_cast<zkde_screencast_unstable_v1 *>(wl_registry_bind(r, name, &zkde_screencast_unstable_v1_interface, qMin(version, 5u)));
}

bool Cast::streamOutput(QScreen *screen) {
    stop();
    auto *ws = screen ? screen->nativeInterface<QNativeInterface::QWaylandScreen>() : nullptr;
    if (!m_manager || !ws || !ws->output()) return false;
    m_stream = zkde_screencast_unstable_v1_stream_output(m_manager, ws->output(), ZKDE_SCREENCAST_UNSTABLE_V1_POINTER_HIDDEN); // the real one is over the overlay
    static const zkde_screencast_stream_unstable_v1_listener listener = {&Cast::onClosed, &Cast::onCreated, &Cast::onFailed};
    zkde_screencast_stream_unstable_v1_add_listener(m_stream, &listener, this);
    wl_display_flush(m_display);
    m_poll.start();
    return true;
}

void Cast::stop() {
    m_poll.stop();
    if (m_stream) { zkde_screencast_stream_unstable_v1_close(m_stream); m_stream = nullptr; wl_display_flush(m_display); }
}

void Cast::dispatch() {
    if (wl_display_dispatch_queue_pending(m_display, m_queue) < 0) return;
    wl_display_flush(m_display);
}

void Cast::onCreated(void *self, zkde_screencast_stream_unstable_v1 *, uint32_t node) { static_cast<Cast *>(self)->onReady(node); }
void Cast::onFailed(void *self, zkde_screencast_stream_unstable_v1 *, const char *error) {
    auto *k = static_cast<Cast *>(self);
    k->stop();
    k->onFail(QString::fromUtf8(error));
}
void Cast::onClosed(void *self, zkde_screencast_stream_unstable_v1 *) {
    auto *k = static_cast<Cast *>(self);
    k->stop();
    k->onEnd();
}
} // namespace

int runKWinCastHelper(const QString &screenName) {
    auto say = [](const QString &line) { std::printf("%s\n", qPrintable(line)); std::fflush(stdout); };
    QScreen *screen = nullptr;
    for (QScreen *s : QGuiApplication::screens()) if (s->name() == screenName) screen = s;
    Cast cast;
    if (!cast.available()) { say("unavailable"); return 0; }
    if (!screen) { say("failed " + QCoreApplication::translate("LiveFlow", "Monitor %1 is not connected.").arg(screenName)); return 1; }
    cast.onReady = [&](quint32 node) { say(QString("node %1").arg(node)); };
    cast.onFail = [&](const QString &why) { say("failed " + why); QCoreApplication::exit(1); };
    cast.onEnd = [] { QCoreApplication::exit(0); };
    QSocketNotifier in(STDIN_FILENO, QSocketNotifier::Read);
    QObject::connect(&in, &QSocketNotifier::activated, [] { char b[64]; if (::read(STDIN_FILENO, b, sizeof b) <= 0) QCoreApplication::exit(0); });
    if (!cast.streamOutput(screen)) { say("unavailable"); return 0; }
    return QCoreApplication::exec();
}

KWinScreencast::KWinScreencast(QObject *parent) : QObject(parent) {
    m_helper.setProcessChannelMode(QProcess::ForwardedErrorChannel);
    connect(&m_helper, &QProcess::readyReadStandardOutput, this, [this] {
        while (m_helper.canReadLine()) {
            const QString line = QString::fromUtf8(m_helper.readLine()).trimmed();
            if (!line.startsWith("node ") && line != "unavailable" && !line.startsWith("failed ")) continue;
            m_answered = true;
            if (line.startsWith("node ")) { m_started = true; emit ready(line.mid(5).toUInt()); }
            else if (line == "unavailable") emit unavailable();
            else emit failed(line.mid(7));
        }
    });
    connect(&m_helper, &QProcess::finished, this, [this] {
        if (m_started) { m_started = false; emit closed(); }
        else if (!m_answered) { m_answered = true; emit unavailable(); } // it died without a word: the portal takes over
    });
    connect(&m_helper, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) { if (e == QProcess::FailedToStart) emit unavailable(); });
}

KWinScreencast::~KWinScreencast() { stop(); }

void KWinScreencast::streamOutput(QScreen *screen) {
    stop();
    m_answered = false;
    m_helper.start(QCoreApplication::applicationFilePath(), {"--kwin-cast", screen->name()});
}

void KWinScreencast::stop() {
    m_started = false; m_answered = true;
    if (m_helper.state() == QProcess::NotRunning) return;
    m_helper.closeWriteChannel(); // the helper ends its feed and exits
    if (!m_helper.waitForFinished(1000)) { m_helper.kill(); m_helper.waitForFinished(500); }
}

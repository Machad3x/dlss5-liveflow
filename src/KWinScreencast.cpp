#include "KWinScreencast.h"
#include "zkde-screencast-unstable-v1-client-protocol.h"
#include <QGuiApplication>
#include <QScreen>
#include <qguiapplication_platform.h>
#include <qscreen_platform.h>
#include <wayland-client.h>


KWinScreencast::KWinScreencast(QObject *parent) : QObject(parent) {
    auto *app = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (!app || !(m_display = app->display())) return;
    m_queue = wl_display_create_queue(m_display);
    m_displayWrapper = wl_proxy_create_wrapper(m_display);
    wl_proxy_set_queue(static_cast<wl_proxy *>(m_displayWrapper), m_queue);
    m_registry = wl_display_get_registry(static_cast<wl_display *>(m_displayWrapper));
    static const wl_registry_listener listener = {&KWinScreencast::onGlobal, &KWinScreencast::onGlobalRemove};
    wl_registry_add_listener(m_registry, &listener, this);
    wl_display_roundtrip_queue(m_display, m_queue);
    m_poll.setInterval(50);
    connect(&m_poll, &QTimer::timeout, this, &KWinScreencast::dispatch);
}

KWinScreencast::~KWinScreencast() {
    stop();
    if (m_manager) zkde_screencast_unstable_v1_destroy(m_manager);
    if (m_registry) wl_registry_destroy(m_registry);
    if (m_displayWrapper) wl_proxy_wrapper_destroy(m_displayWrapper);
    if (m_queue) { wl_display_flush(m_display); wl_event_queue_destroy(m_queue); }
}

void KWinScreencast::onGlobal(void *self, wl_registry *r, uint32_t name, const char *iface, uint32_t version) {
    auto *k = static_cast<KWinScreencast *>(self);
    if (qstrcmp(iface, zkde_screencast_unstable_v1_interface.name) == 0 && !k->m_manager)
        // version 5: the node arrives in `created` (6 replaces it with a serial)
        k->m_manager = static_cast<zkde_screencast_unstable_v1 *>(wl_registry_bind(r, name, &zkde_screencast_unstable_v1_interface, qMin(version, 5u)));
}

bool KWinScreencast::streamOutput(QScreen *screen) {
    stop();
    auto *ws = screen ? screen->nativeInterface<QNativeInterface::QWaylandScreen>() : nullptr;
    if (!m_manager || !ws || !ws->output()) return false;
    m_stream = zkde_screencast_unstable_v1_stream_output(m_manager, ws->output(), ZKDE_SCREENCAST_UNSTABLE_V1_POINTER_EMBEDDED);
    static const zkde_screencast_stream_unstable_v1_listener listener = {&KWinScreencast::onClosed, &KWinScreencast::onCreated, &KWinScreencast::onFailed};
    zkde_screencast_stream_unstable_v1_add_listener(m_stream, &listener, this);
    wl_display_flush(m_display);
    m_poll.start();
    return true;
}

void KWinScreencast::stop() {
    m_poll.stop();
    if (m_stream) { zkde_screencast_stream_unstable_v1_close(m_stream); m_stream = nullptr; wl_display_flush(m_display); }
}

void KWinScreencast::dispatch() {
    if (wl_display_dispatch_queue_pending(m_display, m_queue) < 0) return;
    wl_display_flush(m_display);
}

void KWinScreencast::onCreated(void *self, zkde_screencast_stream_unstable_v1 *, uint32_t node) { emit static_cast<KWinScreencast *>(self)->ready(node); }
void KWinScreencast::onFailed(void *self, zkde_screencast_stream_unstable_v1 *, const char *error) {
    auto *k = static_cast<KWinScreencast *>(self);
    k->stop();
    emit k->failed(QString::fromUtf8(error));
}
void KWinScreencast::onClosed(void *self, zkde_screencast_stream_unstable_v1 *) {
    auto *k = static_cast<KWinScreencast *>(self);
    k->stop();
    emit k->closed();
}

#include "PwStream.h"
#include <pipewire/pipewire.h>
#include <spa/debug/types.h>
#include <spa/param/video/format-utils.h>
#include <spa/param/video/type-info.h>
#include <spa/param/buffers.h>
#include <spa/pod/builder.h>
#include <poll.h>
#include <cstring>
#include <utility>

void bgrxToRgba(const uchar *src, uchar *dst, int pixels) {
    for (int i = 0; i < pixels; i++, src += 4, dst += 4) { dst[0] = src[2]; dst[1] = src[1]; dst[2] = src[0]; dst[3] = 255; }
}
static void rgbxToRgba(const uchar *src, uchar *dst, int pixels) {
    for (int i = 0; i < pixels; i++, src += 4, dst += 4) { dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; dst[3] = 255; }
}

static void cbParamChanged(void *d, uint32_t id, const struct spa_pod *param) { static_cast<PwStream *>(d)->onParamChanged(id, param); }
static void cbProcess(void *d) { static_cast<PwStream *>(d)->onProcess(); }
static void cbRemoveBuffer(void *d, pw_buffer *b) { static_cast<PwStream *>(d)->onRemoveBuffer(b); }
static void cbState(void *d, enum pw_stream_state, enum pw_stream_state state, const char *) { static_cast<PwStream *>(d)->onState(state); }
static const pw_stream_events kEvents = [] {
    pw_stream_events e{}; e.version = PW_VERSION_STREAM_EVENTS;
    e.param_changed = cbParamChanged; e.process = cbProcess; e.state_changed = cbState; e.remove_buffer = cbRemoveBuffer;
    return e;
}();

// The formats we take, best first: dma-bufs in one of these layouts (none: left out), then shared memory.
static int buildFormats(spa_pod_builder *b, const QList<quint64> &modifiers, const spa_pod *out[2]) {
    const spa_rectangle defSize = SPA_RECTANGLE(1920, 1080), minSize = SPA_RECTANGLE(1, 1), maxSize = SPA_RECTANGLE(8192, 8192);
    const spa_fraction defRate = SPA_FRACTION(60, 1), minRate = SPA_FRACTION(0, 1), maxRate = SPA_FRACTION(1000, 1);
    int n = 0;
    for (const bool dmaBuf : {true, false}) {
        if (dmaBuf && modifiers.isEmpty()) continue;
        spa_pod_frame f, c;
        spa_pod_builder_push_object(b, &f, SPA_TYPE_OBJECT_Format, SPA_PARAM_EnumFormat);
        spa_pod_builder_add(b, SPA_FORMAT_mediaType, SPA_POD_Id(SPA_MEDIA_TYPE_video), SPA_FORMAT_mediaSubtype, SPA_POD_Id(SPA_MEDIA_SUBTYPE_raw),
            SPA_FORMAT_VIDEO_size, SPA_POD_CHOICE_RANGE_Rectangle(&defSize, &minSize, &maxSize),
            SPA_FORMAT_VIDEO_framerate, SPA_POD_CHOICE_RANGE_Fraction(&defRate, &minRate, &maxRate), 0);
        if (dmaBuf) {
            spa_pod_builder_add(b, SPA_FORMAT_VIDEO_format, SPA_POD_CHOICE_ENUM_Id(3, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRA), 0);
            spa_pod_builder_prop(b, SPA_FORMAT_VIDEO_modifier, SPA_POD_PROP_FLAG_MANDATORY | SPA_POD_PROP_FLAG_DONT_FIXATE);
            spa_pod_builder_push_choice(b, &c, SPA_CHOICE_Enum, 0);
            spa_pod_builder_long(b, qint64(modifiers.first())); // the default, then all of them
            for (quint64 m : modifiers) spa_pod_builder_long(b, qint64(m));
            spa_pod_builder_pop(b, &c);
        } else {
            spa_pod_builder_add(b, SPA_FORMAT_VIDEO_format, SPA_POD_CHOICE_ENUM_Id(5, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_RGBx,
                                                                                   SPA_VIDEO_FORMAT_BGRA, SPA_VIDEO_FORMAT_RGBA), 0);
        }
        out[n++] = static_cast<const spa_pod *>(spa_pod_builder_pop(b, &f));
    }
    return n;
}

// A dma-buf of the stream as a texture, in its pw_buffer's user_data. `b` is null once the stream took the buffer away.
struct Imported { VkCompute *vk; pw_buffer *b; VkTexture tex; ~Imported() { vk->destroyTexture(tex); } };
using ImportedPtr = std::shared_ptr<Imported>;

PwStream::PwStream(QObject *parent) : IFrameSource(parent) { pw_init(nullptr, nullptr); }
PwStream::~PwStream() { close(); }

bool PwStream::open(int fd, quint32 node, VkCompute *vk) {
    close();
    m_vk = qEnvironmentVariableIntValue("LF_SHM_CAPTURE") ? nullptr : vk; // to compare
    m_ended = false;
    m_loop = pw_thread_loop_new("dlss5-liveflow-capture", nullptr);
    m_ctx = pw_context_new(pw_thread_loop_get_loop(m_loop), nullptr, 0);
    if (pw_thread_loop_start(m_loop) < 0) { if (fd >= 0) ::close(fd); close(); return false; }
    pw_thread_loop_lock(m_loop);
    m_core = fd >= 0 ? pw_context_connect_fd(m_ctx, fd, nullptr, 0) : pw_context_connect(m_ctx, nullptr, 0); // < 0: the session daemon
    if (!m_core) { pw_thread_loop_unlock(m_loop); close(); return false; }
    m_stream = pw_stream_new(m_core, "dlss5-liveflow", pw_properties_new(PW_KEY_MEDIA_TYPE, "Video", PW_KEY_MEDIA_CATEGORY, "Capture",
                                                                       PW_KEY_MEDIA_ROLE, "Screen", nullptr));
    m_listener = new spa_hook{};
    pw_stream_add_listener(m_stream, static_cast<spa_hook *>(m_listener), &kEvents, this);
    uint8_t buf[4096]; spa_pod_builder b = SPA_POD_BUILDER_INIT(buf, sizeof buf);
    const spa_pod *params[2];
    const int n = buildFormats(&b, m_vk ? m_vk->dmaBufModifiers() : QList<quint64>(), params);
    const int rc = pw_stream_connect(m_stream, PW_DIRECTION_INPUT, node,
                                     pw_stream_flags(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS), params, n);
    pw_thread_loop_unlock(m_loop);
    if (rc < 0) { close(); return false; }
    return true;
}

void PwStream::onParamChanged(quint32 id, const spa_pod *param) {
    if (!param || id != SPA_PARAM_Format) return;
    spa_video_info_raw info{};
    if (spa_format_video_raw_parse(param, &info) < 0) return;
    m_format = info.format;
    m_size = QSize(int(info.size.width), int(info.size.height));
    m_modifier = info.modifier;
    const int types = spa_pod_find_prop(param, nullptr, SPA_FORMAT_VIDEO_modifier) ? 1 << SPA_DATA_DmaBuf : (1 << SPA_DATA_MemFd) | (1 << SPA_DATA_MemPtr);
    uint8_t buf[256]; spa_pod_builder b = SPA_POD_BUILDER_INIT(buf, sizeof buf);
    const spa_pod *p[1] = {static_cast<const spa_pod *>(spa_pod_builder_add_object(&b, SPA_TYPE_OBJECT_ParamBuffers, SPA_PARAM_Buffers,
        SPA_PARAM_BUFFERS_buffers, SPA_POD_Int(4), // the most KWin makes: one being read, the newest waiting, one on its way back, one to draw into
        SPA_PARAM_BUFFERS_dataType, SPA_POD_CHOICE_FLAGS_Int(types)))};
    pw_stream_update_params(m_stream, p, 1);
}

void PwStream::onProcess() {
    pw_buffer *latest = nullptr, *b;
    while ((b = pw_stream_dequeue_buffer(m_stream))) { // keep only the newest frame
        if (latest) pw_stream_queue_buffer(m_stream, latest);
        latest = b;
    }
    if (!latest) return;
    spa_data &d = latest->buffer->datas[0];
    if (d.type == SPA_DATA_DmaBuf) {
        if (!deliverOnCard(latest)) pw_stream_queue_buffer(m_stream, latest);
        return;
    }
    if (d.data && d.chunk && d.chunk->size > 0 && !m_size.isEmpty()) {
        const int w = m_size.width(), h = m_size.height();
        const int stride = d.chunk->stride > 0 ? d.chunk->stride : w * 4;
        auto img = QSharedPointer<QImage>::create(w, h, QImage::Format_RGBA8888);
        const uchar *src = static_cast<const uchar *>(d.data) + d.chunk->offset;
        const bool bgr = m_format == SPA_VIDEO_FORMAT_BGRx || m_format == SPA_VIDEO_FORMAT_BGRA;
        const int rows = pwRows(d.chunk->offset, stride, w, h, d.maxsize);
        if (rows < h) img->fill(Qt::black); // a short buffer leaves the rest black, not garbage
        for (int y = 0; y < rows; y++)
            (bgr ? bgrxToRgba : rgbxToRgba)(src + qint64(y) * stride, img->scanLine(y), w);
        deliver(img, latest->time > 0 ? quint64(latest->time) : 0);
    }
    pw_stream_queue_buffer(m_stream, latest);
}

// Hands the compositor's own buffer out as a frame; it goes back when the last holder lets go. False: the caller gives it back.
bool PwStream::deliverOnCard(pw_buffer *b) {
    const spa_data &d = b->buffer->datas[0];
    if (!m_vk || d.chunk->flags & SPA_CHUNK_FLAG_CORRUPTED) return false; // corrupted: only the pointer changed
    if (!b->user_data) {
        auto im = std::make_shared<Imported>(m_vk, b);
        if (!m_vk->importDmaBuf(im->tex, m_size, int(d.fd), d.chunk->offset, quint32(d.chunk->stride), m_modifier)) {
            qWarning("the captured image cannot be read on the card: taking it through memory");
            m_vk = nullptr;
            uint8_t buf[1024]; spa_pod_builder pb = SPA_POD_BUILDER_INIT(buf, sizeof buf); const spa_pod *p[2];
            pw_stream_update_params(m_stream, p, buildFormats(&pb, {}, p));
            return false;
        }
        b->user_data = new ImportedPtr(im);
    }
    pollfd drawn{int(d.fd), POLLIN, 0};
    ::poll(&drawn, 1, 100); // readable once the compositor's drawing is done
    const ImportedPtr im = *static_cast<ImportedPtr *>(b->user_data);
    deliver({}, b->time > 0 ? quint64(b->time) : 0, GpuFrame(&im->tex, [this, im](VkTexture *) {
        if (!m_loop) return; // closed
        pw_thread_loop_lock(m_loop);
        if (im->b) pw_stream_queue_buffer(m_stream, im->b);
        pw_thread_loop_unlock(m_loop);
    }));
    return true;
}

void PwStream::onRemoveBuffer(pw_buffer *b) {
    auto *im = static_cast<ImportedPtr *>(std::exchange(b->user_data, nullptr));
    if (im) (*im)->b = nullptr; // a frame still out keeps the texture
    delete im;
}

void PwStream::deliver(QSharedPointer<QImage> img, quint64 ptsNs, GpuFrame tex) {
    QMutexLocker l(&m_latestMx);
    const bool waiting = m_latest || m_latestTex; // its delivery is already on the way and will take this one
    m_latest = std::move(img); m_latestTex = std::move(tex); m_latestPts = ptsNs;
    if (waiting) return;
    QMetaObject::invokeMethod(this, [this] {
        QMutexLocker g(&m_latestMx);
        const auto f = std::exchange(m_latest, {});
        const auto t = std::exchange(m_latestTex, {});
        const quint64 pts = m_latestPts;
        g.unlock();
        if (f || t) emit frame(f, pts, t);
    }, Qt::QueuedConnection);
}

void PwStream::onState(int state) {
    if ((state == PW_STREAM_STATE_UNCONNECTED || state == PW_STREAM_STATE_ERROR) && !m_ended) {
        m_ended = true;
        emit ended();
    }
}

void PwStream::close() {
    if (m_loop) pw_thread_loop_lock(m_loop);
    if (m_stream) { m_ended = true; pw_stream_destroy(m_stream); m_stream = nullptr; }
    delete static_cast<spa_hook *>(m_listener); m_listener = nullptr;
    if (m_core) { pw_core_disconnect(m_core); m_core = nullptr; }
    if (m_loop) pw_thread_loop_unlock(m_loop);
    if (m_loop) pw_thread_loop_stop(m_loop);
    if (m_ctx) { pw_context_destroy(m_ctx); m_ctx = nullptr; }
    if (m_loop) { pw_thread_loop_destroy(m_loop); m_loop = nullptr; }
    QMutexLocker l(&m_latestMx);
    m_latestTex.reset();
}

int pwRows(quint32 offset, int stride, int w, int h, quint32 maxsize) {
    if (stride < w * 4 || offset >= maxsize) return 0;
    const qint64 room = qint64(maxsize) - offset; // row y needs y * stride + w * 4 bytes
    return room < w * 4 ? 0 : int(qMin<qint64>(h, (room - w * 4) / stride + 1));
}

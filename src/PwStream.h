#pragma once
#include "Interfaces.h"
#include "VkCompute.h"
#include <QImage>
#include <QMutex>
#include <QObject>
#include <QSharedPointer>
#include <QSize>

struct pw_thread_loop; struct pw_context; struct pw_core; struct pw_stream; struct pw_buffer;

// Rows of a w x h frame (4 bytes/pixel) that fit in a buffer of maxsize bytes starting at offset.
int pwRows(quint32 offset, int stride, int w, int h, quint32 maxsize);
void bgrxToRgba(const uchar *src, uchar *dst, int pixels); // B,G,R,x -> R,G,B,255

// Consumes one PipeWire video node (from the ScreenCast portal): on the card when `vk` and the compositor agree on
// a dma-buf, else in shared-memory buffers handed out as RGBA8888 frames. Runs on PipeWire's own thread; `frame` is emitted from this object's thread, with
// the newest frame only: one still waiting to be delivered is replaced, so a busy receiver never piles them up.
class PwStream : public IFrameSource {
    Q_OBJECT
public:
    explicit PwStream(QObject *parent = nullptr);
    ~PwStream() override;
    bool open(int fd, quint32 node, VkCompute *vk = nullptr); // takes ownership of fd; vk outlives every frame on the card
    void close() override;
public: // PipeWire callbacks
    void onParamChanged(quint32 id, const struct spa_pod *param);
    void onProcess();
    void onRemoveBuffer(pw_buffer *b);
    void onState(int state);
    void deliver(QSharedPointer<QImage> img, quint64 ptsNs, GpuFrame tex = {}); // from any thread
private:
    bool deliverOnCard(pw_buffer *b);
    VkCompute *m_vk = nullptr; // null: shared memory only
    quint64 m_modifier = 0;
    pw_thread_loop *m_loop = nullptr;
    pw_context *m_ctx = nullptr;
    pw_core *m_core = nullptr;
    pw_stream *m_stream = nullptr;
    void *m_listener = nullptr;
    QMutex m_latestMx;
    GpuFrame m_latestTex; // or this
    QSharedPointer<QImage> m_latest; // waiting for this object's thread; guarded by m_latestMx
    quint64 m_latestPts = 0;
    quint32 m_format = 0;
    QSize m_size;
    bool m_ended = false;
};

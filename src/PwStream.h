#pragma once
#include "Interfaces.h"
#include <QImage>
#include <QMutex>
#include <QObject>
#include <QSharedPointer>
#include <QSize>

struct pw_thread_loop; struct pw_context; struct pw_core; struct pw_stream;

// Rows of a w x h frame (4 bytes/pixel) that fit in a buffer of maxsize bytes starting at offset.
int pwRows(quint32 offset, int stride, int w, int h, quint32 maxsize);
void bgrxToRgba(const uchar *src, uchar *dst, int pixels); // B,G,R,x -> R,G,B,255

// Consumes one PipeWire video node (from the ScreenCast portal) in shared-memory buffers and
// hands out RGBA8888 frames. Runs on PipeWire's own thread; `frame` is emitted from this object's thread, with
// the newest frame only: one still waiting to be delivered is replaced, so a busy receiver never piles them up.
class PwStream : public IFrameSource {
    Q_OBJECT
public:
    explicit PwStream(QObject *parent = nullptr);
    ~PwStream() override;
    bool open(int fd, quint32 node); // takes ownership of fd
    void close() override;
public: // PipeWire callbacks
    void onParamChanged(quint32 id, const struct spa_pod *param);
    void onProcess();
    void onState(int state);
    void deliver(QSharedPointer<QImage> img, quint64 ptsNs); // from any thread
private:
    pw_thread_loop *m_loop = nullptr;
    pw_context *m_ctx = nullptr;
    pw_core *m_core = nullptr;
    pw_stream *m_stream = nullptr;
    void *m_listener = nullptr;
    QMutex m_latestMx;
    QSharedPointer<QImage> m_latest; // waiting for this object's thread; guarded by m_latestMx
    quint64 m_latestPts = 0;
    quint32 m_format = 0;
    QSize m_size;
    bool m_ended = false;
};

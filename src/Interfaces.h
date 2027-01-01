#pragma once
#include <QPointF>
#include "lf_protocol.h"
#include <memory>
#include <QImage>
#include <QObject>
#include <QRect>
#include <QSharedPointer>

class VkCompute;
struct VkTexture;

// Seams of the Live Flow loop, so it can be tested without a portal, Wine or a GPU.
class IFrameSource : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual void close() = 0;
signals:
    // may be emitted from another thread; onCard instead of rgba when the capture never left the GPU (let go of it soon: the compositor draws into it again)
    void frame(QSharedPointer<QImage> rgba, quint64 ptsNs, std::shared_ptr<VkTexture> onCard = {});
    void ended();
};

class INetWorker : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual bool busy() const = 0;
    // outSize larger than rgba: DLSS Super Resolution takes the result up to it (empty: same size).
    // jitter: where rgba was sampled inside each pixel, from its center (render pixels), for DLSS SR.
    virtual bool submit(const QImage &rgba, const QByteArray &mvecRG16F, const LfNetParams &p, bool reset, QSize outSize = {}, QPointF jitter = {}) = 0;
    virtual void stop() = 0;
signals:
    void result(QImage rgba, float gpuMs);
    void failed(QString reason);
};

class IOverlay {
public:
    virtual ~IOverlay() = default;
    virtual void presentImage(const QImage &rgba) = 0;
    // Frames shown in order, each not before its steady_clock instant (ns); replaces frames still waiting.
    virtual void presentFrames(const QList<QImage> &frames, const QList<qint64> &atNs) { if (!frames.isEmpty()) presentImage(frames.last()); Q_UNUSED(atNs) }
    // The device whose textures it can show, null when it only takes images; then presentGpuFrames() is presentFrames() for those.
    virtual VkCompute *gpu() const { return nullptr; }
    virtual void presentGpuFrames(const QList<std::shared_ptr<VkTexture>> &, const QList<qint64> &) {}
    virtual int takeShown() { return -1; } // frames that reached the screen since the last call; -1: not counted
    virtual void hideOverlay() = 0;
    virtual void setTarget(QRect logicalRect) = 0;
};

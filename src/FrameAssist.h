#pragma once
#include "VkCompute.h"
#include "FlowEstimator.h"
#include <QImage>
#include <QVector>
#include <optional>

// A new scene: the mean luma change between two frames (160x90, Rec.709) above a quarter of the range.
class SceneCut {
public:
    bool feed(const QImage &frame); // true when this frame starts a new scene
    void reset() { m_last.clear(); }
private:
    QByteArray m_last;
};

// Per-frame GPU help for the live loop: motion of each submitted frame against the one before,
// and the intensity gain on each result. Keeps the submitted frame on the GPU between the two.
class FrameAssist {
public:
    ~FrameAssist();
    bool init(VkCompute &vk);
    // One upload and one submit per frame: the capture scaled to net (area average) is what motion is measured on;
    // toNet is that, or with a jitter the capture sampled at the moved pixel centres (DLSS SR), or the capture
    // itself at full size. mvec: RG16F current->previous motion (empty with no previous frame of this size).
    bool prepare(const QImage &capture, QSize net, std::optional<QPointF> jitter, bool reset, QImage &toNet, QByteArray &mvec,
                 const GpuFrame &onCard = {}); // the capture as a dma-buf texture, instead of `capture`
    // in + (net - in) * gain against the last frame given to prepare(), or the one before it when the next was
    // prepared ahead; net as is when it cannot.
    QImage gain(const QImage &net, float gain, bool oneBefore = false);
    // The same, with the result staying on the card (net as is included); null when it cannot.
    GpuFrame gainOnGpu(const QImage &net, float gain, bool oneBefore = false);
    GpuFrame gainOnGpu(const GpuFrame &net, float gain, bool oneBefore = false); // net already there (ANR SR); never null
    // The stats card over every frame. The last one is the real frame, which the generator still needs clean: it is replaced by a copy.
    void drawHud(QList<GpuFrame> &frames, const QImage &hud, QPoint at);
    VkCompute *gpu() const { return m_vk; }
private:
    const VkTexture *gainBase(QSize net, float gain, bool oneBefore) const; // null: nothing to amplify against
    VkCompute *m_vk = nullptr;
    FlowEstimator m_est;
    VkTexture m_full, m_fullPrev, m_prev, m_cur, m_jit, m_mv, m_net, m_out, m_hud;
    qint64 m_hudKey = 0; // of the image in m_hud
    VkHostBuffer m_imageBack; // toNet; the shared readback buffer takes the motion
    bool m_hasCur = false, m_hasPrev = false; // m_cur/m_full, m_prev/m_fullPrev hold a frame
};

#pragma once
#include "VkCompute.h"
#include <QImage>
#include <QList>

// The motion of one pair of frames at their size, RG16F in pixels; null when there is none.
struct PairMotion { const VkTexture *back = nullptr, *fwd = nullptr; }; // current -> previous, previous -> current

// A frame generator: the frames between the previous real frame and this one.
class IFrameGen {
public:
    virtual ~IFrameGen() = default;
    // Empty for the first frame, after a reset and for the pair that starts the history.
    virtual QList<QImage> generate(const QImage &real, int count, double interval, bool reset) = 0;
    // The same without leaving the card, when it can: the frames are textures of the app's own device.
    virtual bool onGpu() const { return false; }
    virtual QList<GpuFrame> generateOnGpu(const GpuFrame &, int, double, bool) { return {}; }
    // The motion between the frame before and the one generate() gets next, when the app already has it. It must stay as
    // it is until generate() returns.
    virtual bool takesMotion() const { return false; }
    virtual void setMotion(const PairMotion &) {}
    virtual QString problem() const { return {}; } // why it makes no frames of this size, for the user
    virtual int maxMultiplier() const { return 6; } // generated + real frames per real frame
};

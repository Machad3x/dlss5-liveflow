#pragma once
#include "IFrameGen.h"
#include <QString>
#include <memory>

class VkCompute;

// AMD FSR 3.1 frame interpolation (FidelityFX SDK, third_party/fidelityfx) as a frame generator, x2 only.
// Without game motion vectors FSR's interpolation only blends, so it gets FLOW MFG's motion estimate as the game's
// (depth flat) and adds its own optical flow; FSR then does the synthesis. Runs on a Vulkan device of its own,
// frames and motion go through host memory.
class FsrFg : public IFrameGen {
public:
    FsrFg();
    ~FsrFg() override;
    bool init(VkCompute &vk, QString *why);
    QList<QImage> generate(const QImage &real, int count, double interval, bool reset) override;
    int maxMultiplier() const override { return 2; }
private:
    struct Impl;
    std::unique_ptr<Impl> d;
};

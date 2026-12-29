#pragma once
#include "IFrameGen.h"
#include <QString>
#include <memory>

class VkCompute;

// NVIDIA DLSS Frame Generation (the native Linux NGX runtime, libnvidia-ngx-dlssg.so) as a frame generator.
// It has no game data here: the captured frame is the back buffer, motion vectors are zero and depth is flat,
// so it relies on its own optical flow. Runs on a Vulkan device of its own (NGX needs extensions the app's
// device does not enable); frames go in and out through memory both devices share, or through the host where the driver cannot. On RTX 20/30 cards it needs dlssg-open
// (see DlssgOpen.h), which the app sets up at start.
class DlssFg : public IFrameGen {
public:
    DlssFg();
    ~DlssFg() override;
    // runtimeDir holds libnvidia-ngx-dlssg.so.*; false with the reason in *why. app: the device generateOnGpu()'s frames are on.
    bool init(const QString &runtimeDir, QString *why, VkCompute *app = nullptr);
    QList<QImage> generate(const QImage &real, int count, double interval, bool reset) override;
    bool onGpu() const override;
    QList<GpuFrame> generateOnGpu(const GpuFrame &real, int count, double interval, bool reset) override;
    int maxMultiplier() const override;
private:
    struct Impl;
    std::unique_ptr<Impl> d;
};

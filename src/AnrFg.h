#pragma once
#include "IFrameGen.h"
#include <memory>

class AnrDevice;

// Apex Neural Rendering's Frame Generation as a frame generator. There is no game data: depth is flat, and the motion
// is FLOW MFG's estimate, made on the app's device.
class AnrFg : public IFrameGen {
public:
    explicit AnrFg(std::shared_ptr<AnrDevice> dev);
    ~AnrFg() override;
    bool init(QString *why);
    bool prepare(QSize size); // creates it for this size now; the first time ever, the driver builds its programs for ~10 s
    QList<QImage> generate(const QImage &real, int count, double interval, bool reset) override;
    bool onGpu() const override;
    QList<GpuFrame> generateOnGpu(const GpuFrame &real, int count, double interval, bool reset) override;
    int maxMultiplier() const override;
    QString problem() const override;
private:
    struct Impl;
    std::unique_ptr<Impl> d;
};

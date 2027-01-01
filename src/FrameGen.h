#pragma once
#include "IFrameGen.h"
#include "FlowEstimator.h"
#include "FrameSynth.h"
#include <QList>

// Frame generation: per pair of real frames, motion both ways (FlowEstimator) and the frames between
// them (FrameSynth). Inspired by the FLOW MFG of NODIX-TECH's DLSS 5 MANAGER; written from scratch.
class FrameGen : public IFrameGen {
public:
    ~FrameGen() override;
    bool init(VkCompute &vk);
    QList<QImage> generate(const QImage &real, int count, double interval, bool reset) override;
    bool onGpu() const override { return true; }
    bool takesMotion() const override { return true; } // else it estimates its own
    void setMotion(const PairMotion &m) override { m_motion = m; }
    QList<GpuFrame> generateOnGpu(const GpuFrame &real, int count, double interval, bool reset) override;
private:
    VkCompute *m_vk = nullptr;
    FlowEstimator m_est;
    FrameSynth m_synth;
    GpuFrame m_prev, m_cur;
    VkTexture m_mv;
    PairMotion m_motion; // for the next frame only
    bool m_started = false;
};

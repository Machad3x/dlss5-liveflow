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
private:
    VkCompute *m_vk = nullptr;
    FlowEstimator m_est;
    FrameSynth m_synth;
    VkTexture m_prev, m_cur, m_mv, m_out;
    bool m_have = false, m_started = false;
};

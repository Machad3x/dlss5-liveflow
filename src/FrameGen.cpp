#include "FrameGen.h"
#include <utility>

FrameGen::~FrameGen() {
    if (!m_vk) return;
    m_vk->df()->vkDeviceWaitIdle(m_vk->device());
    m_vk->destroyTexture(m_mv);
}

bool FrameGen::init(VkCompute &vk) {
    m_vk = &vk;
    return m_est.init(vk) && m_synth.init(vk);
}

QList<QImage> FrameGen::generate(const QImage &real, int count, double interval, bool reset) {
    GpuFrame in = m_vk->frame(real.size());
    if (!in || !m_vk->upload(real, *in)) in.reset();
    QList<QImage> out;
    for (const GpuFrame &f : generateOnGpu(in, count, interval, reset)) out << m_vk->download(*f);
    return out;
}

QList<GpuFrame> FrameGen::generateOnGpu(const GpuFrame &real, int count, double interval, bool reset) {
    const PairMotion given = std::exchange(m_motion, {});
    m_prev = std::exchange(m_cur, real);
    if (!m_cur || !m_prev || reset || m_prev->size != m_cur->size) { m_started = false; return {}; }
    const QSize size = m_cur->size;
    const bool have = given.back && given.fwd && given.back->size == size && given.fwd->size == size;
    if (!have && ((m_mv.size != size && !m_vk->createTexture(m_mv, size, VK_FORMAT_R16G16_SFLOAT)) || !m_est.resize(size, true))) return {};
    if (!m_synth.resize(size)) return {};
    if (have) m_est.forget();
    const float accumulate = m_started ? 1.0f : -1.0f;
    m_est.setInterval(interval);
    if (!m_vk->runOnce([&](VkCommandBuffer cb) {
            if (!have) m_est.run(cb, *m_prev, *m_cur, m_mv);
            m_synth.preparePair(cb, *m_prev, *m_cur, have ? *given.back : m_mv, have ? *given.fwd : m_est.reverse(), accumulate);
        })) return {};
    const bool draw = m_started; // nothing is drawn within the pair that starts the history
    m_started = true;
    QList<GpuFrame> out;
    for (int k = 1; draw && k <= count; k++) { // a submit each: with one queue, the overlay shows its frames in between
        const GpuFrame f = m_vk->frame(size);
        if (!f || !m_vk->runOnce([&](VkCommandBuffer cb) { m_synth.makeFrame(cb, float(k) / float(count + 1), *f); })) return {};
        out << f;
    }
    return out;
}

#include "FrameGen.h"

FrameGen::~FrameGen() {
    if (!m_vk) return;
    m_vk->df()->vkDeviceWaitIdle(m_vk->device());
    for (VkTexture *t : {&m_prev, &m_cur, &m_mv, &m_out}) m_vk->destroyTexture(*t);
}

bool FrameGen::init(VkCompute &vk) {
    m_vk = &vk;
    return m_est.init(vk) && m_synth.init(vk);
}

QList<QImage> FrameGen::generate(const QImage &real, int count, double interval, bool reset) {
    const QSize size = real.size();
    if (size != m_cur.size) reset = true;
    std::swap(m_prev, m_cur);
    const bool pair = m_have && !reset;
    m_have = m_vk->upload(real, m_cur);
    if (!m_have || !pair || m_prev.size != size) { m_started = false; return {}; }
    if (m_mv.size != size && !m_vk->createTexture(m_mv, size, VK_FORMAT_R16G16_SFLOAT)) return {};
    if (m_out.size != size && !m_vk->createTexture(m_out, size, VK_FORMAT_R8G8B8A8_UNORM)) return {};
    if (!m_est.resize(size) || !m_synth.resize(size)) return {};
    const float accumulate = m_started ? 1.0f : -1.0f;
    m_est.setInterval(interval);
    if (!m_vk->runOnce([&](VkCommandBuffer cb) {
            m_est.run(cb, m_prev, m_cur, m_mv);
            m_synth.preparePair(cb, m_prev, m_cur, m_mv, m_est.reverse(), accumulate);
        })) return {};
    const bool draw = m_started; // nothing is drawn within the pair that starts the history
    m_started = true;
    QList<QImage> out;
    for (int k = 1; draw && k <= count; k++) {
        const float t = float(k) / float(count + 1);
        bool read = false;
        if (!m_vk->runOnce([&](VkCommandBuffer cb) { m_synth.makeFrame(cb, t, m_out); read = m_vk->recordDownload(cb, m_out); }) || !read) return {};
        out << m_vk->readbackImage(m_out);
    }
    return out;
}

#include "FlowEstimator.h"

static const char *const kPassNames[] = {"est_down0", "est_down", "est_search", "est_up", "est_refine", "est_fill", "est_out"};
static constexpr uint32_t kBindings = 11;
static constexpr int kMaxW = 800, kMaxH = 450, kFineW = 960, kFineH = 540, kMinLevel = 16, kWideLevel = 256;
static constexpr VkFormat kPix = VK_FORMAT_R16G16B16A16_SFLOAT;

FlowEstimator::~FlowEstimator() {
    if (!m_vk) return;
    m_vk->df()->vkDeviceWaitIdle(m_vk->device());
    release();
    for (VkTexture *t : {&m_dummy8, &m_dummy16, &m_dummy2}) m_vk->destroyTexture(*t);
    for (auto &p : m_pass) m_vk->destroyPipeline(p);
}

bool FlowEstimator::init(VkCompute &vk) {
    m_vk = &vk;
    QList<VkDescriptorSetLayoutBinding> b;
    for (uint32_t i = 0; i < kBindings; i++) b << VkDescriptorSetLayoutBinding{i, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    for (int i = 0; i < kPasses; i++)
        if (!vk.createPipeline(m_pass[i], kPassNames[i], b, 32)) return false;
    return vk.createTexture(m_dummy8, {1, 1}, VK_FORMAT_R8G8B8A8_UNORM) && vk.createTexture(m_dummy16, {1, 1}, kPix)
        && vk.createTexture(m_dummy2, {1, 1}, VK_FORMAT_R16G16_SFLOAT);
}

void FlowEstimator::release() {
    for (Level &l : m_levels)
        for (VkTexture *t : {&l.prev, &l.cur, &l.flowA, &l.flowB}) m_vk->destroyTexture(*t);
    m_levels.clear();
    m_vk->destroyTexture(m_history); m_vk->destroyTexture(m_reverse);
    m_size = {};
    m_haveHistory = false;
}

bool FlowEstimator::resize(QSize frame, bool fine) {
    if (frame == m_size && fine == m_fine) return true;
    release();
    m_fine = fine; m_ratio = 1;
    while (m_ratio < 4 && ((frame.width() + m_ratio - 1) / m_ratio > kMaxW || (frame.height() + m_ratio - 1) / m_ratio > kMaxH)) m_ratio *= 2;
    m_light = fine && m_ratio > 1 && frame.width() * 2 <= kFineW * m_ratio && frame.height() * 2 <= kFineH * m_ratio;
    if (m_light) m_ratio /= 2;
    QSize s((frame.width() + m_ratio - 1) / m_ratio, (frame.height() + m_ratio - 1) / m_ratio);
    for (;;) {
        Level l;
        if (!m_vk->createTexture(l.prev, s, kPix) || !m_vk->createTexture(l.cur, s, kPix) || !m_vk->createTexture(l.flowA, s, kPix)
            || !m_vk->createTexture(l.flowB, s, kPix)) { m_levels << l; release(); return false; }
        m_levels << l;
        const QSize next((s.width() + 1) / 2, (s.height() + 1) / 2);
        if (next.width() < kMinLevel || next.height() < kMinLevel) break;
        s = next;
    }
    if (!m_vk->createTexture(m_history, m_levels[0].prev.size, kPix) || !m_vk->createTexture(m_reverse, frame, VK_FORMAT_R16G16_SFLOAT)) {
        release(); return false;
    }
    m_size = frame;
    return true;
}

void FlowEstimator::dispatch(VkCommandBuffer cb, Pass pass, QSize size, const VkTexture *const tex[kBindings], int step, int flags, QSizeF scale) {
    // unused bindings get a 1x1 texture of their format
    const VkTexture *fill[kBindings] = {&m_dummy8, &m_dummy8, &m_dummy16, &m_dummy16, &m_dummy16, &m_dummy16, &m_dummy16, &m_dummy16, &m_dummy16, &m_dummy2, &m_dummy2};
    VkDescriptorImageInfo ii[kBindings];
    VkWriteDescriptorSet w[kBindings];
    for (uint32_t i = 0; i < kBindings; i++) {
        ii[i] = {VK_NULL_HANDLE, (tex[i] ? tex[i] : fill[i])->view, VK_IMAGE_LAYOUT_GENERAL};
        w[i] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, VK_NULL_HANDLE, i, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, &ii[i], nullptr, nullptr};
    }
    struct { int32_t w, h, radius, step, ratio, flags; float sx, sy; } pc{size.width(), size.height(), m_radius, step, m_ratio, flags, float(scale.width()), float(scale.height())};
    auto *df = m_vk->df();
    m_vk->computeBarrier(cb);
    df->vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, m_pass[pass].pipeline);
    m_vk->pushDescriptors(cb, VK_PIPELINE_BIND_POINT_COMPUTE, m_pass[pass].layout, 0, kBindings, w);
    df->vkCmdPushConstants(cb, m_pass[pass].layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof pc, &pc);
    df->vkCmdDispatch(cb, uint32_t(size.width() + 7) / 8, uint32_t(size.height() + 7) / 8, 1);
}

void FlowEstimator::run(VkCommandBuffer cb, const VkTexture &prev, const VkTexture &cur, const VkTexture &outMv) {
    estimate(cb, prev, cur);
    write(cb, prev, cur, outMv, &m_reverse);
}

void FlowEstimator::estimate(VkCommandBuffer cb, const VkTexture &prev, const VkTexture &cur) {
    if (m_levels.isEmpty()) return;
    const int top = int(m_levels.size()) - 1;
    { // pyramid
        const VkTexture *t[kBindings] = {&prev, &cur, nullptr, nullptr, &m_levels[0].prev, &m_levels[0].cur};
        dispatch(cb, Down0, m_levels[0].prev.size, t);
        for (int l = 1; l <= top; l++) {
            const VkTexture *u[kBindings] = {nullptr, nullptr, &m_levels[l - 1].prev, &m_levels[l - 1].cur, &m_levels[l].prev, &m_levels[l].cur};
            dispatch(cb, Down, m_levels[l].prev.size, u);
        }
    }
    // coarse to fine; each level ends with its motion in flowA
    for (int l = top; l >= 0; l--) {
        Level &L = m_levels[l];
        const QSize s = L.prev.size;
        auto refine = [&](int step, int flags) {
            const VkTexture *t[kBindings] = {nullptr, nullptr, &L.prev, &L.cur, nullptr, nullptr, &L.flowA, &L.flowB, &m_history};
            dispatch(cb, Refine, s, t, step, flags);
            std::swap(L.flowA, L.flowB);
        };
        if (l == top) {
            const VkTexture *t[kBindings] = {nullptr, nullptr, &L.prev, &L.cur, nullptr, nullptr, nullptr, &L.flowA};
            dispatch(cb, Search, s, t);
        } else {
            const VkTexture *t[kBindings] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &m_levels[l + 1].flowA, &L.flowA};
            dispatch(cb, Up, s, t);
        }
        const int history = l == 0 && m_haveHistory ? 2 : 0;
        // the last pair's motion is a candidate at every level: what was found once is not lost again
        // (the light level 0 only sharpens what the level above found: a third of the work, nearly all of the quality)
        if (l > 0 || !m_light) for (int step : {4, 2, 1}) refine(step, (m_haveHistory ? 2 | l << 4 : 0) | (l > 0 && s.width() <= kWideLevel && step == 4 ? 8 : 0));
        if (l == 0) {
            refine(1, 1 | history); // sub-pixel
            if (!m_light) refine(2, 4); // settle
            refine(1, 4);
            const VkTexture *t[kBindings] = {nullptr, nullptr, &L.prev, &L.cur, nullptr, nullptr, &L.flowA, &L.flowB, &m_history};
            dispatch(cb, Fill, s, t, 0, history);
            std::swap(L.flowA, L.flowB);
        }
    }
    std::swap(m_levels[0].flowA, m_history); // this pair's motion, for write() and as the next pair's history
    m_haveHistory = true;
}

void FlowEstimator::write(VkCommandBuffer cb, const VkTexture &prev, const VkTexture &cur, const VkTexture &back, const VkTexture *fwd) {
    if (!m_haveHistory) return;
    const VkTexture *t[kBindings] = {&prev, &cur, nullptr, nullptr, nullptr, nullptr, &m_history, nullptr, nullptr, &back, fwd};
    dispatch(cb, Out, back.size, t, 0, fwd ? 0 : 1, {double(m_ratio) * back.size.width() / m_size.width(), double(m_ratio) * back.size.height() / m_size.height()});
}

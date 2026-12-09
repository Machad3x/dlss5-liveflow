#include "FrameSynth.h"

static const char *const kPassNames[] = {"mfg_prepare", "mfg_key", "mfg_flow", "mfg_compose"};
static constexpr uint32_t kBindings = 11;

FrameSynth::~FrameSynth() {
    if (!m_vk) return;
    m_vk->df()->vkDeviceWaitIdle(m_vk->device());
    release();
    for (auto &p : m_pass) m_vk->destroyPipeline(p);
}

bool FrameSynth::init(VkCompute &vk) {
    m_vk = &vk;
    QList<VkDescriptorSetLayoutBinding> b;
    for (uint32_t i = 0; i < kBindings; i++) b << VkDescriptorSetLayoutBinding{i, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    for (int i = 0; i < kPasses; i++)
        if (!vk.createPipeline(m_pass[i], kPassNames[i], b, 16)) return false;
    return true;
}

void FrameSynth::release() {
    for (VkTexture *t : {&m_info, &m_still, &m_keyP, &m_keyC, &m_flowP, &m_flowC}) m_vk->destroyTexture(*t);
    m_size = {};
}

bool FrameSynth::resize(QSize frame) {
    if (frame == m_size) return true;
    release();
    const bool ok = m_vk->createTexture(m_info, frame, VK_FORMAT_R16G16B16A16_SFLOAT) && m_vk->createTexture(m_still, frame, VK_FORMAT_R16G16_SFLOAT)
        && m_vk->createTexture(m_keyP, frame, VK_FORMAT_R32_UINT) && m_vk->createTexture(m_keyC, frame, VK_FORMAT_R32_UINT)
        && m_vk->createTexture(m_flowP, frame, VK_FORMAT_R16G16_SFLOAT) && m_vk->createTexture(m_flowC, frame, VK_FORMAT_R16G16_SFLOAT);
    if (ok) m_size = frame;
    return ok;
}

void FrameSynth::dispatch(VkCommandBuffer cb, Pass pass, float t, int fromCur, float accumulate, const VkTexture &out) {
    const VkTexture *tex[kBindings] = {m_prev, m_cur, m_back, m_fwd, &m_info, &m_still, &m_keyP, &m_keyC, &m_flowP, &m_flowC, &out};
    VkDescriptorImageInfo ii[kBindings];
    VkWriteDescriptorSet w[kBindings];
    for (uint32_t i = 0; i < kBindings; i++) {
        ii[i] = {VK_NULL_HANDLE, tex[i]->view, VK_IMAGE_LAYOUT_GENERAL};
        w[i] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, VK_NULL_HANDLE, i, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, &ii[i], nullptr, nullptr};
    }
    struct { float t; int32_t fromCur; float accumulate, pad; } pc{t, fromCur, accumulate, 0};
    auto *df = m_vk->df();
    m_vk->computeBarrier(cb);
    df->vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, m_pass[pass].pipeline);
    m_vk->pushDescriptors(cb, VK_PIPELINE_BIND_POINT_COMPUTE, m_pass[pass].layout, 0, kBindings, w);
    df->vkCmdPushConstants(cb, m_pass[pass].layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof pc, &pc);
    df->vkCmdDispatch(cb, uint32_t(m_size.width() + 7) / 8, uint32_t(m_size.height() + 7) / 8, 1);
}

void FrameSynth::preparePair(VkCommandBuffer cb, const VkTexture &prev, const VkTexture &cur, const VkTexture &back, const VkTexture &fwd,
                             float accumulate) {
    m_prev = &prev; m_cur = &cur; m_back = &back; m_fwd = &fwd;
    dispatch(cb, Prepare, 0, 0, accumulate, cur); // out unused here; any RGBA8 image fills the binding
}

void FrameSynth::makeFrame(VkCommandBuffer cb, float t, const VkTexture &out) {
    if (!m_prev) return;
    m_vk->computeBarrier(cb);
    const VkClearColorValue empty{.uint32 = {0xffffffffu, 0, 0, 0}};
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    for (VkTexture *k : {&m_keyP, &m_keyC}) m_vk->df()->vkCmdClearColorImage(cb, k->image, VK_IMAGE_LAYOUT_GENERAL, &empty, 1, &all);
    for (int fromCur : {0, 1}) dispatch(cb, Key, t, fromCur, 0, out);
    for (int fromCur : {0, 1}) dispatch(cb, Flow, t, fromCur, 0, out);
    dispatch(cb, Compose, t, 0, 0, out);
}

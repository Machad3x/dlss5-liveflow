#pragma once
#include "VkCompute.h"

// LiveFlow's frame synthesis (shaders/mfg.comp): the picture at t in [0, 1] between two real frames,
// from motion both ways. Each real frame's pixels are splatted to where they are at t, the better
// match winning where several land (a z-buffer for 2-D motion), so moving edges stay sharp; a surface
// seen in only one frame (being covered or uncovered) is taken from that frame alone, and pixels that
// stayed unchanged for a few pairs (a HUD) are shown as they are.
class FrameSynth {
public:
    ~FrameSynth();
    bool init(VkCompute &vk);
    bool resize(QSize frame);
    // prev/cur RGBA8; back current->previous and fwd previous->current, RG16F in pixels, at the frame size.
    // accumulate: 1 carries the stillness history on, -1 starts it over. The textures must stay
    // unchanged until the pair's last makeFrame().
    void preparePair(VkCommandBuffer cb, const VkTexture &prev, const VkTexture &cur, const VkTexture &back, const VkTexture &fwd,
                     float accumulate);
    void makeFrame(VkCommandBuffer cb, float t, const VkTexture &out); // RGBA8 at the frame size
private:
    enum Pass { Prepare, Key, Flow, Compose, kPasses };
    void release();
    void dispatch(VkCommandBuffer cb, Pass pass, float t, int fromCur, float accumulate, const VkTexture &out);
    VkCompute *m_vk = nullptr;
    VkCompute::Pipeline m_pass[kPasses];
    VkTexture m_info, m_still, m_keyP, m_keyC, m_flowP, m_flowC;
    const VkTexture *m_prev = nullptr, *m_cur = nullptr, *m_back = nullptr, *m_fwd = nullptr;
    QSize m_size;
};

#pragma once
#include "VkCompute.h"
#include <QList>

// LiveFlow's motion estimation (shaders/flow_est.comp): motion both ways between two frames,
// coarse to fine on a pyramid by recursive candidate search, at most 800x450 inside and brought to
// the frame size along image edges.
class FlowEstimator {
public:
    ~FlowEstimator();
    bool init(VkCompute &vk);
    // fine: for in-between frames. Where one more doubling stays within 960x540 (1080p at half its size instead of a
    // quarter), a light pass at that size ends the search.
    bool resize(QSize frame, bool fine = false);
    // prev/cur: RGBA8 at the resize() size; outMv: RG16F there, current -> previous in pixels.
    // Records only.
    void run(VkCommandBuffer cb, const VkTexture &prev, const VkTexture &cur, const VkTexture &outMv);
    // The same in two steps, to have one pair's motion at more than one size. prev/cur of write(): the two frames at the
    // size of back (and fwd, previous -> current, when wanted), any size of the same picture.
    void estimate(VkCommandBuffer cb, const VkTexture &prev, const VkTexture &cur);
    void write(VkCommandBuffer cb, const VkTexture &prev, const VkTexture &cur, const VkTexture &back, const VkTexture *fwd);
    const VkTexture &reverse() const { return m_reverse; } // previous -> current, written by run()
    void forget() { m_haveHistory = false; } // pairs were skipped: the next one starts over
    // the search reaches farther when frames come farther apart
    void setInterval(double seconds) { m_radius = seconds >= 1.0 / 20.0 ? 6 : (seconds >= 1.0 / 40.0 ? 4 : 3); }
private:
    enum Pass { Down0, Down, Search, Up, Refine, Fill, Out, kPasses };
    struct Level { VkTexture prev, cur, flowA, flowB; };
    void release();
    void dispatch(VkCommandBuffer cb, Pass pass, QSize size, const VkTexture *const tex[11], int step = 0, int flags = 0, QSizeF scale = {1, 1});
    VkCompute *m_vk = nullptr;
    VkCompute::Pipeline m_pass[kPasses];
    QList<Level> m_levels;
    VkTexture m_history, // level 0's motion of the last pair
              m_reverse, m_dummy8, m_dummy16, m_dummy2;
    QSize m_size;
    int m_ratio = 1, m_radius = 4;
    bool m_haveHistory = false, m_fine = false, m_light = false;
};

#include "FrameAssist.h"
#include <cstring>

bool SceneCut::feed(const QImage &frame) {
    // 160x90 Rec.709 luma. Fast not Smooth: SmoothTransformation costs up to ~8 ms scaling a 4K frame,
    // and the 0.24 cut threshold sits far above the aliasing a point sample adds.
    const QImage small = frame.scaled(160, 90, Qt::IgnoreAspectRatio, Qt::FastTransformation).convertToFormat(QImage::Format_RGBA8888);
    QByteArray luma(160 * 90, 0);
    for (int y = 0; y < 90; y++) {
        const uchar *s = small.constScanLine(y);
        for (int x = 0; x < 160; x++, s += 4) luma[y * 160 + x] = char(qRound(0.2126 * s[0] + 0.7152 * s[1] + 0.0722 * s[2]));
    }
    const bool first = m_last.size() != luma.size();
    quint64 sum = 0;
    if (!first)
        for (int i = 0; i < luma.size(); i++) sum += quint64(qAbs(int(uchar(luma[i])) - int(uchar(m_last[i]))));
    m_last = luma;
    return !first && double(sum) / (255.0 * luma.size()) > 0.24;
}

FrameAssist::~FrameAssist() {
    if (!m_vk) return;
    m_vk->df()->vkDeviceWaitIdle(m_vk->device());
    for (VkTexture *t : {&m_full, &m_fullPrev, &m_prev, &m_cur, &m_jit, &m_mv, &m_low, &m_pair.back, &m_pair.fwd, &m_pairPrev.back, &m_pairPrev.fwd, &m_net, &m_out, &m_hud}) m_vk->destroyTexture(*t);
    m_vk->destroyHostBuffer(m_imageBack);
}

bool FrameAssist::init(VkCompute &vk) {
    m_vk = &vk;
    return m_est.init(vk);
}

bool FrameAssist::ensure(VkTexture &t, QSize s, VkFormat f) {
    if (t.size == s && t.format == f) return true;
    m_vk->destroyTexture(t);
    return m_vk->createTexture(t, s, f);
}

bool FrameAssist::prepare(const QImage &capture, QSize net, std::optional<QPointF> jitter, bool reset, QImage &toNet, QByteArray &mvec, QSize pair, const GpuFrame &onCard) {
    mvec.clear();
    if (net != m_cur.size) reset = true;
    std::swap(m_prev, m_cur); // the last frame becomes prev
    std::swap(m_fullPrev, m_full);
    std::swap(m_pairPrev, m_pair);
    m_pair.have = false;
    m_hasPrev = m_hasCur; m_hasCur = false;
    const bool havePrev = m_hasPrev && !reset;
    const bool again = !onCard && capture.isNull();
    const QSize size = onCard ? onCard->size : again ? m_fullPrev.size : capture.size();
    if (size.isEmpty() || !(onCard || again ? ensure(m_full, size, VK_FORMAT_R8G8B8A8_UNORM) : m_vk->stageUpload(capture, m_full)) || !ensure(m_cur, net, VK_FORMAT_R8G8B8A8_UNORM)) return false;
    if (jitter && !ensure(m_jit, net, VK_FORMAT_R8G8B8A8_UNORM)) return false;
    const bool estimate = havePrev && m_prev.size == net;
    // One estimate serves the network and the generator: on the larger of the two sizes, then written at both.
    const bool atFull = pair == size && pair != net && m_fullPrev.size == pair;
    const bool forPair = estimate && (pair == net || atFull);
    const VkTexture &from = atFull ? m_fullPrev : m_prev, &to = atFull ? m_full : m_cur;
    if (estimate && !m_est.resize(atFull ? pair : net, forPair)) return false;
    if (forPair && (!ensure(m_pair.back, pair, VK_FORMAT_R16G16_SFLOAT) || !ensure(m_pair.fwd, pair, VK_FORMAT_R16G16_SFLOAT))) return false;
    if (estimate && pair != net && !ensure(m_mv, net, VK_FORMAT_R16G16_SFLOAT)) return false;
    const VkTexture &mv = pair == net ? m_pair.back : m_mv;
    const bool readImage = jitter || onCard || again || net != size;
    bool readMv = false, readImg = false;
    if (!m_vk->runOnce([&](VkCommandBuffer cb) {
            if (onCard) m_vk->recordFromDmaBuf(cb, *onCard, m_full);
            else if (again) m_vk->copy(cb, m_fullPrev, m_full);
            else m_vk->recordUpload(cb, m_full);
            m_vk->downscale(cb, m_full, m_cur, jitter ? &m_jit : nullptr, jitter.value_or(QPointF()));
            if (estimate) {
                m_est.estimate(cb, from, to);
                if (forPair) m_est.write(cb, from, to, m_pair.back, &m_pair.fwd);
                if (pair != net) m_est.write(cb, m_prev, m_cur, m_mv, nullptr);
                readMv = m_vk->recordDownload(cb, mv);
            }
            if (readImage) readImg = m_vk->recordDownload(cb, jitter ? m_jit : m_cur, &m_imageBack);
        }) || (readImage && !readImg))
        return false;
    m_hasCur = true; m_pair.have = forPair;
    if (readMv) mvec = m_vk->readback(mv);
    toNet = readImage ? m_vk->readbackImage(jitter ? m_jit : m_cur, &m_imageBack) : capture;
    return true;
}

FrameAssist::Way FrameAssist::way(QSize net, float g, bool oneBefore, bool detail) const {
    Way w{How::AsIs, net, oneBefore ? &m_prev : &m_cur, oneBefore ? &m_fullPrev : &m_full};
    if (!(oneBefore ? m_hasPrev : m_hasCur)) return w;
    if (net == w.small->size) {
        if (detail && w.full->size != net) { w.how = How::Detail; w.out = w.full->size; }
        else if (g > 1.0f) w.how = How::Gain;
    } else if (g > 1.0f && net.width() > w.small->size.width()) w.how = How::OverSr;
    return w;
}

bool FrameAssist::ready(const Way &w) { return w.how != How::OverSr || ensure(m_low, w.small->size, VK_FORMAT_R8G8B8A8_UNORM); }

void FrameAssist::record(VkCommandBuffer cb, const Way &w, const VkTexture &net, const VkTexture &out, float gain) {
    const float g = qBound(1.0f, gain, 3.0f);
    if (w.how == How::Gain) m_vk->applyGain(cb, *w.small, net, out, g);
    if (w.how == How::Detail) m_vk->compose(cb, *w.full, net, *w.small, out, g);
    if (w.how == How::OverSr) {
        m_vk->downscale(cb, net, m_low, nullptr, {});
        m_vk->compose(cb, net, m_low, *w.small, out, g - 1);
    }
}

GpuFrame FrameAssist::gainOnGpu(const QImage &net, float g, bool oneBefore, bool detail) {
    const Way w = way(net.size(), g, oneBefore, detail);
    GpuFrame out = m_vk->frame(w.out);
    if (!out) return {};
    if (w.how == How::AsIs) return m_vk->upload(net, *out) ? out : GpuFrame();
    if (!ready(w) || !m_vk->stageUpload(net, m_net)) return {};
    return m_vk->runOnce([&](VkCommandBuffer cb) { m_vk->recordUpload(cb, m_net); record(cb, w, m_net, *out, g); }) ? out : GpuFrame();
}

GpuFrame FrameAssist::gainOnGpu(const GpuFrame &net, float g, bool oneBefore) {
    const Way w = way(net->size, g, oneBefore, false);
    const GpuFrame out = w.how != How::AsIs && ready(w) ? m_vk->frame(w.out) : nullptr;
    return out && m_vk->runOnce([&](VkCommandBuffer cb) { record(cb, w, *net, *out, g); }) ? out : net;
}

void FrameAssist::drawHud(QList<GpuFrame> &frames, const QImage &hud, QPoint at) {
    if (frames.isEmpty()) return;
    if (m_hudKey != hud.cacheKey()) {
        m_hudKey = 0;
        if (!m_vk->upload(hud, m_hud)) return;
        m_hudKey = hud.cacheKey();
    }
    const GpuFrame real = frames.last(), shown = m_vk->frame(real->size);
    if (!shown) return;
    if (m_vk->runOnce([&](VkCommandBuffer cb) {
            m_vk->copy(cb, *real, *shown);
            for (int i = 0; i + 1 < frames.size(); i++) m_vk->drawHud(cb, *frames[i], m_hud, at);
            m_vk->drawHud(cb, *shown, m_hud, at);
        })) frames.last() = shown;
}

QImage FrameAssist::gain(const QImage &net, float g, bool oneBefore, bool detail) {
    const Way w = way(net.size(), g, oneBefore, detail);
    if (w.how == How::AsIs || !ready(w) || !m_vk->stageUpload(net, m_net) || !ensure(m_out, w.out, VK_FORMAT_R8G8B8A8_UNORM)) return net;
    bool read = false; // one submit for the upload, the gain and the readback
    if (!m_vk->runOnce([&](VkCommandBuffer cb) {
            m_vk->recordUpload(cb, m_net);
            record(cb, w, m_net, m_out, g);
            read = m_vk->recordDownload(cb, m_out);
        }) || !read) return net;
    return m_vk->readbackImage(m_out);
}

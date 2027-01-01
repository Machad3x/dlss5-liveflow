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
    for (VkTexture *t : {&m_full, &m_fullPrev, &m_prev, &m_cur, &m_jit, &m_mv, &m_net, &m_out, &m_hud}) m_vk->destroyTexture(*t);
    m_vk->destroyHostBuffer(m_imageBack);
}

bool FrameAssist::init(VkCompute &vk) {
    m_vk = &vk;
    return m_est.init(vk);
}

bool FrameAssist::prepare(const QImage &capture, QSize net, std::optional<QPointF> jitter, bool reset, QImage &toNet, QByteArray &mvec, const GpuFrame &onCard) {
    mvec.clear();
    if (net != m_cur.size) reset = true;
    std::swap(m_prev, m_cur); // the last frame becomes prev
    std::swap(m_fullPrev, m_full);
    m_hasPrev = m_hasCur; m_hasCur = false;
    const bool havePrev = m_hasPrev && !reset;
    auto ensure = [this](VkTexture &t, QSize s, VkFormat f) {
        if (t.size == s && t.format == f) return true;
        m_vk->destroyTexture(t);
        return m_vk->createTexture(t, s, f);
    };
    if (!(onCard ? ensure(m_full, onCard->size, VK_FORMAT_R8G8B8A8_UNORM) : m_vk->stageUpload(capture, m_full)) || !ensure(m_cur, net, VK_FORMAT_R8G8B8A8_UNORM)) return false;
    if (jitter && !ensure(m_jit, net, VK_FORMAT_R8G8B8A8_UNORM)) return false;
    const bool estimate = havePrev && m_prev.size == net;
    if (estimate && (!ensure(m_mv, net, VK_FORMAT_R16G16_SFLOAT) || !m_est.resize(net))) return false;
    const bool readImage = jitter || onCard || net != capture.size();
    bool readMv = false, readImg = false;
    if (!m_vk->runOnce([&](VkCommandBuffer cb) {
            if (onCard) m_vk->recordFromDmaBuf(cb, *onCard, m_full);
            else m_vk->recordUpload(cb, m_full);
            m_vk->downscale(cb, m_full, m_cur, jitter ? &m_jit : nullptr, jitter.value_or(QPointF()));
            if (estimate) { m_est.run(cb, m_prev, m_cur, m_mv); readMv = m_vk->recordDownload(cb, m_mv); }
            if (readImage) readImg = m_vk->recordDownload(cb, jitter ? m_jit : m_cur, &m_imageBack);
        }) || (readImage && !readImg))
        return false;
    m_hasCur = true;
    if (readMv) mvec = m_vk->readback(m_mv);
    toNet = readImage ? m_vk->readbackImage(jitter ? m_jit : m_cur, &m_imageBack) : capture;
    return true;
}

const VkTexture *FrameAssist::gainBase(QSize net, float g, bool oneBefore) const {
    if (!(oneBefore ? m_hasPrev : m_hasCur) || g <= 1.0f) return nullptr;
    const VkTexture &small = oneBefore ? m_prev : m_cur, &full = oneBefore ? m_fullPrev : m_full;
    // with DLSS SR the output is full-size: small is the network's input, so amplify against the capture
    const VkTexture &base = net == small.size ? small : full;
    return base.size == net ? &base : nullptr;
}

GpuFrame FrameAssist::gainOnGpu(const QImage &net, float g, bool oneBefore) {
    GpuFrame out = m_vk->frame(net.size());
    if (!out) return {};
    const VkTexture *base = gainBase(net.size(), g, oneBefore);
    if (!base) return m_vk->upload(net, *out) ? out : GpuFrame();
    if (!m_vk->stageUpload(net, m_net)) return {};
    return m_vk->runOnce([&](VkCommandBuffer cb) {
        m_vk->recordUpload(cb, m_net);
        m_vk->applyGain(cb, *base, m_net, *out, qBound(1.0f, g, 3.0f));
    }) ? out : GpuFrame();
}

GpuFrame FrameAssist::gainOnGpu(const GpuFrame &net, float g, bool oneBefore) {
    const VkTexture *base = gainBase(net->size, g, oneBefore);
    const GpuFrame out = base ? m_vk->frame(net->size) : nullptr;
    return out && m_vk->runOnce([&](VkCommandBuffer cb) { m_vk->applyGain(cb, *base, *net, *out, qBound(1.0f, g, 3.0f)); }) ? out : net;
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

QImage FrameAssist::gain(const QImage &net, float g, bool oneBefore) {
    const VkTexture *base = gainBase(net.size(), g, oneBefore);
    if (!base) return net;
    if (!m_vk->stageUpload(net, m_net)) return net;
    if (m_out.size != net.size()) {
        m_vk->destroyTexture(m_out);
        if (!m_vk->createTexture(m_out, net.size(), VK_FORMAT_R8G8B8A8_UNORM)) return net;
    }
    bool read = false; // one submit for the upload, the gain and the readback
    if (!m_vk->runOnce([&](VkCommandBuffer cb) {
            m_vk->recordUpload(cb, m_net);
            m_vk->applyGain(cb, *base, m_net, m_out, qBound(1.0f, g, 3.0f));
            read = m_vk->recordDownload(cb, m_out);
        }) || !read) return net;
    return m_vk->readbackImage(m_out);
}

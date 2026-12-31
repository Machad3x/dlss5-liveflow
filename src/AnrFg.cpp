#include "AnrDevice.h"
#include "AnrFg.h"
#include "FlowEstimator.h"
#include <QCoreApplication>
#include <cstdio>
#include <cstring>
#include <iterator>

// ANR's own choice first. On an RTX 3080 Ti (driver 620.85) 0.2.1 loads that one and then cannot run it ("the program has
// no phase 0.5"), so the more compatible ones follow.
static constexpr const char *kPaths[] = {nullptr, "packed", "portable"};

struct AnrFg::Impl {
    int path = 0; // in kPaths
    std::shared_ptr<AnrDevice> dev;
    unsigned maxGenerated = 1;
    anr::Handle feature = nullptr;
    QSize size, refused;
    AnrDevice::Image back, depth, mv, out;
    AnrDevice::Buffer host;             // frame | motion in, frame out, where memory cannot be shared
    AnrDevice::Shared in, inMv, result; // the same on the card
    bool share = false, primed = false; // primed: ANR has seen a frame since the last reset
    quint64 frameId = 0;
    // on the app's device: the frame before, and the motion between the two
    FlowEstimator est;
    bool motion = false;
    GpuFrame prev;
    VkTexture prevUp, curUp, flow;

    VkDeviceSize bytes() const { return VkDeviceSize(size.width()) * size.height() * 4; }
    void drop() {
        if (feature) dev->api().destroyFeature(dev->context(), feature);
        feature = nullptr;
        for (auto *i : {&back, &depth, &mv, &out}) dev->destroy(*i);
        dev->destroy(host);
        for (auto *s : {&in, &inMv, &result}) dev->destroy(*s);
        size = {}; primed = false; prev.reset();
    }
    bool resize(QSize s) {
        drop();
        size = s;
        if (!dev->createImage(back, s, VK_FORMAT_R8G8B8A8_UNORM) || !dev->createImage(depth, s, VK_FORMAT_R32_SFLOAT) ||
            !dev->createImage(mv, s, VK_FORMAT_R16G16_SFLOAT) || !dev->createImage(out, s, VK_FORMAT_R8G8B8A8_UNORM) ||
            !dev->createHostBuffer(host, 2 * bytes()) || !dev->run([&](VkCommandBuffer cb) { dev->clear(cb, depth, 1); dev->clear(cb, mv, 0); }))
            return false;
        anr::CreateDesc c;
        c.feature = anr::FeatureFg;
        c.render = c.output = {uint32_t(s.width()), uint32_t(s.height())};
        c.flags = anr::FlagMvLowRes;
        c.fgFormat = VK_FORMAT_R8G8B8A8_UNORM, c.fgTransfer = anr::kTransferSrgb, c.fgMaxGenerated = maxGenerated;
        const QByteArray forced = qgetenv("LF_ANR_FG_PATH"); // to compare them
        c.executionPath = forced.isEmpty() ? kPaths[path] : forced.constData();
        if (dev->api().createFeature(dev->context(), &c, &feature) != 0 || !feature) {
            std::fprintf(stderr, "ANR FG: %s\n", qPrintable(dev->lastError()));
            feature = nullptr;
            return false;
        }
        share = share && dev->createShared(in, bytes()) && dev->createShared(inMv, bytes()) && dev->createShared(result, bytes());
        if (motion && (!est.resize(s) || (flow.size != s && !dev->app()->createTexture(flow, s, VK_FORMAT_R16G16_SFLOAT)))) return false;
        return true;
    }
    // Ready for frames of this size. One it cannot do is tried once: every try goes through all of ANR's paths.
    bool fits(QSize s) {
        if (s == size) return true;
        if (s == refused) return false;
        refused = {};
        if (resize(s)) return true;
        drop();
        refused = s;
        return false;
    }
    // A frame failed: the next one tries the next path, and after the last this size is given up.
    void failed() {
        const QSize s = size;
        drop();
        if (path + 1 < int(std::size(kPaths)) && !qEnvironmentVariableIsSet("LF_ANR_FG_PATH")) {
            path++;
            std::fprintf(stderr, "ANR FG: trying the %s path\n", kPaths[path]);
        } else refused = s;
    }
    // Generated frame i of count, read back into the host or the shared buffer. The first one also takes the new frame in;
    // after a reset it is only that.
    bool evaluate(int i, int count, bool first, bool shared, bool haveMv) {
        int r = -1;
        const bool ok = dev->run([&](VkCommandBuffer cb) {
            if (i == 1) {
                if (shared) {
                    dev->fromApp(cb, in);
                    if (haveMv) dev->fromApp(cb, inMv);
                }
                dev->copy(cb, shared ? in.own.buffer : host.buffer, back);
                if (haveMv) dev->copy(cb, shared ? inMv.own.buffer : host.buffer, mv, shared ? 0 : bytes());
                else dev->clear(cb, mv, 0);
            }
            dev->barrier(cb);
            anr::FgEval e;
            e.backbuffer = AnrDevice::resource(back), e.depth = AnrDevice::resource(depth), e.motion = AnrDevice::resource(mv);
            e.interpolated = AnrDevice::resource(out);
            e.count = uint32_t(count), e.index = uint32_t(i), e.frameId = frameId, e.reset = first, e.transfer = anr::kTransferSrgb;
            r = dev->api().evaluateFg(dev->context(), feature, cb, &e);
            dev->barrier(cb);
            if (first) return;
            dev->copy(cb, out, shared ? result.own.buffer : host.buffer);
            if (shared) dev->toApp(cb, result);
            else dev->barrier(cb);
        });
        if (r != 0) std::fprintf(stderr, "ANR FG: %s\n", qPrintable(dev->lastError()));
        return ok && r == 0;
    }
};

AnrFg::AnrFg(std::shared_ptr<AnrDevice> dev) : d(std::make_unique<Impl>()) { d->dev = std::move(dev); }

AnrFg::~AnrFg() {
    d->drop();
    if (VkCompute *app = d->dev->app()) for (VkTexture *t : {&d->prevUp, &d->curUp, &d->flow}) app->destroyTexture(*t);
}

bool AnrFg::init(QString *why) {
    const anr::Caps c = d->dev->caps(anr::FeatureFg);
    if (!c.supported) {
        if (why) *why = c.reason[0] ? QString::fromUtf8(c.reason) : QCoreApplication::translate("Anr", "ANR does not support this graphics card or driver.");
        return false;
    }
    d->maxGenerated = qBound(1u, c.maxGenerated, 5u);
    d->share = d->dev->sharing();
    // without motion ANR only blends the two frames, far worse than FLOW MFG
    d->motion = d->dev->app() && d->est.init(*d->dev->app());
    if (!d->motion && why) *why = QCoreApplication::translate("Anr", "The motion estimate did not start.");
    return d->motion;
}

int AnrFg::maxMultiplier() const { return int(d->maxGenerated) + 1; }
QString AnrFg::problem() const {
    if (d->refused.isEmpty()) return {};
    return d->refused.width() < 640 || d->refused.height() < 360 // ANR 0.2.1's smallest frame
        ? QCoreApplication::translate("Anr", "ANR Frame Generation needs an image of at least 640x360.")
        : QCoreApplication::translate("Anr", "ANR Frame Generation did not start at this size.");
}
bool AnrFg::onGpu() const { return d->share; }

QList<QImage> AnrFg::generate(const QImage &real, int count, double interval, bool reset) {
    if (count < 1) { d->primed = false; return {}; } // this frame is skipped: the next one starts the history over
    const QImage cur = real.format() == QImage::Format_RGBA8888 ? real : real.convertToFormat(QImage::Format_RGBA8888);
    if (!d->fits(cur.size())) return {};
    count = qMin(count, int(d->maxGenerated));
    const bool first = reset || !d->primed;
    ++d->frameId;
    const qsizetype line = qsizetype(cur.width()) * 4;
    auto *host = static_cast<uchar *>(d->host.ptr);
    bool haveMv = false;
    if (d->motion) {
        VkCompute *app = d->dev->app();
        std::swap(d->prevUp, d->curUp);
        if (!app->upload(cur, d->curUp)) return {};
        if (!first && d->prevUp.size == cur.size()) {
            d->est.setInterval(interval);
            haveMv = app->runOnce([&](VkCommandBuffer cb) { d->est.run(cb, d->prevUp, d->curUp, d->flow); });
            const QByteArray mv = haveMv ? app->downloadRaw(d->flow) : QByteArray();
            if ((haveMv = VkDeviceSize(mv.size()) == d->bytes())) std::memcpy(host + d->bytes(), mv.constData(), size_t(mv.size()));
        }
    }
    for (int y = 0; y < cur.height(); y++) std::memcpy(host + y * line, cur.constScanLine(y), size_t(line));
    QList<QImage> frames;
    for (int i = 1; i <= (first ? 1 : count); i++) {
        if (!d->evaluate(i, count, first, false, haveMv)) { d->failed(); return {}; }
        if (first) continue;
        QImage f(cur.size(), QImage::Format_RGBA8888);
        for (int y = 0; y < cur.height(); y++) std::memcpy(f.scanLine(y), host + y * line, size_t(line));
        frames << f;
    }
    d->primed = true;
    return frames;
}

QList<GpuFrame> AnrFg::generateOnGpu(const GpuFrame &real, int count, double interval, bool reset) {
    if (!real) return {};
    if (count < 1) { d->primed = false; return {}; }
    if (!d->fits(real->size)) return {};
    if (!d->share) return {}; // no memory for it: from the next frame on, through the host
    count = qMin(count, int(d->maxGenerated));
    const bool first = reset || !d->primed || !d->prev;
    ++d->frameId;
    VkCompute *app = d->dev->app();
    const bool haveMv = d->motion && !first;
    d->est.setInterval(interval);
    if (!app->runOnce([&](VkCommandBuffer cb) {
            if (haveMv) { d->est.run(cb, *d->prev, *real, d->flow); app->recordToShared(cb, d->flow, d->inMv.app); }
            app->recordToShared(cb, *real, d->in.app);
        })) return {};
    d->prev = real;
    QList<GpuFrame> frames;
    for (int i = 1; i <= (first ? 1 : count); i++) {
        if (!d->evaluate(i, count, first, true, haveMv)) { d->failed(); return {}; }
        if (first) continue;
        const GpuFrame f = app->frame(d->size);
        if (!f || !app->runOnce([&](VkCommandBuffer cb) { app->recordFromShared(cb, d->result.app, *f); })) return {};
        frames << f;
    }
    d->primed = true;
    return frames;
}

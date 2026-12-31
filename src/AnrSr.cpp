#include "AnrDevice.h"
#include "AnrSr.h"
#include <QCoreApplication>
#include <cstdio>
#include <cstring>

struct AnrSr::Impl {
    std::shared_ptr<AnrDevice> dev;
    anr::Handle feature = nullptr;
    QSize in, out, refused;
    AnrDevice::Image color, depth, mv, result;
    AnrDevice::Buffer up, down; // colour | motion; the result, where memory cannot be shared
    AnrDevice::Shared shared;
    bool share = false;

    void drop() {
        if (feature) dev->api().destroyFeature(dev->context(), feature);
        feature = nullptr;
        for (auto *i : {&color, &depth, &mv, &result}) dev->destroy(*i);
        dev->destroy(up); dev->destroy(down); dev->destroy(shared);
        in = out = {};
    }
    bool resize(QSize small, QSize full) {
        drop();
        in = small, out = full;
        const VkDeviceSize plane = VkDeviceSize(small.width()) * small.height() * 4, whole = VkDeviceSize(full.width()) * full.height() * 4;
        if (!dev->createImage(color, small, VK_FORMAT_R8G8B8A8_UNORM) || !dev->createImage(depth, small, VK_FORMAT_R32_SFLOAT) ||
            !dev->createImage(mv, small, VK_FORMAT_R16G16_SFLOAT) || !dev->createImage(result, full, VK_FORMAT_R8G8B8A8_UNORM) ||
            !dev->createHostBuffer(up, 2 * plane) || !dev->run([&](VkCommandBuffer cb) { dev->clear(cb, depth, 1); }))
            return false;
        share = share && dev->createShared(shared, whole);
        anr::CreateDesc c;
        c.feature = anr::FeatureSr;
        c.render = {uint32_t(small.width()), uint32_t(small.height())}, c.output = {uint32_t(full.width()), uint32_t(full.height())};
        c.flags = anr::FlagMvLowRes;
        if (dev->api().createFeature(dev->context(), &c, &feature) == 0 && feature) return true;
        std::fprintf(stderr, "ANR SR: %s\n", qPrintable(dev->lastError()));
        feature = nullptr;
        return false;
    }
};

AnrSr::AnrSr(std::shared_ptr<AnrDevice> dev) : d(std::make_unique<Impl>()) { d->dev = std::move(dev); }
AnrSr::~AnrSr() {
    const QMutexLocker lock(&AnrDevice::mutex());
    d->drop();
}
bool AnrSr::onGpu() const { return d->share; }

bool AnrSr::init(QString *why) {
    const QMutexLocker lock(&AnrDevice::mutex());
    const anr::Caps c = d->dev->caps(anr::FeatureSr);
    if (!c.supported) {
        if (why) *why = c.reason[0] ? QString::fromUtf8(c.reason) : QCoreApplication::translate("Anr", "ANR does not support this graphics card or driver.");
        return false;
    }
    d->share = d->dev->sharing();
    return true;
}

bool AnrSr::prepare(QSize small, QSize size) {
    const QMutexLocker lock(&AnrDevice::mutex());
    return d->resize(small, size);
}

bool AnrSr::upscale(const QImage &smallIn, const QByteArray &motion, QPointF jitter, bool reset, QSize size, GpuFrame *frame, QImage *image) {
    const QMutexLocker lock(&AnrDevice::mutex());
    const QImage small = smallIn.format() == QImage::Format_RGBA8888 ? smallIn : smallIn.convertToFormat(QImage::Format_RGBA8888);
    if (small.size() != d->in || size != d->out) {
        if (d->refused != size && !d->resize(small.size(), size)) { d->drop(); d->refused = size; }
        if (d->refused == size) { // ANR 0.2.1 has a smallest size too; a window that small is only stretched
            if (size.width() >= 640 && size.height() >= 360) return false;
            *image = small.scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            return true;
        }
        d->refused = {};
        reset = true;
    }
    const size_t line = size_t(small.width()) * 4, plane = line * size_t(small.height());
    auto *up = static_cast<uchar *>(d->up.ptr);
    for (int y = 0; y < small.height(); y++) std::memcpy(up + size_t(y) * line, small.constScanLine(y), line);
    if (size_t(motion.size()) == plane) std::memcpy(up + plane, motion.constData(), plane); else std::memset(up + plane, 0, plane);
    AnrDevice &dev = *d->dev;
    const bool shared = d->share && frame;
    if (!shared && !d->down.buffer && !dev.createHostBuffer(d->down, VkDeviceSize(size.width()) * size.height() * 4)) return false;
    int r = -1;
    const bool ok = dev.run([&](VkCommandBuffer cb) {
        dev.copy(cb, d->up.buffer, d->color);
        dev.copy(cb, d->up.buffer, d->mv, plane);
        dev.barrier(cb);
        anr::SrEval e;
        e.color = AnrDevice::resource(d->color), e.depth = AnrDevice::resource(d->depth);
        e.motion = AnrDevice::resource(d->mv), e.output = AnrDevice::resource(d->result);
        e.jitter = {float(-jitter.x()), float(-jitter.y())}; // NGX's sign, as in worker/ngx_sr.c
        e.reset = reset;
        r = dev.api().evaluateSr(dev.context(), d->feature, cb, &e);
        dev.barrier(cb);
        dev.copy(cb, d->result, shared ? d->shared.own.buffer : d->down.buffer);
        if (shared) dev.toApp(cb, d->shared); else dev.barrier(cb);
    });
    if (!ok || r != 0) { std::fprintf(stderr, "ANR SR: %s\n", qPrintable(dev.lastError())); return false; }
    if (shared) {
        VkCompute *app = dev.app();
        *frame = app->frame(size);
        return *frame && app->runOnce([&](VkCommandBuffer cb) { app->recordFromShared(cb, d->shared.app, **frame); });
    }
    *image = QImage(size, QImage::Format_RGBA8888);
    for (int y = 0; y < size.height(); y++)
        std::memcpy(image->scanLine(y), static_cast<const uchar *>(d->down.ptr) + qsizetype(y) * size.width() * 4, size_t(size.width()) * 4);
    return true;
}

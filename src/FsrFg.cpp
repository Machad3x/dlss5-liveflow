#include "FsrFg.h"
#include "FlowEstimator.h"
#include "FsrSynth.h"
#include <QCoreApplication>

struct FsrFg::Impl {
    VkCompute *vk = nullptr;
    FlowEstimator est;
    VkTexture prev, cur, mv;
    bool have = false;
    FsrSynth synth;
};

FsrFg::FsrFg() : d(std::make_unique<Impl>()) {}

FsrFg::~FsrFg() {
    if (!d->vk) return;
    d->vk->df()->vkDeviceWaitIdle(d->vk->device());
    for (VkTexture *t : {&d->prev, &d->cur, &d->mv}) d->vk->destroyTexture(*t);
}

bool FsrFg::init(VkCompute &vk, QString *why) {
    d->vk = &vk;
    if (!d->est.init(vk)) {
        if (why) *why = QCoreApplication::translate("FsrFg", "The motion estimate could not start.");
        return false;
    }
    return d->synth.init(why);
}

QList<QImage> FsrFg::generate(const QImage &real, int count, double interval, bool reset) {
    if (real.size() != d->cur.size) reset = true;
    std::swap(d->prev, d->cur);
    const bool pair = d->have && !reset;
    d->have = d->vk->upload(real, d->cur);
    if (!d->have) return {};
    QByteArray mv; // current -> previous, pixels, RG16F; none (zero) for the first frame
    if (pair && d->prev.size == real.size()) {
        if (d->mv.size != real.size() && !d->vk->createTexture(d->mv, real.size(), VK_FORMAT_R16G16_SFLOAT)) return {};
        if (!d->est.resize(real.size())) return {};
        d->est.setInterval(interval);
        if (!d->vk->runOnce([&](VkCommandBuffer cb) { d->est.run(cb, d->prev, d->cur, d->mv); })) return {};
        mv = d->vk->downloadRaw(d->mv);
    }
    const QImage mid = d->synth.interpolate(real, mv, !pair, interval * 1000.0);
    if (!pair || mid.isNull() || count != 1) return {};
    return {mid};
}

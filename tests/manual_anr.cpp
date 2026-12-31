// Manual check of ANR alone, with no window and no network: Super Resolution rebuilds a moving scene from jittered small
// frames, and Frame Generation's frames are compared with the true midpoint and with the previous real frame.
// Usage: manual_anr <SDK's bin folder> [out folder] [width height] [scale %] [frames to time] [multiplier to time]   (LF_ANY_GPU=1: any Vulkan device)
#include "AnrDevice.h"
#include "AnrFg.h"
#include "AnrSr.h"
#include "FrameAssist.h"
#include "LiveFlow.h"
#include <algorithm>
#include <vector>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QPainter>
#include <QRandomGenerator>
#include <cmath>
#include <cstdio>

static QImage scene(QSize s, double t) {
    static QImage tex;
    if (tex.isNull()) {
        QRandomGenerator rng(11);
        QImage small(320, 180, QImage::Format_RGBA8888);
        for (int y = 0; y < 180; y++) for (int x = 0; x < 320; x++) { const int v = int(rng.bounded(200)); small.setPixelColor(x, y, QColor(v, 220 - v, (v * 3) & 255)); }
        tex = small.scaled(s * 1.5, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_RGBA8888);
    }
    QImage img(s, QImage::Format_RGBA8888);
    QPainter p(&img);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    p.drawImage(QPointF(-s.width() * 0.3 + 3 * t, -s.height() * 0.2), tex);
    p.setBrush(QColor(250, 210, 40));
    p.drawEllipse(QPointF(s.width() * 0.8 - 8 * t, s.height() * 0.5), s.height() * 0.13, s.height() * 0.13);
    p.fillRect(QRect(20, s.height() - 50, 200, 34), QColor(10, 10, 14)); // a HUD
    p.setPen(Qt::white); p.drawText(QRect(20, s.height() - 50, 200, 34), Qt::AlignCenter, "HP 100  AMMO 30");
    return img;
}
static double psnr(const QImage &a, const QImage &b) {
    double se = 0;
    for (int y = 0; y < a.height(); y++)
        for (int x = 0; x < a.width() * 4; x++) if (x % 4 != 3) { const double d = a.constScanLine(y)[x] - b.constScanLine(y)[x]; se += d * d; }
    return 10 * std::log10(255.0 * 255.0 / qMax(se / (3.0 * a.width() * a.height()), 1e-3));
}

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    if (argc < 2) { std::puts("usage: manual_anr <SDK's bin folder> [out folder] [width height] [scale %] [frames to time] [multiplier to time]"); return 2; }
    const QString save = argc > 2 ? argv[2] : "";
    const QSize size(argc > 4 ? atoi(argv[3]) : 1280, argc > 4 ? atoi(argv[4]) : 720);
    const int scale = argc > 5 ? atoi(argv[5]) : 67;
    const int timed = argc > 6 ? atoi(argv[6]) : 60, mult = argc > 7 ? atoi(argv[7]) : 2;
    VkCompute vk; QString why;
    if (!vk.init(&why)) { std::printf("ANR FAIL %s\n", qPrintable(why)); return 3; }
    QElapsedTimer t; t.start();
    auto dev = AnrDevice::open(argv[1], &vk, &why);
    if (!dev) { std::printf("ANR FAIL %s\n", qPrintable(why)); return 3; }
    for (auto f : {anr::FeatureSr, anr::FeatureFg}) {
        const anr::Caps c = dev->caps(f);
        std::printf("%s: supported %u, path %s, up to %u generated, scale %.4f-%.2f %s\n", f == anr::FeatureSr ? "SR" : "FG", c.supported, c.path, c.maxGenerated, c.minScale, c.maxScale, c.reason);
    }
    std::printf("open %.0f ms, frames %s\n", t.nsecsElapsed() / 1e6, dev->sharing() ? "stay on the card" : "through the host");
    std::fflush(stdout);
    bool ok = true;

    AnrSr sr(dev);
    if (!sr.init(&why)) { std::printf("SR FAIL %s\n", qPrintable(why)); ok = false; }
    else {
        FrameAssist assist; if (!assist.init(vk)) return 4;
        const QSize small = netInputSize(size, scale, size);
        double up = 0, plain = 0, ms = 0; int n = 0;
        for (int k = 0; k < 12; k++) {
            const QImage full = scene(size, k);
            const QPointF j = haltonJitter(k % jitterPhases(scale));
            QImage in; QByteArray mv;
            if (!assist.prepare(full, small, j, k == 0, in, mv)) return 4;
            GpuFrame f; QImage out;
            t.restart();
            if (!sr.upscale(in, mv, j, k == 0, size, &f, &out)) { std::printf("SR FAIL frame %d\n", k); ok = false; break; }
            const double took = t.nsecsElapsed() / 1e6;
            if (f) out = vk.download(*f);
            if (k < 6) continue;
            const QImage stretched = full.scaled(small, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).scaled(size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_RGBA8888);
            up += psnr(out, full); plain += psnr(stretched, full); ms += took; n++;
            if (k == 11 && !save.isEmpty()) { out.save(save + "/sr.png"); full.save(save + "/truth.png"); stretched.save(save + "/stretched.png"); }
        }
        if (n) std::printf("SR %dx%d -> %dx%d: %.2f ms, PSNR %.2f dB (stretched %.2f)\n", small.width(), small.height(), size.width(), size.height(), ms / n, up / n, plain / n);
        ok = ok && n && up > plain;
    }
    std::fflush(stdout);
    for (const bool gpu : {false, true}) {
        AnrFg fg(dev);
        if (!fg.init(&why)) { std::printf("FG FAIL %s\n", qPrintable(why)); ok = false; break; }
        if (gpu && !fg.onGpu()) continue;
        double mid = 0, hold = 0, ms = 0; int n = 0;
        for (int k = 0; k < 7; k++) {
            const QImage cur = scene(size, 2 * k);
            GpuFrame in = gpu ? vk.frame(size) : GpuFrame();
            if (gpu && !vk.upload(cur, *in)) return 4;
            t.restart();
            QList<QImage> out;
            QList<GpuFrame> made;
            if (gpu) made = fg.generateOnGpu(in, 1, 1.0 / 30, k == 0); else out = fg.generate(cur, 1, 1.0 / 30, k == 0);
            const double took = t.nsecsElapsed() / 1e6;
            if (k < 3) std::printf("FG frame %d: %.0f ms\n", k, took); // creating it and building its pipelines
            for (const GpuFrame &f : made) out << vk.download(*f);
            if (k == 0) continue;
            if (out.isEmpty()) { std::printf("FG FAIL frame %d\n", k); ok = false; break; }
            if (k < 3) continue;
            const QImage truth = scene(size, 2 * k - 1);
            mid += psnr(out[0], truth); hold += psnr(scene(size, 2 * k - 2), truth); ms += took; n++;
            if (k == 6 && !save.isEmpty()) { out[0].save(save + (gpu ? "/fg-gpu.png" : "/fg.png")); truth.save(save + "/fg-truth.png"); }
        }
        // the median of many: right after a pause the card's clock is still low
        std::vector<double> took;
        const QImage a = scene(size, 0), b = scene(size, 2);
        GpuFrame ga = gpu ? vk.frame(size) : GpuFrame(), gb = gpu ? vk.frame(size) : GpuFrame();
        if (gpu && (!vk.upload(a, *ga) || !vk.upload(b, *gb))) return 4;
        for (int k = 0; n && k < timed; k++) {
            t.restart();
            if (gpu) fg.generateOnGpu(k % 2 ? gb : ga, mult - 1, 1.0 / 30, false); else fg.generate(k % 2 ? b : a, mult - 1, 1.0 / 30, false);
            took.push_back(t.nsecsElapsed() / 1e6);
            if (k == 0) std::printf("FG x%d first: %.0f ms\n", mult, took[0]);
        }
        std::sort(took.begin(), took.end());
        if (!took.empty()) std::printf("FG x%d %s: median %.2f ms of %zu (10%% under %.2f, 90%% under %.2f)\n", mult, gpu ? "on the card" : "through the host",
                                       took[took.size() / 2], took.size(), took[took.size() / 10], took[took.size() * 9 / 10]);
        if (n) std::printf("FG x2 %s: %.2f ms, PSNR to the midpoint %.2f dB (the previous frame %.2f)\n", gpu ? "on the card" : "through the host", ms / n, mid / n, hold / n);
        ok = ok && n && mid / n > hold / n + 3;
        std::fflush(stdout);
    }
    std::puts(ok ? "ANR OK" : "ANR FAIL");
    return ok ? 0 : 5;
}

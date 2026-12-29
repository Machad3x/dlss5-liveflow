// Manual check of DLSS FG alone, with no window and no network: a disc moves over a textured background, and each
// generated frame is compared with the true midpoint and with the previous real frame. Args: <folder with
// libnvidia-ngx-dlssg.so.*> [out.png] [width height] [frames]. On RTX 20/30 and on NVK it restarts itself with dlssg-open.
#include "DlssFg.h"
#include "DlssgOpen.h"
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
        QImage small(160, 90, QImage::Format_RGBA8888);
        for (int y = 0; y < 90; y++) for (int x = 0; x < 160; x++) { const int v = int(rng.bounded(200)); small.setPixelColor(x, y, QColor(v, 220 - v, (v * 3) & 255)); }
        tex = small.scaled(s * 1.5, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_RGBA8888);
    }
    QImage img(s, QImage::Format_RGBA8888);
    QPainter p(&img);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    p.drawImage(QPointF(-s.width() * 0.3 + 5 * t, -s.height() * 0.2), tex);
    p.setBrush(QColor(250, 210, 40));
    p.drawEllipse(QPointF(s.width() * 0.8 - 14 * t, s.height() * 0.5), s.height() * 0.13, s.height() * 0.13);
    return img;
}
static double psnr(const QImage &a, const QImage &b) {
    double se = 0;
    for (int y = 0; y < a.height(); y++)
        for (int x = 0; x < a.width() * 4; x++) if (x % 4 != 3) { const double d = a.constScanLine(y)[x] - b.constScanLine(y)[x]; se += d * d; }
    return 10 * std::log10(255.0 * 255.0 / qMax(se / (3.0 * a.width() * a.height()), 1e-3));
}

int main(int argc, char **argv) {
    QCoreApplication::setApplicationName("dlss5-liveflow"); // the cache folder, also before the restart
    if (dlssgOpenNeeded()) { QStringList a; for (int i = 0; i < argc; i++) a << QString::fromLocal8Bit(argv[i]); dlssgOpenRelaunch(a); }
    QGuiApplication app(argc, argv);
    if (argc < 2) { std::printf("usage: manual_dlssfg <dlssg folder> [out.png] [width height] [frames]\n"); return 2; }
    const QSize size(argc > 4 ? atoi(argv[3]) : 1280, argc > 4 ? atoi(argv[4]) : 720);
    const int frames = argc > 5 ? atoi(argv[5]) : 8;
    DlssFg fg;
    QString why;
    if (!fg.init(argv[1], &why)) { std::printf("DLSSFG FAIL init: %s\n", qPrintable(why)); return 3; }
    std::printf("init ok, max x%d, dlssg-open %d\n", fg.maxMultiplier(), int(dlssgOpenActive()));
    std::fflush(stdout);
    double mid = 0, hold = 0, ms = 0;
    int n = 0;
    QImage last;
    for (int k = 0; k < frames; k++) {
        const QImage cur = scene(size, 2 * k), prev = scene(size, 2 * k - 2);
        QElapsedTimer t; t.start();
        const QList<QImage> out = fg.generate(cur, 1, 1.0 / 30, k == 0);
        const double took = t.nsecsElapsed() / 1e6;
        if (k == 0) continue; // it only takes the first frame in
        if (out.isEmpty()) { std::printf("DLSSFG FAIL generate, frame %d\n", k); return 4; }
        const QImage truth = scene(size, 2 * k - 1);
        std::printf("frame %d: %.2f ms, PSNR to the midpoint %.2f dB (the previous frame scores %.2f)\n", k, took, psnr(out[0], truth), psnr(prev, truth));
        std::fflush(stdout);
        if (k >= 3) mid += psnr(out[0], truth), hold += psnr(prev, truth), ms += took, n++;
        last = out[0];
    }
    if (argc > 2 && !last.isNull()) last.save(argv[2]);
    if (!n) return 5;
    const bool ok = mid / n > hold / n + 3; // a copy of a real frame or garbage does not pass
    std::printf("DLSSFG %s ms=%.2f midpoint=%.2f previous=%.2f\n", ok ? "OK" : "FAIL quality", ms / n, mid / n, hold / n);
    return ok ? 0 : 6;
}

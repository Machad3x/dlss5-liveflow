// Frame generation quality against ground truth. For frames f[i-2], f[i], f[i+2] the generated midpoint
// is compared with the real f[i+1], over a continuous run: PSNR over the frame, over the moving edges (where trails show) and,
// for the synthetic scene, over a fixed HUD. Args: [dirs of f*.png from a 60 FPS clip]
// LF_EVAL_SAVE=<dir> also writes each generated frame there.
#include "FrameGen.h"
#include "FrameAssist.h"
#include "FrameSynth.h"
#include <QDir>
#include <functional>
#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <cmath>
#include <cstdio>

static double psnr(const QImage &a, const QImage &b, const QImage *mask = nullptr) {
    double se = 0; qint64 n = 0;
    for (int y = 0; y < a.height(); y++) {
        const uchar *p = a.constScanLine(y), *q = b.constScanLine(y);
        for (int x = 0; x < a.width(); x++) {
            if (mask && !mask->constScanLine(y)[x * 4]) continue;
            for (int c = 0; c < 3; c++) { const double d = p[x * 4 + c] - q[x * 4 + c]; se += d * d; }
            n += 3;
        }
    }
    return n ? 10 * std::log10(255.0 * 255.0 / qMax(se / n, 1e-3)) : 0;
}
// where the two real frames differ a lot: moving edges and occlusions (dilated by 2)
static QImage motionMask(const QImage &a, const QImage &b) {
    QImage m(a.size(), QImage::Format_RGBA8888); m.fill(0);
    for (int y = 2; y < a.height() - 2; y++)
        for (int x = 2; x < a.width() - 2; x++) {
            const uchar *p = a.constScanLine(y) + x * 4, *q = b.constScanLine(y) + x * 4;
            if (qAbs(p[0] - q[0]) + qAbs(p[1] - q[1]) + qAbs(p[2] - q[2]) > 60)
                for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) m.scanLine(y + dy)[(x + dx) * 4] = 255;
        }
    return m;
}
// textured background panning right, a textured disc moving left across it, a fixed HUD bar
static QImage scene(double t, QRect *hud = nullptr) {
    static QImage tex, disc;
    if (tex.isNull()) {
        QRandomGenerator rng(11);
        QImage s(160, 90, QImage::Format_RGBA8888), d(16, 16, QImage::Format_RGBA8888);
        for (int y = 0; y < 90; y++) for (int x = 0; x < 160; x++) { int v = int(rng.bounded(200)); s.setPixelColor(x, y, QColor(v, 220 - v, (v * 3) & 255)); }
        for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { int v = int(rng.bounded(256)); d.setPixelColor(x, y, QColor(255 - v / 3, v, 40)); }
        tex = s.scaled(1280, 720, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        disc = d.scaled(96, 96, Qt::IgnoreAspectRatio, Qt::FastTransformation);
    }
    QImage img(640, 360, QImage::Format_RGBA8888);
    QPainter p(&img); p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawImage(QPointF(-200 + 5 * t, -100), tex);
    QPainterPath circle; circle.addEllipse(QPointF(420 - 14 * t, 180), 48, 48);
    p.setClipPath(circle); p.drawImage(QPointF(420 - 14 * t - 48, 132), disc); p.setClipping(false);
    const QRect h(20, 300, 220, 40);
    p.fillRect(h, QColor(10, 10, 14)); p.setPen(Qt::white); p.setFont(QFont("Sans", 16, QFont::Bold)); p.drawText(h, Qt::AlignCenter, "HP 100  AMMO 30");
    if (hud) *hud = h;
    return img;
}
struct Result { double all = 0, edges = 0, hud = 0; int n = 0; };
// A continuous run, as live: frame(0), frame(2), frame(4)... go in; each midpoint is compared with frame(odd).
// The first two pairs warm up the history and are not scored.
// a generator: (previous real, current real, first frame of a run) -> the midpoint, or null
using Gen = std::function<QImage(const QImage &, const QImage &, bool)>;
template <class F> static Result run(const Gen &gen, int count, F frame, QRect hud) {
    auto rgba = [](const QImage &x) { return x.convertToFormat(QImage::Format_RGBA8888); };
    Result r;
    QImage last;
    for (int k = 0; 2 * k < count; k++) {
        const QImage cur = rgba(frame(2 * k));
        const QImage g = gen(last, cur, k == 0);
        if (k >= 3 && !g.isNull() && 2 * k - 1 < count) {
            const QImage mid = rgba(g), t = rgba(frame(2 * k - 1)), m = motionMask(last, cur);
            r.all += psnr(mid, t); r.edges += psnr(mid, t, &m); r.n++;
            if (!hud.isEmpty()) r.hud += psnr(mid.copy(hud), t.copy(hud));
            if (qEnvironmentVariableIsSet("LF_EVAL_SAVE")) { static int n = 0; mid.save(QString("%1/eval_%2.png").arg(qEnvironmentVariable("LF_EVAL_SAVE")).arg(n)); t.save(QString("%1/truth_%2.png").arg(qEnvironmentVariable("LF_EVAL_SAVE")).arg(n++)); }
        }
        last = cur;
    }
    return r;
}
// The synthesis alone: the synthetic scene with its exact motion (no estimator in the way).
static QImage field(QSize s, double tFrame, bool forward) { // RG16F bytes in an RGBA8888 image
    QImage f(s, QImage::Format_RGBA8888);
    QRect hud; scene(0, &hud);
    const double cx = 420 - 14 * tFrame;
    for (int y = 0; y < s.height(); y++) {
        auto *row = reinterpret_cast<qfloat16 *>(f.scanLine(y));
        for (int x = 0; x < s.width(); x++) {
            float vx = std::hypot(x + 0.5 - cx, y + 0.5 - 180) < 48 ? -28.f : 10.f; // prev->cur of what is here
            if (hud.contains(x, y)) vx = 0;
            row[2 * x] = qfloat16(forward ? vx : -vx); row[2 * x + 1] = qfloat16(0);
        }
    }
    return f;
}
static double exactMotion(VkCompute &vk) {
    FrameSynth fs; if (!fs.init(vk)) return 0;
    const QSize s(640, 360);
    VkTexture p, c, b, f, o;
    vk.createTexture(b, s, VK_FORMAT_R16G16_SFLOAT); vk.createTexture(f, s, VK_FORMAT_R16G16_SFLOAT); vk.createTexture(o, s, VK_FORMAT_R8G8B8A8_UNORM);
    double sum = 0; int n = 0;
    for (int k = 1; k < 10; k++) {
        const double t0 = 2 * (k - 1), t1 = 2 * k;
        vk.upload(scene(t0).convertToFormat(QImage::Format_RGBA8888), p); vk.upload(scene(t1).convertToFormat(QImage::Format_RGBA8888), c);
        vk.upload(field(s, t1, false), b); vk.upload(field(s, t0, true), f);
        fs.resize(s);
        vk.runOnce([&](VkCommandBuffer cb) { fs.preparePair(cb, p, c, b, f, k == 1 ? -1.f : 1.f); fs.makeFrame(cb, 0.5f, o); });
        const QImage mid = vk.download(o);
        if (k >= 3) { sum += psnr(mid, scene(t0 + 1).convertToFormat(QImage::Format_RGBA8888)); n++; }
        if (k == 5 && qEnvironmentVariableIsSet("LF_EVAL_SAVE")) mid.save(qEnvironmentVariable("LF_EVAL_SAVE") + "/exact.png");
    }
    for (VkTexture *t : {&p, &c, &b, &f, &o}) vk.destroyTexture(*t);
    return sum / n;
}
int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    VkCompute vk; QString e; if (!vk.init(&e)) { std::puts(qPrintable(e)); return 1; }
    FrameGen g; if (!g.init(vk)) return 2;
    const QList<std::pair<const char *, Gen>> gens = {
        {"FLOW MFG", [&](const QImage &, const QImage &cur, bool first) {
             const QList<QImage> f = g.generate(cur, 1, 1 / 30.0, first);
             return f.size() == 1 ? f[0] : QImage(); }},
        {"blend 50/50", [](const QImage &prev, const QImage &cur, bool) {
             if (prev.isNull()) return QImage();
             QImage x = prev.copy(); QPainter p(&x); p.setOpacity(0.5); p.drawImage(0, 0, cur); return x; }},
        {"nearest", [](const QImage &, const QImage &cur, bool) { return cur; }},
    };
    std::printf("synthesis with the exact motion: PSNR %.2f dB\n", exactMotion(vk));
    QRect hud; scene(0, &hud);
    for (const auto &[name, gen] : gens) {
        std::printf("== %s\n", name);
        const Result syn = run(gen, 24, [](int i) { return scene(i); }, hud);
        std::printf("synthetic   PSNR %.2f dB  edges %.2f dB  hud %.2f dB\n", syn.all / syn.n, syn.edges / syn.n, syn.hud / syn.n);
        Result all;
        for (int a = 1; a < argc; a++) {
            const QDir dir(argv[a]);
            const QStringList fs = dir.entryList({"f*.png"}, QDir::Files, QDir::Name);
            const Result r = run(gen, int(fs.size()), [&](int k) { return QImage(dir.filePath(fs[k])); }, {});
            if (!r.n) continue;
            std::printf("%-10s  PSNR %.2f dB  edges %.2f dB  (%d frames)\n", qPrintable(dir.dirName()), r.all / r.n, r.edges / r.n, r.n);
            all.all += r.all; all.edges += r.edges; all.n += r.n;
        }
        if (all.n) std::printf("video mean  PSNR %.2f dB  edges %.2f dB\n", all.all / all.n, all.edges / all.n);
        if (name == gens[0].first) qputenv("LF_EVAL_SAVE", ""), qunsetenv("LF_EVAL_SAVE"); // frames only for FLOW MFG
    }
}

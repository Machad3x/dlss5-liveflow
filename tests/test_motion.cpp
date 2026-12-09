#include <QtTest>
#include "FrameAssist.h"
#include "LiveFlow.h"
#include <QRandomGenerator>
#include <algorithm>

class TestMotion : public QObject {
    Q_OBJECT
    VkCompute vk; bool ok = false;
    static QImage noise(QSize s, quint32 seed) {
        QImage img(s, QImage::Format_RGBA8888);
        QRandomGenerator rng(seed);
        // blobs a few texels wide: the estimator's 5x5 sparse patches need structure, not white noise
        QImage small(s / 4, QImage::Format_RGBA8888);
        for (int y = 0; y < small.height(); y++)
            for (int x = 0; x < small.width(); x++) { const int v = int(rng.bounded(256)); small.setPixelColor(x, y, QColor(v, 255 - v, (v * 7) & 255)); }
        return small.scaled(s, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    static QImage shifted(const QImage &src, int dx) {
        QImage out(src.size(), QImage::Format_RGBA8888);
        for (int y = 0; y < src.height(); y++)
            for (int x = 0; x < src.width(); x++) out.setPixelColor(x, y, src.pixelColor(qBound(0, x - dx, src.width() - 1), y));
        return out;
    }
private slots:
    void initTestCase() { QString e; ok = vk.init(&e); if (!ok) QSKIP(qPrintable(e)); }
    void shiftRight() {
        const QImage prev = noise({256, 256}, 7), cur = shifted(prev, 8);
        FlowEstimator me; QVERIFY(me.init(vk)); me.resize({256, 256});
        VkTexture tp, tc, mv;
        QVERIFY(vk.upload(prev, tp)); QVERIFY(vk.upload(cur, tc));
        QVERIFY(vk.createTexture(mv, {256, 256}, VK_FORMAT_R16G16_SFLOAT));
        QVERIFY(vk.runOnce([&](VkCommandBuffer cb) { me.run(cb, tp, tc, mv); }));
        const QByteArray raw = vk.downloadRaw(mv);
        const auto *h = reinterpret_cast<const qfloat16 *>(raw.constData());
        QList<float> xs, ys;
        for (int y = 96; y < 160; y++) for (int x = 96; x < 160; x++) { xs << float(h[(y * 256 + x) * 2]); ys << float(h[(y * 256 + x) * 2 + 1]); }
        std::sort(xs.begin(), xs.end()); std::sort(ys.begin(), ys.end());
        const float mx = xs[xs.size() / 2], my = ys[ys.size() / 2];
        QVERIFY2(qAbs(mx + 8) <= 1 && qAbs(my) <= 1, qPrintable(QString("median (%1, %2)").arg(mx).arg(my)));
        vk.destroyTexture(tp); vk.destroyTexture(tc); vk.destroyTexture(mv);
    }
    static int maxDiff(const QImage &a, const QImage &b) {
        if (a.size() != b.size()) return 999;
        const QImage x = a.convertToFormat(QImage::Format_RGBA8888), y = b.convertToFormat(QImage::Format_RGBA8888);
        int m = 0;
        for (int r = 0; r < x.height(); r++)
            for (int i = 0; i < x.width() * 4; i++) m = qMax(m, qAbs(int(x.constScanLine(r)[i]) - int(y.constScanLine(r)[i])));
        return m;
    }
    void preparesNetInput() { // the capture goes up once; the GPU makes the network's input and the motion
        const QImage cap = noise({200, 120}, 5);
        FrameAssist fa; QVERIFY(fa.init(vk));
        QImage toNet; QByteArray mv;
        QVERIFY(fa.prepare(cap, {100, 60}, std::nullopt, true, toNet, mv));
        QVERIFY2(maxDiff(toNet, cap.scaled(100, 60, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)) <= 2, "steady = area average");
        QVERIFY(mv.isEmpty()); // no previous frame yet
        QVERIFY(fa.prepare(cap, {100, 60}, QPointF(0.3, -0.2), false, toNet, mv));
        QVERIFY2(maxDiff(toNet, jitteredDownscale(cap, {100, 60}, {0.3, -0.2})) <= 2, "jittered = the CPU's samples");
        QCOMPARE(mv.size(), 100 * 60 * 4);
        QVERIFY(fa.prepare(cap, {200, 120}, std::nullopt, true, toNet, mv));
        QCOMPARE(toNet.constBits(), cap.constBits()); // full size, no jitter: the capture itself, nothing read back
    }
    void sceneCut() {
        QImage black(320, 180, QImage::Format_RGBA8888), white(320, 180, QImage::Format_RGBA8888);
        black.fill(Qt::black); white.fill(Qt::white);
        SceneCut sc;
        QVERIFY(!sc.feed(black)); // first frame: nothing to compare
        QVERIFY(sc.feed(white));
        const QImage n = noise({320, 180}, 3);
        QVERIFY(sc.feed(n) || true); // white -> noise may be a cut; not asserted
        QVERIFY(!sc.feed(n));
    }
};
QTEST_MAIN(TestMotion)
#include "test_motion.moc"

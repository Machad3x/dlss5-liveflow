#include <QtTest>
#include "FrameGen.h"
#include "FsrFg.h"
#include "LiveFlow.h"
#include <QPainter>
#include <QRandomGenerator>

class TestFlowMfg : public QObject {
    Q_OBJECT
    VkCompute vk; bool ok = false;
    // Runs one pair (prev, cur) and returns the frame at t.
    QImage frameAt(const QImage &prev, const QImage &cur, float t) {
        FlowEstimator est; FrameSynth mfg;
        if (!est.init(vk) || !est.resize(prev.size()) || !mfg.init(vk) || !mfg.resize(prev.size())) return {};
        VkTexture tp, tc, mv, out;
        vk.upload(prev, tp); vk.upload(cur, tc);
        vk.createTexture(mv, prev.size(), VK_FORMAT_R16G16_SFLOAT);
        vk.createTexture(out, prev.size(), VK_FORMAT_R8G8B8A8_UNORM);
        // the first pair starts the history (accumulate -1), the second carries it, as in FrameGen
        for (float acc : {-1.0f, 1.0f})
            vk.runOnce([&](VkCommandBuffer cb) {
                est.run(cb, tp, tc, mv);
                mfg.preparePair(cb, tp, tc, mv, est.reverse(), acc);
            });
        vk.runOnce([&](VkCommandBuffer cb) { mfg.makeFrame(cb, t, out); });
        const QImage r = vk.download(out);
        for (VkTexture *x : {&tp, &tc, &mv, &out}) vk.destroyTexture(*x);
        return r;
    }
    static QImage square(int x) {
        QImage img(256, 128, QImage::Format_RGBA8888); img.fill(QColor(128, 128, 128));
        QPainter(&img).fillRect(x, 48, 32, 32, Qt::white);
        return img;
    }
    static double meanDiff(const QImage &a, const QImage &b, QRect r) {
        double s = 0;
        for (int y = r.top(); y <= r.bottom(); y++)
            for (int x = r.left(); x <= r.right(); x++) {
                const QColor p = a.pixelColor(x, y), q = b.pixelColor(x, y);
                s += (qAbs(p.red() - q.red()) + qAbs(p.green() - q.green()) + qAbs(p.blue() - q.blue())) / 3.0;
            }
        return s / (r.width() * r.height());
    }
private slots:
    void initTestCase() { QString e; ok = vk.init(&e); if (!ok) QSKIP(qPrintable(e)); }
    void midpointSquare() {
        const QImage mid = frameAt(square(50), square(82), 0.5f);
        QVERIFY(!mid.isNull());
        double sx = 0, n = 0;
        for (int y = 0; y < mid.height(); y++)
            for (int x = 0; x < mid.width(); x++)
                if (mid.pixelColor(x, y).red() > 200) { sx += x + .5; n++; }
        QVERIFY(n > 0);
        const double cx = sx / n;
        QVERIFY2(qAbs(cx - (66 + 16)) <= 2, qPrintable(QString("centroid %1 (%2 px)").arg(cx).arg(n)));
    }
    void staticHud() {
        // a moving textured background under a fixed white block
        QImage base(256 + 16, 128, QImage::Format_RGBA8888);
        QRandomGenerator rng(5);
        QImage small(base.width() / 4, base.height() / 4, QImage::Format_RGBA8888);
        for (int y = 0; y < small.height(); y++) for (int x = 0; x < small.width(); x++) { int v = int(rng.bounded(200)); small.setPixelColor(x, y, QColor(v, v / 2, 200 - v)); }
        base = small.scaled(base.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        const QRect hud(100, 40, 48, 24);
        QImage prev = base.copy(0, 0, 256, 128), cur = base.copy(8, 0, 256, 128);
        QPainter(&prev).fillRect(hud, Qt::white); QPainter(&cur).fillRect(hud, Qt::white);
        const QImage mid = frameAt(prev, cur, 0.5f);
        QVERIFY(!mid.isNull());
        const double d = meanDiff(mid, prev, hud.adjusted(4, 4, -4, -4));
        QVERIFY2(d < 4, qPrintable(QString("hud mean diff %1").arg(d)));
    }
    void frameGenHistory() {
        FrameGen g; QVERIFY(g.init(vk));
        QCOMPARE(g.generate(square(50), 1, 1 / 30.0, false).size(), 0); // no previous frame
        QCOMPARE(g.generate(square(66), 1, 1 / 30.0, false).size(), 0); // the pair that starts the history draws nothing
        const QList<QImage> f = g.generate(square(82), 2, 1 / 30.0, false);
        QCOMPARE(f.size(), 2);
        QCOMPARE(f[0].size(), QSize(256, 128));
        QCOMPARE(g.generate(square(98), 2, 1 / 30.0, true).size(), 0); // reset (scene cut) starts it over
    }
    void multiplierCappedOnEveryStart() { // FSR does x2 only; the generator outlives a stop, the cap must too
        { FsrFg f; QString why; if (!f.init(vk, &why)) QSKIP(qPrintable("no FSR here: " + why)); } // needs an NVIDIA card
        LiveFlow lf; lf.setFrameGenEngine("fsr");
        for (int start = 0; start < 2; start++) {
            lf.setFrameGen(true, 4); lf.attachGpu(vk);
            QCOMPARE(lf.frameGenMultiplier(), 2);
        }
        lf.setFrameGenEngine("flow"); lf.setFrameGen(true, 4); lf.attachGpu(vk);
        QCOMPARE(lf.frameGenMultiplier(), 4); // and another generator is not held to it
    }
    void loopOffTheGuiThread() { // the live loop with a GPU: every frame answered, FG on, and stop() at any moment
        struct Src : IFrameSource { void close() override {} } src;
        struct Net : INetWorker { bool in = false; int n = 0; QImage last; bool busy() const override { return in; } void stop() override { in = false; }
            bool submit(const QImage &i, const QByteArray &, const LfNetParams &, bool, QSize, QPointF) override { in = true; n++; last = i; return true; }
            void answer() { if (in) { in = false; emit result(last, 1); } } } net;
        struct Ov : IOverlay { int batches = 0, frames = 0; QThread *on = nullptr; void presentImage(const QImage &) override {} void hideOverlay() override {} void setTarget(QRect) override {}
            void presentFrames(const QList<QImage> &f, const QList<qint64> &) override { batches++; frames += int(f.size()); on = QThread::currentThread(); } } ov;
        LiveFlow lf; lf.setFrameGen(true, 2); lf.attachGpu(vk);
        for (int round = 0; round < 5; round++) {
            net.n = ov.batches = ov.frames = 0;
            lf.run(&src, &net, &ov);
            QElapsedTimer took; took.start();
            for (int i = 0; i < 6; i++) {
                emit src.frame(QSharedPointer<QImage>::create(square(20 + 8 * i)), 0);
                QTRY_COMPARE(net.n, i + 1);
                QTest::qWait(30); // frames 30 ms apart leave room for a generated one
                net.answer();
                QTRY_COMPARE(ov.batches, i + 1);
            }
            if (took.elapsed() < 6 * 100) QVERIFY(ov.frames > ov.batches); // some were generated (slower frames, on a CPU, count as pauses)
            QCOMPARE(ov.on, QThread::currentThread()); // the overlay is a window: GUI thread only
            emit src.frame(QSharedPointer<QImage>::create(square(90)), 0); // a job is running when it stops
            const int before = net.n;
            lf.stop();
            QTest::qWait(30);
            QCOMPARE(net.n, before); QCOMPARE(lf.state(), LiveFlow::State::Off); // its result went nowhere
        }
    }
    void stopsWithResultsQueued() { // one result being worked on and another waiting: none of it may run on this thread
        struct Src : IFrameSource { void close() override {} } src;
        struct Net : INetWorker { bool in = false; int n = 0; QImage last; bool busy() const override { return in; } void stop() override { in = false; }
            bool submit(const QImage &i, const QByteArray &, const LfNetParams &, bool, QSize, QPointF) override { in = true; n++; last = i; return true; }
            void answer() { in = false; emit result(last, 1); } } net;
        struct Ov : IOverlay { void presentImage(const QImage &) override {} void hideOverlay() override {} void setTarget(QRect) override {} } ov;
        LiveFlow lf; lf.setFrameGen(true, 4); lf.attachGpu(vk);
        for (int round = 0; round < 6; round++) {
            net.n = 0;
            lf.run(&src, &net, &ov);
            const auto big = [](int x) { return QSharedPointer<QImage>::create(square(x).scaled(1280, 720)); };
            emit src.frame(big(20), 0); QTRY_COMPARE(net.n, 1);
            net.answer();
            emit src.frame(big(30), 0); QTRY_COMPARE(net.n, 2);
            emit src.frame(big(40), 0); QTRY_VERIFY(lf.nextReady());
            net.answer(); // its work starts, and the frame that was ready goes to the network
            QCOMPARE(net.n, 3);
            net.answer(); // this one's work waits
            if (round % 2) lf.changeFrameGen(true, 2 + round / 2, "flow");
            lf.stop();
        }
    }
    void changesWhileRunning() { // on, x2 to x4 and off, on textures up to the overlay, with the same network all along
        struct Src : IFrameSource { void close() override {} } src;
        struct Net : INetWorker { bool in = false, stopped = false; QImage last; bool busy() const override { return in; } void stop() override { stopped = true; }
            bool submit(const QImage &i, const QByteArray &, const LfNetParams &, bool, QSize, QPointF) override { in = true; last = i; return true; } } net;
        struct Ov : IOverlay { VkCompute *vk; int images = 0; QList<QList<GpuFrame>> got; VkCompute *gpu() const override { return vk; }
            void presentImage(const QImage &) override { images++; } void hideOverlay() override {} void setTarget(QRect) override {}
            void presentGpuFrames(const QList<GpuFrame> &f, const QList<qint64> &at) override { QCOMPARE(at.size(), f.size()); got << f; } } ov;
        ov.vk = &vk;
        LiveFlow lf; lf.setFrameGen(false, 2); lf.attachGpu(vk); lf.run(&src, &net, &ov);
        int x = 0;
        auto reaches = [&](int want) { // that many frames for one real frame, never more; slow frames, on a CPU, count as pauses: some patience
            for (int i = 0; i < 40; i++) {
                const qsizetype n = ov.got.size();
                const QImage real = square(20 + 8 * (x++ % 4)).copy(16, 40, 96, 48);
                emit src.frame(QSharedPointer<QImage>::create(real), 0);
                if (!QTest::qWaitFor([&] { return net.in; })) return false;
                QTest::qWait(70);
                net.in = false; emit net.result(net.last, 1);
                if (!QTest::qWaitFor([&] { return ov.got.size() > n; })) return false;
                if (vk.download(*ov.got.last().last()) != real) return false; // the real frame, unchanged, comes last
                if (ov.got.last().size() > want) return false;
                if (ov.got.last().size() == want && (want > 1 || i > 4)) return true;
            }
            return false;
        };
        QVERIFY(reaches(1));
        lf.changeFrameGen(true, 2, "flow"); QVERIFY(reaches(2));
        lf.changeFrameGen(true, 4, "flow"); QVERIFY(reaches(4));
        lf.changeFrameGen(false, 4, "flow"); QVERIFY(reaches(1));
        QVERIFY(!net.stopped); QCOMPARE(lf.state(), LiveFlow::State::Running); QCOMPARE(ov.images, 0);
        lf.stop();
    }
    void smallFastOverStill() {
        // Something small and fast over a background that has stood still for a while: it must be at
        // the place between in the generated frame, not hidden by the pixels kept as still.
        QImage bg(320, 180, QImage::Format_RGBA8888);
        QRandomGenerator rng(7);
        { QImage n(40, 23, QImage::Format_RGBA8888); for (int y = 0; y < 23; y++) for (int x = 0; x < 40; x++) n.setPixelColor(x, y, QColor(rng.bounded(40, 200), rng.bounded(40, 200), rng.bounded(40, 200)));
          bg = n.scaled(bg.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_RGBA8888); }
        auto at = [&](double i) { QImage f = bg; QPainter(&f).fillRect(QRectF(30 + 20 * i, 80, 12, 12), Qt::red); return f; };
        FrameGen g; QVERIFY(g.init(vk));
        QList<QImage> out;
        for (int i = 0; i < 7; i++) out = g.generate(at(i), 1, 1 / 30.0, false);
        QCOMPARE(out.size(), 1);
        const QImage mid = out[0].convertToFormat(QImage::Format_RGBA8888);
        const double d = meanDiff(mid, at(5.5), QRect(30 + 110, 80, 12, 12));
        QVERIFY2(d < 25, qPrintable(QString("object box mean diff %1").arg(d)));
    }
    void motionFromTheAssist() { // estimated once, with the network at half size: the frames come out as good as with FrameGen's own
        QImage n(60, 30, QImage::Format_RGBA8888);
        QRandomGenerator rng(11);
        for (int y = 0; y < n.height(); y++) for (int x = 0; x < n.width(); x++) n.setPixelColor(x, y, QColor(rng.bounded(256), rng.bounded(256), rng.bounded(256)));
        const QImage world = n.scaled(480, 240, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_RGBA8888);
        auto at = [&](double i) { return world.copy(int(20 + 12 * i), 20, 320, 180); };
        for (const QSize net : {QSize(160, 90), QSize(320, 180)}) {
            FrameAssist fa; FrameGen own, given; QVERIFY(fa.init(vk) && own.init(vk) && given.init(vk));
            QList<GpuFrame> a, b;
            for (int i = 0; i < 6; i++) {
                QImage to; QByteArray mv;
                QVERIFY(fa.prepare(at(i), net, {}, i == 0, to, mv, {320, 180}));
                QCOMPARE(mv.size(), i ? qsizetype(net.width() * net.height() * 4) : 0);
                const PairMotion m = fa.pairMotion(false);
                QCOMPARE(m.back != nullptr, i > 0);
                if (i) QCOMPARE(m.back->size, QSize(320, 180));
                const GpuFrame f = vk.frame({320, 180}); vk.upload(at(i), *f);
                given.setMotion(m);
                a = own.generateOnGpu(f, 1, 1 / 30.0, false); b = given.generateOnGpu(f, 1, 1 / 30.0, false);
            }
            QCOMPARE(a.size(), 1); QCOMPARE(b.size(), 1);
            const QRect in(40, 20, 240, 140);
            const double da = meanDiff(vk.download(*a[0]), at(4.5), in), db = meanDiff(vk.download(*b[0]), at(4.5), in);
            QVERIFY2(db < 4 && db < da + 1, qPrintable(QString("own %1, given %2").arg(da).arg(db)));
        }
    }
    void tEndpoints() {
        const QImage a = square(50), b = square(82);
        const double d0 = meanDiff(frameAt(a, b, 0.0f), a, a.rect()), d1 = meanDiff(frameAt(a, b, 1.0f), b, b.rect());
        QVERIFY2(d0 < 2 && d1 < 2, qPrintable(QString("t=0 %1, t=1 %2").arg(d0).arg(d1)));
    }
};
QTEST_MAIN(TestFlowMfg)
#include "test_flowmfg.moc"

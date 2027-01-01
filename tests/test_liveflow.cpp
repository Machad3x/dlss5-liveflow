#include "AnrDevice.h"
#include <QtTest>
#include <clocale>
#include "AnrFg.h"
#include "AnrSdk.h"
#include "LiveFlow.h"
#include "VkCompute.h"

namespace {
struct FakeSource : IFrameSource {
    bool closed = false;
    void close() override { closed = true; }
    void push(QSize s, QColor c = Qt::black) {
        auto img = QSharedPointer<QImage>::create(s, QImage::Format_RGBA8888); img->fill(c); emit frame(img, pts);
    }
    quint64 pts = 0;
};
struct FakeWorker : INetWorker {
    bool inFlight = false, stopped = false; QList<bool> resets; QImage last; QSize out;
    bool busy() const override { return inFlight; }
    LfNetParams params{};
    QPointF jitter;
    bool submit(const QImage &img, const QByteArray &, const LfNetParams &p, bool reset, QSize outSize, QPointF j) override {
        jitter = j;
        if (inFlight) return false;
        inFlight = true; resets << reset; last = img; params = p; out = outSize; return true;
    }
    void stop() override { stopped = true; }
    void respond() { inFlight = false; emit result(last, 2.0f); }
};
struct FakeOverlay : IOverlay {
    int presents = 0, hides = 0;
    QImage last;
    void presentImage(const QImage &i) override { presents++; last = i; }
    void hideOverlay() override { hides++; }
    void setTarget(QRect) override {}
};
} // namespace

class TestLiveFlow : public QObject {
    Q_OBJECT
private slots:
    void toNet() {
        LookParams l = looks()[3].second; l.intensity = 1.8f;
        const LfNetParams n = toNetParams(l);
        QCOMPARE(n.intensity, 1.0f);
        QCOMPARE(n.style, 2u);
        QCOMPARE(n.local_tone, 1.5f);
        QCOMPARE(n.skin_structure, 1.5f);
        QCOMPARE(n.auto_mask, 1u);
    }
    void netInput() {
        QCOMPARE(netInputSize({1600, 860}, 100, {2560, 1440}), QSize(1600, 860)); // DLAA
        QCOMPARE(netInputSize({1600, 860}, 50, {2560, 1440}), QSize(800, 430));   // Performance
        QCOMPARE(netInputSize({1920, 1080}, 67, {2560, 1440}), QSize(1286, 724)); // Qualidade, rounded to even
        QCOMPARE(netInputSize({3840, 2160}, 100, {2560, 1440}), QSize(2560, 1440)); // still capped
    }
    void scalesBeforeNet() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        lf.setResScale(58);
        lf.run(&src, &w, &ov);
        src.push({1000, 500}); QCoreApplication::processEvents();
        QCOMPARE(w.last.size(), QSize(580, 290));
    }
    void upscalerAsksFullSize() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        lf.setResScale(50); lf.setUpscaler(true);
        lf.run(&src, &w, &ov);
        src.push({1000, 500}); QCoreApplication::processEvents();
        QCOMPARE(w.last.size(), QSize(500, 250));
        QCOMPARE(w.out, QSize(1000, 500)); // DLSS SR takes it back to the capture's size
        w.respond(); lf.setResScale(100);
        src.push({1000, 500}); QCoreApplication::processEvents();
        QCOMPARE(w.out, QSize(1000, 500)); // DLAA: DLSS SR at 1:1, as anti-aliasing
        QVERIFY(w.jitter.isNull()); // sampled between pixels, the frame would only get softer
    }
    void anrUpscalesInTheApp() { // the network's process is not asked for the full size, but gets the jittered frame
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        lf.setResScale(50); lf.setUpscaler(true, "anr");
        lf.run(&src, &w, &ov);
        src.push({1000, 500}); QCoreApplication::processEvents();
        QCOMPARE(w.last.size(), QSize(500, 250)); QVERIFY(w.out.isEmpty()); QVERIFY(!w.jitter.isNull());
    }
    void originalDetailInTheApp() { // neither the full size nor the jitter: the app adds the change to the capture
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        lf.setResScale(50); lf.setUpscaler(true, "detail");
        lf.run(&src, &w, &ov);
        src.push({1000, 500}); QCoreApplication::processEvents();
        QCOMPARE(w.last.size(), QSize(500, 250)); QVERIFY(w.out.isEmpty()); QVERIFY(w.jitter.isNull());
    }
    void pausedOutOfSight() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf; QSignalSpy said(&lf, &LiveFlow::pausedChanged);
        lf.setPaused(true); QVERIFY(!lf.paused()); // nothing runs
        lf.run(&src, &w, &ov);
        src.push({100, 100}, Qt::red); w.respond();
        QCOMPARE(w.resets, QList<bool>{true});
        lf.setPaused(true); lf.setPaused(true); QCOMPARE(said.size(), 1);
        src.push({100, 100}, Qt::green); src.push({100, 100}, Qt::blue);
        QCOMPARE(w.resets.size(), 1); // the network rests
        lf.setPaused(false);
        QCOMPARE(w.resets, (QList<bool>{true, true})); // the newest frame, with the history started over
        QCOMPARE(w.last.pixelColor(5, 5), QColor(Qt::blue));
        w.respond(); lf.setPaused(true); lf.setPaused(false); // a still window sent no frame meanwhile
        QCOMPARE(w.resets.size(), 3); QCOMPARE(w.last.pixelColor(5, 5), QColor(Qt::blue));
        lf.setPaused(true); w.respond(); QCOMPARE(w.resets.size(), 3); // one was in the network
        lf.stop(); QVERIFY(!lf.paused());
    }
    void latencyFromTheCapture() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        lf.run(&src, &w, &ov);
        src.pts = quint64(std::chrono::steady_clock::now().time_since_epoch().count()) - 200000000; // captured 200 ms ago
        src.push({100, 100}); w.respond();
        QVERIFY2(lf.m_latencyMs >= 200 && lf.m_latencyMs < 1000, qPrintable(QString::number(lf.m_latencyMs)));
        src.pts = 0; // no time given: from its arrival
        src.push({100, 100}); w.respond();
        QVERIFY2(lf.m_latencyMs < 150, qPrintable(QString::number(lf.m_latencyMs)));
    }
    void jitterWithUpscaler() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        lf.setResScale(50); lf.setUpscaler(true);
        lf.run(&src, &w, &ov);
        QSet<QPair<int, int>> seen;
        for (int i = 0; i < 8; i++) {
            src.push({1000, 500}); QCoreApplication::processEvents();
            QVERIFY(qAbs(w.jitter.x()) < 0.5 && qAbs(w.jitter.y()) < 0.5);
            seen.insert({qRound(w.jitter.x() * 1000), qRound(w.jitter.y() * 1000)});
            w.respond();
        }
        QCOMPARE(seen.size(), 8); // a new sub-pixel offset every frame
        QCOMPARE(jitterPhases(50), 32); QCOMPARE(jitterPhases(33), 72); // DLSS guide: 8 x (out/in)^2
        lf.setUpscaler(false);
        src.push({1000, 500}); QCoreApplication::processEvents();
        QCOMPARE(w.jitter, QPointF()); // only DLSS SR knows how to use it
    }
    void jitteredSampling() {
        QImage full(4, 2, QImage::Format_RGBA8888);
        for (int x = 0; x < 4; x++) for (int y = 0; y < 2; y++) full.setPixel(x, y, qRgba(x * 80, 0, 0, 255));
        QCOMPARE(qRed(jitteredDownscale(full, {2, 1}, {0, 0}).pixel(0, 0)), 40);  // centre of pixels 0-1
        QCOMPARE(qRed(jitteredDownscale(full, {2, 1}, {-0.25, 0}).pixel(0, 0)), 0); // moved to pixel 0's centre
        QCOMPARE(qRed(jitteredDownscale(full, {2, 1}, {0.25, 0}).pixel(0, 0)), 80); // and to pixel 1's
    }
    void presentsResult() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        lf.run(&src, &w, &ov);
        src.push({100, 100}); QCoreApplication::processEvents();
        w.respond(); QCoreApplication::processEvents();
        QCOMPARE(ov.presents, 1);
        QCOMPARE(lf.state(), LiveFlow::State::Running);
    }
    void hidesOnTimeout() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        lf.run(&src, &w, &ov);
        src.push({100, 100});
        QTest::qWait(600);
        QVERIFY(ov.hides >= 1);
    }
    void idleSourceKeepsOverlay() {
        // KDE only sends frames on damage: a still window must keep its last processed frame on screen.
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        lf.run(&src, &w, &ov);
        src.push({100, 100}); QCoreApplication::processEvents();
        w.respond(); QCoreApplication::processEvents();
        QTest::qWait(700);
        QCOMPARE(ov.hides, 0);
    }
    void workerFailureStops() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        QSignalSpy st(&lf, &LiveFlow::stateChanged);
        lf.run(&src, &w, &ov);
        emit w.failed("A rede falhou.");
        QCOMPARE(lf.state(), LiveFlow::State::Error);
        QVERIFY(ov.hides >= 1);
        QVERIFY(src.closed);
        QCOMPARE(st.last()[1].toString(), QString("A rede falhou."));
    }
    void runTakesOverTheFailHandler() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        bool preparedFired = false;
        int errors = 0;
        // The handler startPrepared installs on the worker for the Starting window.
        QObject::connect(&w, &INetWorker::failed, &lf, [&preparedFired](const QString &) { preparedFired = true; });
        QObject::connect(&lf, &LiveFlow::stateChanged, &lf, [&](LiveFlow::State s, const QString &) { if (s == LiveFlow::State::Error) errors++; });
        lf.run(&src, &w, &ov); // run() takes over failure handling...
        emit w.failed("A rede falhou.");
        QVERIFY(!preparedFired); // ...so the pre-run handler is replaced, not stacked behind it
        QCOMPARE(errors, 1);     // one failure -> exactly one Error transition
        QCOMPARE(lf.state(), LiveFlow::State::Error);
    }
    void screenStreamEndMessage() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        QSignalSpy st(&lf, &LiveFlow::stateChanged);
        lf.run(&src, &w, &ov, Settings::Mode::Screen);
        emit src.ended();
        QCOMPARE(st.last()[1].toString(), QString("Screen sharing was interrupted."));
    }
    void streamEndStops() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        QSignalSpy st(&lf, &LiveFlow::stateChanged);
        lf.run(&src, &w, &ov);
        emit src.ended();
        QCOMPARE(lf.state(), LiveFlow::State::Off);
        QCOMPARE(st.last()[1].toString(), QString("The captured window was closed."));
        QVERIFY(w.stopped);
    }
    void resetOnResize() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        lf.run(&src, &w, &ov);
        for (QSize s : {QSize(100, 100), QSize(100, 100), QSize(200, 100)}) {
            src.push(s); QCoreApplication::processEvents();
            w.respond(); QCoreApplication::processEvents();
        }
        QCOMPARE(w.resets, (QList<bool>{true, false, true}));
    }
    void hungWorkerFails() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        QSignalSpy spy(&lf, &LiveFlow::stateChanged);
        lf.run(&src, &w, &ov);
        src.push({64, 64}); QCoreApplication::processEvents(); // in flight, never answered
        QTRY_COMPARE_WITH_TIMEOUT(lf.state(), LiveFlow::State::Error, 7000);
        QCOMPARE(spy.last().at(1).toString(), QString("The network stopped responding."));
        QVERIFY(w.stopped);
    }
    void passesReachWorker() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        lf.run(&src, &w, &ov);
        src.push({64, 64}); QCoreApplication::processEvents();
        QCOMPARE(w.params.passes, 1u); // default: one run of the network
        w.respond(); QCoreApplication::processEvents();
        lf.setPasses(3);
        src.push({64, 64}); QCoreApplication::processEvents();
        QCOMPARE(w.params.passes, 3u); // live, no restart
        w.respond(); QCoreApplication::processEvents();
        lf.setPasses(7);
        src.push({64, 64}); QCoreApplication::processEvents();
        QCOMPARE(w.params.passes, 3u); // at most 3
    }
    void resetOnSceneCut() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        lf.run(&src, &w, &ov);
        for (QColor c : {QColor(Qt::black), QColor(Qt::black), QColor(Qt::white), QColor(Qt::white)}) {
            src.push({160, 90}, c); QCoreApplication::processEvents();
            w.respond(); QCoreApplication::processEvents();
        }
        QCOMPARE(w.resets, (QList<bool>{true, false, true, false}));
    }
    void newestFrameAfterBusy() {
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        lf.run(&src, &w, &ov);
        src.push({100, 100}); src.push({100, 100}); src.push({120, 100}); QCoreApplication::processEvents();
        QCOMPARE(w.resets.size(), 1);
        w.respond(); QCoreApplication::processEvents();
        QCOMPARE(w.resets.size(), 2);          // the pending newest frame goes next
        QCOMPARE(w.last.size(), QSize(120, 100));
    }
    // With a GPU: the next frame is made ready while the network still works on this one, so it goes in at once.
    void preparesAheadOnGpu() {
        VkCompute vk; QString e;
        if (!vk.init(&e)) QSKIP(qPrintable(e));
        FakeSource src; FakeWorker w; FakeOverlay ov; LiveFlow lf;
        LookParams p = defaultParams(); p.intensity = 2.0f; lf.setParams(p); // the gain reads the frame the result came from
        lf.attachGpu(vk);
        lf.run(&src, &w, &ov);
        // two rounds first: the second builds the motion shaders, seconds on a software Vulkan
        for (int i = 1; i <= 2; i++) {
            src.push({160, 90}, QColor(40, 40, 40));
            QTRY_COMPARE_WITH_TIMEOUT(w.resets.size(), i, 60000);
            w.respond();
            QTRY_COMPARE(ov.presents, i);
        }
        src.push({160, 90}, QColor(40, 40, 40));
        QTRY_COMPARE(w.resets.size(), 3);
        src.push({160, 90}, QColor(80, 80, 80));
        QTRY_VERIFY(lf.nextReady());
        QCOMPARE(w.resets.size(), 3); // one at a time in the network
        w.respond();
        QCOMPARE(w.resets.size(), 4); // no wait: it was ready
        QCOMPARE(qRed(w.last.pixel(80, 45)), 80);
        QTRY_COMPARE(ov.presents, 3);
        QVERIFY(qAbs(qRed(ov.last.pixel(80, 45)) - 40) <= 1); // amplified against its own frame, not the newer one
        w.respond();
        QTRY_COMPARE(ov.presents, 4);
        QVERIFY(qAbs(qRed(ov.last.pixel(80, 45)) - 80) <= 1);
        QCOMPARE(w.resets, (QList<bool>{true, false, false, false}));
        // stopping with one frame in the network and the next one ready drops both
        src.push({160, 90}); QTRY_COMPARE(w.resets.size(), 5);
        src.push({160, 90}); QTRY_VERIFY(lf.nextReady());
        lf.stop();
        QVERIFY(!lf.nextReady());
        QCOMPARE(w.resets.size(), 5);
    }
    // ANR SR in the loop, both ways off the network, and started again after its library was closed. ANR FG takes seconds
    // a frame on a software Vulkan, which the pacer rightly skips: manual_anr checks its frames. Needs the SDK where the app keeps it (AnrSdk.h).
    void anrOverTheLoop_data() { QTest::addColumn<bool>("onCard"); QTest::newRow("host") << false; QTest::newRow("card") << true; }
    void anrOverTheLoop() {
        if (!anrReady()) QSKIP("the ANR SDK is not installed");
        QFETCH(bool, onCard);
        VkCompute vk; QString e;
        if (!vk.init(&e)) QSKIP(qPrintable(e));
        struct Ov : FakeOverlay {
            VkCompute *vk = nullptr; int onCard = 0;
            VkCompute *gpu() const override { return vk; }
            void presentGpuFrames(const QList<GpuFrame> &f, const QList<qint64> &) override {
                onCard += int(f.size()); presents += int(f.size()); last = vk->download(*f.last());
            }
        } ov;
        if (onCard) ov.vk = &vk;
        FakeSource src; LiveFlow lf;
        for (int round = 0; round < 2; round++) {
            FakeWorker w; ov.presents = 0;
            lf.setResScale(50); lf.setUpscaler(true, "anr");
            QVERIFY2(lf.attachGpu(vk, &e), qPrintable(e));
            lf.run(&src, &w, &ov);
            for (int i = 1; i <= 3; i++) {
                src.push({640, 360}, QColor(90, 90, 90));
                QTRY_COMPARE_WITH_TIMEOUT(w.resets.size(), i, 60000);
                QCOMPARE(w.last.size(), QSize(320, 180));
                const int before = ov.presents;
                w.respond();
                QTRY_VERIFY_WITH_TIMEOUT(ov.presents > before, 60000);
                QCOMPARE(ov.last.size(), QSize(640, 360));
                QVERIFY2(qAbs(qRed(ov.last.pixel(320, 180)) - 90) <= 4, qPrintable(QString::number(qRed(ov.last.pixel(320, 180)))));
            }
            QCOMPARE(ov.onCard > 0, onCard);
            if (!round) { // too small for ANR: still shown, stretched
                src.push({120, 80}, QColor(90, 90, 90));
                QTRY_COMPARE_WITH_TIMEOUT(w.resets.size(), 4, 60000);
                w.respond();
                QTRY_COMPARE_WITH_TIMEOUT(ov.last.size(), QSize(120, 80), 60000);
            }
            lf.stop();
            lf.setUpscaler(false); lf.attachGpu(vk); // lets go of ANR
        }
    }
    void anrIsPreparedOffThisThread() { // before anything is captured, and stop() does not wait for it
        if (!anrReady()) QSKIP("the ANR SDK is not installed");
        QString e;
        Settings s; s.upscaler = true; s.srEngine = "anr"; s.fgEnabled = true; s.fgEngine = "anr";
        LiveFlow lf;
        lf.m_vk = std::make_unique<VkCompute>();
        if (!lf.m_vk->init(&e)) QSKIP(qPrintable(e));
        lf.setUpscaler(true, "anr"); lf.setFrameGenEngine("anr"); lf.setFrameGen(true, 2);
        lf.m_size = {640, 360};
        int ready = 0;
        lf.setState(LiveFlow::State::Starting);
        QVERIFY(lf.needsRestartFor("anr"));
        QVERIFY(lf.prepareAnr(s, [&] { ready++; })); QVERIFY(lf.preparingAnr());
        QElapsedTimer t; t.start();
        lf.stop();
        QVERIFY2(t.elapsed() < 500, qPrintable(QString::number(t.elapsed()))); QVERIFY(!lf.preparingAnr());
        lf.setState(LiveFlow::State::Starting); // on again: the one that was dropped stays dropped
        QVERIFY(lf.prepareAnr(s, [&] { ready++; }));
        QTRY_COMPARE_WITH_TIMEOUT(ready, 1, 60000);
        QVERIFY(!lf.preparingAnr()); QVERIFY(lf.m_anrSr); QVERIFY(lf.m_gen);
        QVERIFY(!lf.needsRestartFor("anr")); QVERIFY(!lf.prepareAnr(s, [] {})); // kept for the next time
        QVERIFY(lf.attachGpu(*lf.m_vk, &e)); QCOMPARE(lf.frameGenMultiplier(), 2);
        lf.stop(); lf.m_gen.reset(); // and closing the app while it prepares
        lf.setState(LiveFlow::State::Starting);
        QVERIFY(lf.prepareAnr(s, [&] { ready++; }));
    }
    void anrFgWaitsForASteadySize() { // a window being resized must not create it again for every frame
        if (!anrReady()) QSKIP("the ANR SDK is not installed");
        VkCompute vk; QString e;
        if (!vk.init(&e)) QSKIP(qPrintable(e));
        auto dev = AnrDevice::open(anrDir(), &vk, &e); QVERIFY2(dev, qPrintable(e));
        AnrFg g(dev); QVERIFY2(g.init(&e), qPrintable(e)); QVERIFY(g.prepare({640, 360}));
        QVERIFY(!g.prepare({700, 400})); QVERIFY(!g.prepare({720, 420})); QVERIFY(g.problem().isEmpty());
        QTest::qWait(450);
        QVERIFY(g.prepare({720, 420}));
    }
    void anrWithADecimalComma() { // ANR reads its files with the C library's number format
        if (!anrReady()) QSKIP("the ANR SDK is not installed");
        VkCompute vk; QString e;
        if (!vk.init(&e)) QSKIP(qPrintable(e));
        if (!std::setlocale(LC_NUMERIC, "pt_BR.UTF-8")) QSKIP("no pt_BR locale here");
        auto dev = AnrDevice::open(anrDir(), &vk, &e); QVERIFY2(dev, qPrintable(e));
        AnrFg g(dev); QVERIFY2(g.init(&e), qPrintable(e));
        QImage f(640, 360, QImage::Format_RGBA8888); f.fill(Qt::gray);
        g.generate(f, 1, 1 / 30.0, true);
        QVERIFY2(g.problem().isEmpty(), qPrintable(g.problem()));
        QCOMPARE(g.generate(f, 1, 1 / 30.0, false).size(), 1);
    }
    void anrFgTellsWhyNot() {
        if (!anrReady()) QSKIP("the ANR SDK is not installed");
        VkCompute vk; QString e;
        if (!vk.init(&e)) QSKIP(qPrintable(e));
        auto dev = AnrDevice::open(anrDir(), &vk, &e); QVERIFY2(dev, qPrintable(e));
        AnrFg g(dev); QVERIFY2(g.init(&e), qPrintable(e)); QVERIFY(g.problem().isEmpty());
        QImage small(320, 180, QImage::Format_RGBA8888); small.fill(Qt::gray);
        QVERIFY(g.generate(small, 1, 1 / 30.0, false).isEmpty()); QVERIFY(g.problem().contains("640x360"));
    }
};
QTEST_MAIN(TestLiveFlow)
#include "test_liveflow.moc"

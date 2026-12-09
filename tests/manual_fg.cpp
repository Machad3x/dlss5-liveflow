// Manual check of FLOW MFG in the live loop: a synthetic 30 FPS source (a bar sweeping across
// noise), the real network worker and the real overlay at 100,100. Args: <dll> [fg multiplier, 1 = off] [passes 1-3].
// Read ~/.cache/dlss5-liveflow/liveflow.log (out_fps) and, with QT_LOGGING_RULES=lf.overlay.debug=true,
// journalctl --user for "present id" (must only increase).
#include "LiveFlow.h"
#include "NgxDll.h"
#include "Overlay.h"
#include "WineEnv.h"
#include "WorkerClient.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QPainter>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QTimer>
#include <cstdio>

class SynthSource : public IFrameSource {
public:
    QTimer timer; QElapsedTimer clock; QImage noise;
    SynthSource() {
        QImage small(200, 112, QImage::Format_RGBA8888); QRandomGenerator rng(1);
        for (int y = 0; y < small.height(); y++) for (int x = 0; x < small.width(); x++) { int v = int(rng.bounded(160)) + 40; small.setPixelColor(x, y, QColor(v, v, v)); }
        noise = small.scaled(800, 450, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        clock.start();
        QObject::connect(&timer, &QTimer::timeout, [this] {
            auto img = QSharedPointer<QImage>::create(noise.copy(int(clock.elapsed() / 10) % 400, 0, 400, 225).scaled(800, 450));
            QPainter p(img.data());
            p.fillRect(int(clock.elapsed() * 0.4) % 800, 100, 40, 250, Qt::white);
            p.end();
            emit frame(img, 0);
        });
        timer.start(33);
    }
    void close() override { timer.stop(); }
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("dlss5-liveflow");
    const int mult = argc > 2 ? QString(argv[2]).toInt() : 2;
    const QString dll = argc > 1 ? argv[1] : QString();
    VkCompute vk; QString err;
    if (!vk.init(&err)) { std::printf("vk: %s\n", qPrintable(err)); return 2; }
    const WineInfo wine = findWines().value(0);
    const QString prefix = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/prefix";
    const unsigned arch = detectGpuArch(&err);
    Overlay ov(&vk);
    ov.setTarget({100, 100, 800, 450});
    WorkerClient worker;
    LiveFlow lf;
    lf.setFrameGen(mult > 1, mult);
    lf.setPasses(argc > 3 ? QString(argv[3]).toInt() : 1);
    lf.attachGpu(vk);
    SynthSource *src = nullptr;
    QObject::connect(&worker, &WorkerClient::started, [&] { src = new SynthSource; lf.run(src, &worker, &ov); std::printf("running FG x%d\n", mult); });
    QObject::connect(&worker, &INetWorker::failed, [&](const QString &why) { std::printf("worker failed: %s\n", qPrintable(why)); app.quit(); });
    if (!worker.start(wine, workerEnvironment(prefix, arch), workerExePath(), dll, {800, 450})) return 3;
    QTimer::singleShot(20000, &app, &QApplication::quit);
    const int rc = app.exec();
    worker.stop();
    return rc;
}

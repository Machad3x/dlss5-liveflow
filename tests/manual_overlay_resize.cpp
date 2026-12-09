// Repro: the overlay must survive a storm of target changes (interactive resize) without hanging.
// Prints "OK <presents> presents in <ms> ms" or is killed by the caller's timeout.
#include "Overlay.h"
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QTimer>
#include <cstdio>

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    VkCompute vk; QString err;
    if (!vk.init(&err)) { std::printf("vk: %s\n", qPrintable(err)); return 2; }
    Overlay ov(&vk);
    QImage img(640, 480, QImage::Format_RGBA8888); img.fill(QColor(40, 120, 200));
    int step = 0, presents = 0; QElapsedTimer t; t.start();
    QTimer tick; QObject::connect(&tick, &QTimer::timeout, [&] {
        // like KWin during an interactive resize: a new size every few ms, frames in between
        ov.setTarget(QRect(200, 100, 400 + (step * 7) % 600, 300 + (step * 5) % 400));
        if (step % 2 == 0) { ov.presentImage(img); presents++; }
        if (++step == 600) { std::printf("OK %d presents in %lld ms\n", presents, t.elapsed()); app.quit(); }
    });
    tick.start(4);
    return app.exec();
}

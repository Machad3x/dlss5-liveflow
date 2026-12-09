// Manual check of the overlay: an animated gradient for 10 s.
//   manual_overlay screen   full screen, excluded from capture (Spectacle must not see it)
//   manual_overlay window   follows the active window (focus Konsole within 3 s); move/resize it
#include "KWinScripts.h"
#include "Overlay.h"
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QPainter>
#include <QTimer>
#include <cstdio>

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    const bool window = argc > 1 && QString(argv[1]) == "window";
    VkCompute vk; QString err;
    if (!vk.init(&err)) { std::printf("vk: %s\n", qPrintable(err)); return 2; }
    Overlay ov(&vk); KWinScripts kwin; QElapsedTimer t; t.start();
    std::printf("exclude loaded: %d\n", kwin.loadExclude());
    QObject::connect(&kwin, &KWinScripts::targetGeometry, [&](QRect r, bool vis) {
        std::printf("target %d,%d %dx%d visible=%d\n", r.x(), r.y(), r.width(), r.height(), vis);
        if (vis && !r.isEmpty()) ov.setTarget(r); else ov.hideOverlay();
    });
    if (window) QTimer::singleShot(3000, [&] { std::printf("follow loaded: %d\n", kwin.loadFollow("", QSize())); });
    QTimer frame; QObject::connect(&frame, &QTimer::timeout, [&] {
        if (window && !ov.isVisible() && t.elapsed() < 3500) return;
        QImage img(320, 180, QImage::Format_RGBA8888);
        QPainter p(&img);
        const double ph = t.elapsed() / 1000.0;
        QLinearGradient g(0, 0, 320, 180);
        g.setColorAt(0, QColor::fromHsvF(std::fmod(ph * 0.2, 1.0), 0.8, 0.9));
        g.setColorAt(1, QColor::fromHsvF(std::fmod(ph * 0.2 + 0.5, 1.0), 0.8, 0.9));
        p.fillRect(img.rect(), g); p.setPen(Qt::white); p.drawText(img.rect(), Qt::AlignCenter, "DLSS 5 Live Flow overlay");
        p.end();
        ov.presentImage(img);
    });
    frame.start(16);
    QTimer::singleShot(window ? 40000 : 10000, &app, &QGuiApplication::quit);
    const int rc = app.exec();
    kwin.unloadFollow(); kwin.unloadExclude();
    return rc;
}

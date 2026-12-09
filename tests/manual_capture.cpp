// Manual check: asks the portal for a window (or the screen with --screen), captures for 3 s and
// saves the last frame. A second run with the printed token must not show the KDE dialog.
// Usage: manual_capture <out.png> [--screen] [--token <token>]
#include "PwStream.h"
#include "ScreenCast.h"
#include <QGuiApplication>
#include <QTimer>
#include <cstdio>

int main(int argc, char **argv) {
    QGuiApplication app(argc, argv);
    const QStringList a = app.arguments();
    if (a.size() < 2) { std::fprintf(stderr, "usage: manual_capture <out.png> [--screen] [--token t]\n"); return 1; }
    const auto mode = a.contains("--screen") ? Settings::Mode::Screen : Settings::Mode::Window;
    const int ti = a.indexOf("--token");
    ScreenCast cast; PwStream stream; QImage last; int frames = 0;
    QObject::connect(&cast, &ScreenCast::failed, [&](CaptureError, const QString &m) { std::printf("failed: %s\n", qPrintable(m)); app.exit(2); });
    QObject::connect(&cast, &ScreenCast::ready, [&](int fd, quint32 node, QSize size, QByteArray token) {
        std::printf("node %u size %dx%d token %s\n", node, size.width(), size.height(), token.constData());
        if (!stream.open(fd, node)) { std::puts("pipewire open failed"); app.exit(3); return; }
        QTimer::singleShot(3000, &app, [&] { std::printf("frames %d, last %dx%d\n", frames, last.width(), last.height());
                                              app.exit(last.isNull() ? 4 : (last.save(a[1]) ? 0 : 5)); });
    });
    QObject::connect(&stream, &PwStream::frame, &app, [&](QSharedPointer<QImage> img, quint64) { last = *img; frames++; });
    QObject::connect(&stream, &PwStream::ended, [&] { std::puts("stream ended"); });
    cast.start(mode, ti > 0 ? a.value(ti + 1).toUtf8() : QByteArray());
    return app.exec();
}

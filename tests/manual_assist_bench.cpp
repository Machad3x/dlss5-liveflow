#include "FrameGen.h"
#include "FrameAssist.h"
#include <QGuiApplication>
#include <QElapsedTimer>
#include <cstdio>
int main(int c, char **v) {
    QGuiApplication app(c, v);
    VkCompute vk; QString e; if (!vk.init(&e)) { puts(qPrintable(e)); return 1; }
    FrameAssist fa; if (!fa.init(vk)) return 2;
    FrameGen gen; if (!gen.init(vk)) return 3;
    QImage a(1600, 872, QImage::Format_RGBA8888); a.fill(Qt::gray);
    for (int i = 0; i < 12; i++) {
        QElapsedTimer t; t.start();
        QImage n; QByteArray mv; fa.prepare(a, a.size(), std::nullopt, false, n, mv); double m = t.nsecsElapsed() / 1e6; t.restart();
        QImage g = fa.gain(a, 1.8f); double gm = t.nsecsElapsed() / 1e6;
        t.restart(); const int nf = int(gen.generate(a, 1, 1 / 30.0, false).size()); double fg = t.nsecsElapsed() / 1e6;
        printf("motion %.1f ms (%lld bytes) gain %.1f ms fg x2 %.1f ms (%d frames)\n", m, (long long)mv.size(), gm, fg, nf);
    }
}

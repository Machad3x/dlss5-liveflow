// FG x2 cost per real frame (estimate + prepare + one generated frame + readback), median of 40.
#include "FrameGen.h"
#include "FrameAssist.h"
#include <QGuiApplication>
#include <QElapsedTimer>
#include <algorithm>
#include <cstdio>
int main(int c, char **v) {
    QGuiApplication app(c, v);
    VkCompute vk; QString e; if (!vk.init(&e)) { std::puts(qPrintable(e)); return 1; }
    for (QSize s : {QSize(1600, 860), QSize(1920, 1080), QSize(2560, 1440), QSize(3840, 2160)}) {
        FrameGen gen; if (!gen.init(vk)) return 2;
        QImage a(s, QImage::Format_RGBA8888), b(s, QImage::Format_RGBA8888);
        for (int y = 0; y < s.height(); y++) for (int x = 0; x < s.width(); x++) {
            a.setPixel(x, y, qRgba((x * 7 + y * 3) & 255, (x ^ y) & 255, (x * y) & 255, 255));
            b.setPixel(x, y, qRgba(((x + 6) * 7 + y * 3) & 255, ((x + 6) ^ y) & 255, ((x + 6) * y) & 255, 255));
        }
        std::vector<double> t;
        for (int i = 0; i < 50; i++) {
            QElapsedTimer k; k.start();
            gen.generate(i % 2 ? a : b, 1, 1 / 30.0, i == 0);
            if (i >= 10) t.push_back(k.nsecsElapsed() / 1e6);
        }
        std::sort(t.begin(), t.end());
        std::printf("%dx%d  fg x2  median %.2f ms  p90 %.2f ms\n", s.width(), s.height(), t[t.size() / 2], t[t.size() * 9 / 10]);
    }
}

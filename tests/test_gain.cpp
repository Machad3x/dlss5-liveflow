#include <QtTest>
#include "VkCompute.h"

class TestGain : public QObject {
    Q_OBJECT
    VkCompute vk; bool ok = false;
    QImage run(int in, int net, float gain) {
        QImage a(8, 8, QImage::Format_RGBA8888), b(8, 8, QImage::Format_RGBA8888);
        a.fill(QColor(in, in, in)); b.fill(QColor(net, net, net));
        VkTexture ta, tb, out;
        vk.upload(a, ta); vk.upload(b, tb); vk.createTexture(out, a.size(), VK_FORMAT_R8G8B8A8_UNORM);
        vk.runOnce([&](VkCommandBuffer cb) { vk.applyGain(cb, ta, tb, out, gain); });
        const QImage r = vk.download(out);
        vk.destroyTexture(ta); vk.destroyTexture(tb); vk.destroyTexture(out);
        return r;
    }
private slots:
    void initTestCase() { QString e; ok = vk.init(&e); if (!ok) QSKIP(qPrintable(e)); }
    void gain18() { QCOMPARE(run(100, 120, 1.8f).pixelColor(3, 3).red(), 136); }
    void gain1() { QCOMPARE(run(100, 120, 1.0f).pixelColor(3, 3).red(), 120); }
    void clampHigh() { QCOMPARE(run(200, 250, 3.0f).pixelColor(3, 3).red(), 255); }
    void clampLow() { QCOMPARE(run(50, 10, 3.0f).pixelColor(3, 3).red(), 0); }
    void alphaOpaque() { QCOMPARE(run(100, 120, 1.8f).pixelColor(3, 3).alpha(), 255); }
};
QTEST_MAIN(TestGain)
#include "test_gain.moc"

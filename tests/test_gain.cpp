#include <QtTest>
#include "FrameAssist.h"
#include "SharedMemory.h"
#include "VkCompute.h"
#include <QPainter>
#include <sys/mman.h>
#include <unistd.h>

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
    static QImage noise(QSize s, uint seed) {
        QImage i(s, QImage::Format_RGBA8888);
        for (int y = 0; y < s.height(); y++) for (int x = 0; x < s.width(); x++) i.setPixelColor(x, y, QColor::fromRgb(((x * 7919 + y * 104729 + seed) * 2654435761u) >> 8 | 0xff000000u));
        return i;
    }
    void framesAreReused() {
        VkImage first; { const GpuFrame f = vk.frame({64, 32}); QVERIFY(f); first = f->image; }
        const GpuFrame a = vk.frame({64, 32}), b = vk.frame({64, 32});
        QCOMPARE(a->image, first); QVERIFY(b->image != a->image); // held ones are never handed out
        GpuFrame late;
        { VkCompute other; QString e; QVERIFY(other.init(&e)); late = other.frame({8, 8}); QVERIFY(late); }
        late.reset(); // after its device: nothing to give back
    }
    void sameOnTheCardAndOff() { // the way through textures and the one through images give the same pictures
        FrameAssist fa; QVERIFY(fa.init(vk));
        const QImage cap = noise({64, 48}, 1), net = noise({64, 48}, 2);
        QImage to; QByteArray mv; QVERIFY(fa.prepare(cap, cap.size(), {}, true, to, mv));
        for (float g : {1.0f, 1.8f}) QCOMPARE(vk.download(*fa.gainOnGpu(net, g)), fa.gain(net, g));
        QImage hud(20, 12, QImage::Format_ARGB32_Premultiplied); hud.fill(QColor(14, 17, 14, 215));
        const GpuFrame real = fa.gainOnGpu(net, 1), gen = fa.gainOnGpu(cap, 1);
        QList<GpuFrame> f{gen, real}; fa.drawHud(f, hud, {24, 20});
        QCOMPARE(vk.download(*real), net); // the generator's copy stays clean
        for (int i = 0; i < 2; i++) {
            QImage want = i ? net : cap; { QPainter p(&want); p.drawImage(24, 20, hud); }
            const QImage got = vk.download(*f[i]);
            for (int y = 0; y < got.height(); y++) for (int x = 0; x < got.width(); x++) {
                const QColor a = got.pixelColor(x, y), b = want.pixelColor(x, y);
                QVERIFY(qAbs(a.red() - b.red()) <= 2 && qAbs(a.green() - b.green()) <= 2 && qAbs(a.blue() - b.blue()) <= 2);
            }
        }
    }
    static QImage brighter(QImage i, int by) {
        for (int y = 0; y < i.height(); y++) for (int x = 0; x < i.width(); x++) { const QColor c = i.pixelColor(x, y); i.setPixelColor(x, y, QColor(c.red() + by, c.green() + by, c.blue() + by)); }
        return i;
    }
    static QImage soft(const QImage &i) { return i.scaled(i.size() / 2, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).scaled(i.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_RGBA8888); }
    static QImage midGrey(QSize s) { QImage i = noise(s, 9); for (int y = 0; y < s.height(); y++) for (int x = 0; x < s.width(); x++) { const int v = 90 + qRed(i.pixel(x, y)) / 4; i.setPixelColor(x, y, QColor(v, v, v)); } return i; }
    static double apart(const QImage &a, const QImage &b) {
        double s = 0; for (int y = 0; y < a.height(); y++) for (int x = 0; x < a.width(); x++) s += qAbs(qRed(a.pixel(x, y)) - qRed(b.pixel(x, y)));
        return s / (a.width() * a.height());
    }
    void gainOverSuperResolution() { // the gain is for what the network changed, not for what Super Resolution lost
        FrameAssist fa; QVERIFY(fa.init(vk));
        const QImage cap = midGrey({64, 48});
        QImage to; QByteArray mv; QVERIFY(fa.prepare(cap, {32, 24}, {}, true, to, mv));
        const QImage lifted = fa.gain(brighter(cap, 20), 1.8f), want = brighter(cap, 36);
        QVERIFY2(apart(lifted, want) < 1.5, qPrintable(QString::number(apart(lifted, want))));
        const QImage sr = soft(cap), out = fa.gain(sr, 1.8f); // no change by the network, a softer picture
        QVERIFY(apart(sr, cap) > 5);
        QVERIFY2(apart(out, cap) < apart(sr, cap) * 1.3, // against the capture it was 1.8 times the loss
                  qPrintable(QString("%1 %2").arg(apart(out, cap)).arg(apart(sr, cap))));
        QCOMPARE(vk.download(*fa.gainOnGpu(sr, 1.8f)), out);
        const GpuFrame onCard = vk.frame(sr.size()); vk.upload(sr, *onCard);
        QCOMPARE(vk.download(*fa.gainOnGpu(onCard, 1.8f)), out);
        QCOMPARE(fa.gain(sr, 1.0f), sr);
    }
    void originalDetail() { // a small result: the capture itself, plus the change
        FrameAssist fa; QVERIFY(fa.init(vk));
        const QImage cap = midGrey({64, 48});
        QImage small; QByteArray mv; QVERIFY(fa.prepare(cap, {32, 24}, {}, true, small, mv));
        QCOMPARE(fa.gain(small, 1.8f, false, true), cap); // nothing changed: not a pixel
        const QImage out = fa.gain(brighter(small, 20), 1.0f, false, true);
        QCOMPARE(out.size(), cap.size());
        QVERIFY2(apart(out, brighter(cap, 20)) < 1, qPrintable(QString::number(apart(out, brighter(cap, 20)))));
        QCOMPARE(vk.download(*fa.gainOnGpu(brighter(small, 20), 1.0f, false, true)), out);
        QImage next; QVERIFY(fa.prepare(brighter(cap, 40), {32, 24}, {}, false, next, mv)); // prepared ahead
        QCOMPARE(fa.gain(small, 1.8f, true, true), cap);
    }
    void captureOnTheCard() { // a compositor's dma-buf gives the network the same picture as the capture through memory
        if (!vk.dmaBufModifiers().contains(0)) QSKIP("only a linear image can be written from here, and this driver or test run has none");
        const QImage cap = noise({64, 48}, 5), bgra = cap.convertToFormat(QImage::Format_ARGB32);
        const int fd = memfd_create("dmabuf", 0); // a software Vulkan maps it like the real thing
        QCOMPARE(::write(fd, bgra.constBits(), size_t(bgra.sizeInBytes())), bgra.sizeInBytes());
        auto tex = std::make_shared<VkTexture>();
        QVERIFY(vk.importDmaBuf(*tex, cap.size(), fd, 0, quint32(bgra.bytesPerLine()), 0));
        ::close(fd);
        for (const QSize net : {cap.size(), QSize(40, 30)}) {
            FrameAssist a, b; QVERIFY(a.init(vk) && b.init(vk));
            QImage viaMemory, onCard; QByteArray mv;
            QVERIFY(a.prepare(cap, net, {}, true, viaMemory, mv));
            QVERIFY(b.prepare({}, net, {}, true, onCard, mv, {}, tex));
            QCOMPARE(onCard, viaMemory);
            QImage again; QVERIFY(b.prepare({}, net, {}, true, again, mv)); // a still window after a pause: no buffer to read from
            QCOMPARE(again, viaMemory);
            QCOMPARE(vk.download(*b.gainOnGpu(onCard, 1.8f)), vk.download(*a.gainOnGpu(viaMemory, 1.8f)));
        }
        vk.destroyTexture(*tex);
    }
    void sharedBetweenDevices() { // DLSS FG runs on a device of its own
        VkCompute other; QString e; QVERIFY(other.init(&e));
        VkHostBuffer mine, theirs; SharedMemory m;
        const QImage a = noise({64, 48}, 3), b = noise({64, 48}, 4);
        if (!vk.createSharedBuffer(mine, 64 * 48 * 4, m)) QSKIP("this driver shares no memory");
        QVERIFY(importSharedBuffer(other.physicalDevice(), other.device(), m, &theirs.buffer, &theirs.mem));
        auto send = [](VkCompute &from, const VkHostBuffer &fb, VkCompute &to, const VkHostBuffer &tb, const QImage &img) {
            const GpuFrame s = from.frame(img.size()), d = to.frame(img.size());
            from.upload(img, *s);
            from.runOnce([&](VkCommandBuffer cb) { from.recordToShared(cb, *s, fb); });
            to.runOnce([&](VkCommandBuffer cb) { to.recordFromShared(cb, tb, *d); });
            return to.download(*d);
        };
        QCOMPARE(send(vk, mine, other, theirs, a), a);
        QCOMPARE(send(other, theirs, vk, mine, b), b);
        other.destroyHostBuffer(theirs); vk.destroyHostBuffer(mine);
    }
    void alphaOpaque() { QCOMPARE(run(100, 120, 1.8f).pixelColor(3, 3).alpha(), 255); }
};
QTEST_MAIN(TestGain)
#include "test_gain.moc"

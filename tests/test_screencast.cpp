#include <QtTest>
#include <thread>
#include "PwStream.h"
#include "ScreenCast.h"
#include "KWinScreencast.h"

class TestScreenCast : public QObject {
    Q_OBJECT
private slots:
    void rowsWithinBuffer() {
        QCOMPARE(pwRows(0, 400, 100, 10, 4000), 10);
        QCOMPARE(pwRows(800, 400, 100, 10, 4000), 8);   // the chunk offset eats two rows
        QCOMPARE(pwRows(4000, 400, 100, 10, 4000), 0);
        QCOMPARE(pwRows(0, -400, 100, 10, 4000), 0);    // bottom-up layouts are not handled: no rows
    }
    void helperDyingFallsBack() { // the helper is this executable, and a test does not know --kwin-cast: it exits without an answer
        KWinScreencast k; QSignalSpy un(&k, &KWinScreencast::unavailable), ended(&k, &KWinScreencast::closed);
        k.streamOutput(QGuiApplication::primaryScreen());
        QTRY_COMPARE(un.size(), 1);
        QCOMPARE(ended.size(), 0);
        k.streamOutput(QGuiApplication::primaryScreen()); k.stop(); // stopped on purpose: nothing to fall back from
        QTest::qWait(100);
        QCOMPARE(un.size(), 1);
    }
    void newestFrameOnly() { // a receiver that falls behind gets the last frame, not a queue of them
        PwStream p; QList<int> got;
        connect(&p, &IFrameSource::frame, this, [&](QSharedPointer<QImage> i, quint64) { got << i->width(); });
        auto burst = [&](int from) { std::thread([&] { for (int w = from; w < from + 5; w++) p.deliver(QSharedPointer<QImage>::create(w, 1, QImage::Format_RGBA8888), 0); }).join(); };
        burst(1); QCoreApplication::processEvents(); QCOMPARE(got, QList<int>{5});
        burst(11); QCoreApplication::processEvents(); QCOMPARE(got, (QList<int>{5, 15}));
    }
    void denied() {
        QCOMPARE(parseStartResponse(1, {}).error, CaptureError::Denied);
        QCOMPARE(parseStartResponse(2, {}).error, CaptureError::Denied);
    }
    void started() {
        QVariantMap props{{"size", QSize(1600, 900)}};
        QVariantMap results{{"streams", QVariantList{QVariant::fromValue(QVariantList{42u, props})}}, {"restore_token", "abc"}};
        const ScreenCastReply r = parseStartResponse(0, results);
        QCOMPARE(r.error, CaptureError::None);
        QCOMPARE(r.node, 42u);
        QCOMPARE(r.size, QSize(1600, 900));
        QCOMPARE(r.restoreToken, QByteArray("abc"));
    }
    void noStreams() {
        QCOMPARE(parseStartResponse(0, {}).error, CaptureError::PortalMissing);
    }
    void bgrx() {
        const uchar src[8] = {1, 2, 3, 0, 10, 20, 30, 0};
        uchar dst[8] = {};
        bgrxToRgba(src, dst, 2);
        QCOMPARE(QByteArray((const char *)dst, 8), QByteArray("\x03\x02\x01\xff\x1e\x14\x0a\xff", 8));
    }
};
QTEST_MAIN(TestScreenCast)
#include "test_screencast.moc"

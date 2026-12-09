#include <QtTest>
#include "PwStream.h"
#include "ScreenCast.h"

class TestScreenCast : public QObject {
    Q_OBJECT
private slots:
    void rowsWithinBuffer() {
        QCOMPARE(pwRows(0, 400, 100, 10, 4000), 10);
        QCOMPARE(pwRows(800, 400, 100, 10, 4000), 8);   // the chunk offset eats two rows
        QCOMPARE(pwRows(4000, 400, 100, 10, 4000), 0);
        QCOMPARE(pwRows(0, -400, 100, 10, 4000), 0);    // bottom-up layouts are not handled: no rows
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
QTEST_APPLESS_MAIN(TestScreenCast)
#include "test_screencast.moc"

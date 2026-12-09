#include <QtTest>
#include "lf_protocol.h"

class TestProtocol : public QObject {
    Q_OBJECT
private slots:
    void sizes() {
        QCOMPARE(sizeof(LfHello), size_t(64));
        QCOMPARE(sizeof(LfFrame), size_t(64));
        QCOMPARE(sizeof(LfDone), size_t(64));
        QCOMPARE(sizeof(LfError), size_t(64));
        QCOMPARE(sizeof(LfMsgHeader), size_t(64));
    }
    void layout() {
        QCOMPARE(lf_color_off(0, 1920, 1080), size_t(4096));
        QCOMPARE(lf_out_off(1, 1920, 1080), size_t(4096) + size_t(1920) * 1080 * 12 + size_t(1920) * 1080 * 8);
        QCOMPARE(lf_shm_bytes(1920, 1080), size_t(4096) + 2 * size_t(1920) * 1080 * 12);
    }
};
QTEST_APPLESS_MAIN(TestProtocol)
#include "test_protocol.moc"

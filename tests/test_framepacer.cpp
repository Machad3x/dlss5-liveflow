#include <QtTest>
#include "FramePacer.h"

class TestFramePacer : public QObject {
    Q_OBJECT
    static QList<qint64> run(double realMs, double refreshHz, int multiplier) {
        FramePacer p;
        p.setRefreshNs(qint64(1e9 / refreshHz));
        for (int i = 0; i < 10; i++) p.onRealFrame(qint64(i * realMs * 1e6));
        return p.schedule(multiplier);
    }
    static void spacing(const QList<qint64> &s, double ms) {
        for (int i = 1; i < s.size(); i++) QVERIFY2(qAbs((s[i] - s[i - 1]) / 1e6 - ms) < 0.2, qPrintable(QString("gap %1").arg((s[i] - s[i - 1]) / 1e6)));
    }
private slots:
    void x2At60() { const auto s = run(33.333, 60, 2); QCOMPARE(s.size(), 2); spacing(s, 16.67); }
    void x2JitteryThirty() { const auto s = run(32.0, 60, 2); QCOMPARE(s.size(), 2); spacing(s, 16.0); } // a "30 FPS" source a bit fast
    void x6CappedByRefresh() { const auto s = run(33.333, 60, 6); QCOMPARE(s.size(), 2); spacing(s, 16.67); }
    void x4At300() { const auto s = run(16.667, 300, 4); QCOMPARE(s.size(), 4); spacing(s, 4.17); }
    void startsAtArrival() { const auto s = run(33.333, 60, 2); QCOMPARE(s.first(), qint64(9 * 33.333 * 1e6)); }
    void stallShowsAtOnce() { // a window still for 10 s, then one frame: it must not wait for a "10 s interval"
        FramePacer p; p.setRefreshNs(16666667);
        qint64 t = 0;
        for (int i = 0; i < 10; i++, t += 33333333) p.onRealFrame(t);
        t += 10000000000; p.onRealFrame(t);
        QCOMPARE(p.schedule(2), QList<qint64>{t});
        t += 33333333; p.onRealFrame(t); // and the pace is the one from before the pause
        QCOMPARE(p.schedule(2).size(), 2);
        QVERIFY(p.schedule(2).last() - t < 20000000);
    }
    void noHistoryOneFrame() { FramePacer p; p.setRefreshNs(16666667); p.onRealFrame(0); QCOMPARE(p.schedule(4).size(), 1); }
};
QTEST_GUILESS_MAIN(TestFramePacer)
#include "test_framepacer.moc"

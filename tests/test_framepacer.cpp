#include <QtTest>
#include "FramePacer.h"

class TestFramePacer : public QObject {
    Q_OBJECT
    static QList<qint64> run(double realMs, double refreshHz, int multiplier) {
        FramePacer p;
        p.setRefreshNs(qint64(1e9 / refreshHz));
        for (int i = 0; i < 10; i++) p.onRealFrame(qint64(i * realMs * 1e6));
        return p.schedule(p.frames(multiplier), qint64(9 * realMs * 1e6));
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
        QCOMPARE(p.schedule(p.frames(2), t), QList<qint64>{t});
        t += 33333333; p.onRealFrame(t); // and the pace is the one from before the pause
        QCOMPARE(p.frames(2), 2);
        QVERIFY(p.schedule(2, t).last() - t < 20000000);
    }
    void noHistoryOneFrame() { FramePacer p; p.setRefreshNs(16666667); p.onRealFrame(0); QCOMPARE(p.frames(4), 1); }
    void startsWhenReady() { // 20 ms to make the frames: none is due before that, and a quicker one keeps the pace
        FramePacer p; p.setRefreshNs(4166667);
        QList<qint64> s;
        for (qint64 t = 0; t < 1000000000; t += 40000000) { p.onRealFrame(t); if (const int n = p.frames(2); n > 1) s = p.schedule(n, t + 20000000); }
        QCOMPARE(s, (QList<qint64>{980000000, 1000000000}));
        p.onRealFrame(1000000000); s = p.schedule(2, 1012000000); // ready 8 ms sooner
        QCOMPARE(s.first(), qint64(1019000000)); QCOMPARE(s.last() - s.first(), qint64(20000000));
    }
    void slowFirstFrameForgotten() { // seconds of shader building do not delay what follows by more than an interval
        FramePacer p; p.setRefreshNs(4166667);
        p.onRealFrame(0); p.onRealFrame(40000000); p.schedule(2, 3040000000);
        p.onRealFrame(80000000); QVERIFY(p.schedule(2, 85000000).first() <= 120000000);
    }
};
QTEST_GUILESS_MAIN(TestFramePacer)
#include "test_framepacer.moc"

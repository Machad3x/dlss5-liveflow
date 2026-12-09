#include <QtTest>
#include "Looks.h"

class TestLooks : public QObject {
    Q_OBJECT
private slots:
    void natural() {
        const auto &l = looks()[1];
        QCOMPARE(l.first, QString("Natural"));
        QCOMPARE(l.second.style, 1);
        QCOMPARE(l.second.intensity, 1.00f);
        QCOMPARE(l.second.localTone, 0.50f);
        QCOMPARE(l.second.localStructure, 1.00f);
        QCOMPARE(l.second.skinStructure, -1.0f);
    }
    void extreme() {
        const auto &l = looks()[3];
        QCOMPARE(l.second.style, 2);
        QCOMPARE(l.second.localTone, 1.50f);
        QCOMPARE(l.second.skinStructure, 1.5f);
    }
    void clamp() {
        LookParams p = looks()[1].second;
        p.intensity = 5; p.localTone = -1; p.skinStructure = 9;
        const LookParams c = clampParams(p);
        QCOMPARE(c.intensity, 3.0f);
        QCOMPARE(c.localTone, 0.0f);
        QCOMPARE(c.skinStructure, 2.5f);
    }
};
QTEST_APPLESS_MAIN(TestLooks)
#include "test_looks.moc"

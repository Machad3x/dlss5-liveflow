#include <QtTest>
#include <QTemporaryDir>
#include "Settings.h"

class TestSettings : public QObject {
    Q_OBJECT
private slots:
    void netScale() {
        Settings s; QCOMPARE(s.netScale(), 100); // Upscaling off: the network runs at full size
        s.upscaler = true; QCOMPARE(s.netScale(), 67);
        s.resScale = 50; QCOMPARE(s.netScale(), 50);
        QTemporaryDir d; s.resScale = 33; s.save(d.filePath("ns.json")); QCOMPARE(Settings::load(d.filePath("ns.json")).netScale(), 33);
    }
    void defaults() {
        const Settings s;
        QCOMPARE(s.look, QString("Natural"));
        QCOMPARE(s.params.intensity, 1.8f);
        QCOMPARE(s.mode, Settings::Mode::Window);
        QCOMPARE(s.fgEnabled, false);
        QCOMPARE(s.fgMultiplier, 2);
    }
    void roundTrip() {
        QTemporaryDir d; const QString p = d.filePath("sub/settings.json");
        Settings s; s.look = "Custom"; s.params.localTone = 1.25f; s.mode = Settings::Mode::Screen;
        s.fgEnabled = true; s.fgMultiplier = 4; s.passes = 3; s.dllPath = "/x/y.dll"; s.winePath = "/w"; s.restoreToken = QByteArray("\x01\x02tok", 5);
        QVERIFY(s.save(p));
        const Settings t = Settings::load(p);
        QCOMPARE(t.look, s.look); QCOMPARE(t.params.localTone, 1.25f); QCOMPARE(t.mode, s.mode);
        QCOMPARE(t.fgEnabled, true); QCOMPARE(t.fgMultiplier, 4); QCOMPARE(t.passes, 3); QCOMPARE(t.dllPath, s.dllPath);
        QCOMPARE(t.winePath, s.winePath); QCOMPARE(t.restoreToken, s.restoreToken);
    }
    void corruptFile() {
        QTemporaryDir d; const QString p = d.filePath("settings.json");
        QFile f(p); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("{lixo"); f.close();
        const Settings t = Settings::load(p);
        QCOMPARE(t.look, QString("Natural")); QCOMPARE(t.params.intensity, 1.8f);
    }
    void passesClamp() {
        QTemporaryDir d; const QString p = d.filePath("settings.json");
        QFile f(p); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("{\"passes\": 9}"); f.close();
        QCOMPARE(Settings::load(p).passes, 3);
        QCOMPARE(Settings().passes, 1);
    }
    void multiplierClamp() {
        QTemporaryDir d; const QString p = d.filePath("settings.json");
        QFile f(p); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("{\"fgMultiplier\": 9}"); f.close();
        QCOMPARE(Settings::load(p).fgMultiplier, 6);
    }
};
QTEST_APPLESS_MAIN(TestSettings)
#include "test_settings.moc"

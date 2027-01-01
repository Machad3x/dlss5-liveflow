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
    void dlssFgInAProfile() { // the app has to start ready for it (dlssg-open)
        Settings s; QVERIFY(!s.usesDlssFg());
        Settings g; g.fgEngine = "dlss"; s.games["a"] = g.gameProfile(); QVERIFY(!s.usesDlssFg()); // chosen, but off
        g.fgEnabled = true; s.games["b"] = g.gameProfile(); QVERIFY(s.usesDlssFg());
    }
    void anrEngines() {
        Settings s; QVERIFY(!s.dlssSr()); s.upscaler = true; QVERIFY(s.dlssSr()); s.srEngine = "detail"; QVERIFY(!s.dlssSr());
        s.srEngine = "anr"; s.fgEngine = "anr"; QVERIFY(!s.dlssSr()); QCOMPARE(s.netScale(), 67);
        QTemporaryDir d; s.save(d.filePath("a.json"));
        const Settings t = Settings::load(d.filePath("a.json")); QCOMPARE(t.srEngine, QString("anr")); QCOMPARE(t.fgEngine, QString("anr"));
        Settings u; u.applyGameProfile(s.gameProfile()); QCOMPARE(u.srEngine, QString("anr"));
        u.applyGameProfile({{"srEngine", "x"}}); QCOMPARE(u.srEngine, QString("dlss"));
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
        s.fgEnabled = true; s.fgMultiplier = 4; s.passes = 3; s.dllPath = "/x/y.dll"; s.winePath = "/w"; s.protonPath = "/p"; s.closeToTray = false; s.restoreToken = QByteArray("\x01\x02tok", 5);
        QVERIFY(s.save(p));
        const Settings t = Settings::load(p);
        QCOMPARE(t.look, s.look); QCOMPARE(t.params.localTone, 1.25f); QCOMPARE(t.mode, s.mode);
        QCOMPARE(t.fgEnabled, true); QCOMPARE(t.fgMultiplier, 4); QCOMPARE(t.passes, 3); QCOMPARE(t.dllPath, s.dllPath);
        QCOMPARE(t.winePath, s.winePath); QCOMPARE(t.protonPath, s.protonPath); QVERIFY(!t.closeToTray); QCOMPARE(t.restoreToken, s.restoreToken);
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
    void hudFlags() {
        QTemporaryDir d; const QString p = d.filePath("settings.json");
        Settings s; s.hudNet = true; s.hudLatency = true; QVERIFY(s.hudOn());
        QVERIFY(s.save(p));
        const Settings t = Settings::load(p);
        QCOMPARE(t.hudNet, true); QCOMPARE(t.hudLatency, true); QCOMPARE(t.hudFps, false);
        // a file from before the HUD card: the old single "hud" becomes hudFps
        QFile f(p); QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(R"({"hud":true})"); f.close();
        const Settings l = Settings::load(p);
        QCOMPARE(l.hudFps, true); QCOMPARE(l.hudNet, false); QVERIFY(l.hudOn());
    }
    void hudGlobalSwitch() {
        QTemporaryDir d; const QString p = d.filePath("settings.json");
        Settings s; QVERIFY(s.hudEnabled); QVERIFY(!s.hudOn()); // on, but no stat chosen yet
        s.hudNet = true; QVERIFY(s.hudOn());
        s.hudEnabled = false; QVERIFY(!s.hudOn());
        QVERIFY(s.save(p));
        const Settings t = Settings::load(p);
        QCOMPARE(t.hudEnabled, false); QCOMPARE(t.hudNet, true); // the choice of stats is kept
        // a file from before the switch keeps showing its HUD
        QFile f(p); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(R"({"hudFps":true})"); f.close();
        QVERIFY(Settings::load(p).hudOn());
    }
    void gameProfiles() {
        QTemporaryDir d; const QString p = d.filePath("settings.json");
        Settings s; s.look = "Strong / Cinematic"; s.fgEnabled = true; s.fgMultiplier = 4; s.resScale = 50;
        s.games["celeste"] = s.gameProfile();
        s.dllPath = "/x/y.dll"; s.restoreToken = QByteArray("tok", 3); // machine-level: never in a profile
        QVERIFY(s.save(p));
        const Settings t = Settings::load(p);
        QCOMPARE(t.games.size(), 1); QVERIFY(t.games.contains("celeste"));
        QCOMPARE(t.dllPath, s.dllPath); QCOMPARE(t.restoreToken, s.restoreToken);
        Settings u = t;
        u.applyGameProfile(t.games["celeste"]);
        QCOMPARE(u.look, QString("Strong / Cinematic"));
        QCOMPARE(u.fgEnabled, true); QCOMPARE(u.fgMultiplier, 4); QCOMPARE(u.resScale, 50);
        QCOMPARE(u.dllPath, s.dllPath); QCOMPARE(u.restoreToken, s.restoreToken); // absent keys keep their value
    }
    void dllOriginAndAutoGpu() {
        QTemporaryDir d; const QString p = d.filePath("settings.json");
        Settings s; s.dllOrigin = "downloaded"; s.autoGpu = false;
        QVERIFY(s.save(p));
        const Settings t = Settings::load(p);
        QCOMPARE(t.dllOrigin, QString("downloaded")); QCOMPARE(t.autoGpu, false);
        QVERIFY(Settings().autoGpu); // on by default
    }
    void cliSelection() {
        QTemporaryDir d; const QString p = d.filePath("settings.json");
        Settings s; s.look = "Natural"; s.fgEnabled = true; s.games["foo"] = s.gameProfile();
        QVERIFY(s.save(p));
        Settings u = Settings::load(p);
        u.applyCliSelection("Faithful", QString());
        QCOMPARE(u.look, QString("Faithful"));
        u.applyCliSelection("Not a look", QString()); // unknown: kept
        QCOMPARE(u.look, QString("Faithful"));
        u.applyCliSelection(QString(), "foo");
        QCOMPARE(u.look, QString("Natural")); QCOMPARE(u.fgEnabled, true);
        u.applyCliSelection(QString(), "nope"); // unknown game: kept
        QCOMPARE(u.look, QString("Natural"));
    }
};
QTEST_APPLESS_MAIN(TestSettings)
#include "test_settings.moc"

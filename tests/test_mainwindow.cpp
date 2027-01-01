#include <QtTest>
#include "MainWindow.h"
#include "SetupWizard.h"
#include "WorkerClient.h"
#include "Style.h"
#include "AboutDialog.h"
#include "Language.h"
#include "Desktop.h"
#include <QDir>
#include <QMenu>
#include <QToolButton>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSlider>
#include <QTemporaryDir>

class TestMainWindow : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QString file() const { return dir.filePath("settings.json"); }
private slots:
    void menuLanguageAndAbout() {
        LiveFlow lf; MainWindow w(&lf, file());
        auto *b = w.findChild<QToolButton *>("appMenu");
        QVERIFY(b && b->menu());
        QStringList texts;
        for (QAction *a : b->menu()->actions()) texts << a->text();
        QCOMPARE(texts, QStringList({"Save preset for this game", "Remove this game's preset", "About"}));
        auto *lang = w.findChild<QComboBox *>("language"); // on the settings page
        QCOMPARE(lang->count(), int(languages().size()));
        QCOMPARE(lang->currentData().toString(), QString("en")); // English by default
        QSignalSpy asked(&w, &MainWindow::languageRequested);
        lang->setCurrentIndex(1);
        QCOMPARE(asked.size(), 1); QCOMPARE(asked[0][0].toString(), QString("pt_BR"));
        QCOMPARE(Settings::load(file()).language, QString("pt_BR"));
        b->menu()->actions()[2]->trigger(); // About: a modal dialog in front of the window
        auto *about = w.findChild<AboutDialog *>();
        QVERIFY(about); QVERIFY(about->isModal()); QCOMPARE(about->parentWidget(), &w);
        QVERIFY(about->findChild<QLabel *>("aboutLinks")->text().contains(AboutDialog::kRepo));
        QVERIFY(!about->findChild<QLabel *>("aboutLogo")->pixmap().isNull());
        about->close();
        Settings s = Settings::load(file()); s.language = "en"; s.save(file());
    }
    void monitorChoice() { // whole screen: a monitor, Auto (the primary) first; window mode shows Change window instead
        LiveFlow lf; MainWindow w(&lf, file()); w.showPage(MainWindow::Capture); w.show();
        auto *mon = w.findChild<QComboBox *>("monitor");
        QVERIFY(mon);
        QCOMPARE(mon->itemData(0).toString(), QString()); // Auto
        QCOMPARE(mon->count(), 1 + int(QGuiApplication::screens().size()));
        w.findChild<QComboBox *>("mode")->setCurrentIndex(1);
        QVERIFY(w.findChild<QWidget *>("monitorField")->isVisible());
        QVERIFY(!w.findChild<QPushButton *>("changeWindow")->isVisible());
        mon->setCurrentIndex(1);
        QCOMPARE(Settings::load(file()).monitor, QGuiApplication::screens()[0]->name());
        QCOMPARE(captureScreen(Settings::load(file()).monitor), QGuiApplication::screens()[0]);
        QCOMPARE(captureScreen(""), QGuiApplication::primaryScreen());
        QCOMPARE(captureScreen("gone"), QGuiApplication::primaryScreen());
        w.findChild<QComboBox *>("mode")->setCurrentIndex(0);
        QVERIFY(!w.findChild<QWidget *>("monitorField")->isVisible());
        Settings s = Settings::load(file()); s.monitor.clear(); s.mode = Settings::Mode::Window; s.save(file());
    }
    void wineAndSrDownload() { // the Wine/Proton choice and DLSS SR's download are always at hand
        LiveFlow lf; MainWindow w(&lf, file());
        auto *wine = w.findChild<QComboBox *>("wine");
        QVERIFY(wine);
        if (wine->count() > 1) {
            wine->setCurrentIndex(1);
            QCOMPARE(Settings::load(file()).winePath, wine->itemData(1).toString());
        }
        auto *dl = w.findChild<QPushButton *>("srDownload");
        QVERIFY(dl && dl->isEnabled());
        QVERIFY(dl->text() == "Download" || dl->text() == "Update");
        QVERIFY(w.findChild<QLabel *>("srInfo")->text().startsWith("DLSS Super Resolution"));
        for (int i = 0; i < wine->count(); i++) QVERIFY(!wine->itemText(i).contains("DLSS SR"));
    }
    void nativeOrProton() { // two made-up Protons and, when this build has it, the way without one
        const QByteArray home = qgetenv("HOME");
        QTemporaryDir h; qputenv("HOME", h.path().toLocal8Bit());
        const QString tools = h.filePath(".local/share/Steam/compatibilitytools.d/");
        auto proton = [&](const QString &name) {
            const QString bin = tools + name + "/files/bin/wine";
            QDir().mkpath(QFileInfo(bin).absolutePath());
            QFile f(bin); if (f.open(QIODevice::WriteOnly)) f.write("#!/bin/sh\n");
            f.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
            return bin;
        };
        const QString a = proton("Proton-A"), b = proton("Proton-B"), f = h.filePath("s.json");
        {
            LiveFlow lf; MainWindow w(&lf, f, h.filePath("ngx")); w.showPage(MainWindow::Preferences); w.show();
            auto *wine = w.findChild<QComboBox *>("wine"); auto *note = w.findChild<QLabel *>("wineNote");
            auto *with = w.findChild<QAbstractButton *>("runWine"), *native = w.findChild<QAbstractButton *>("runNative");
            QCOMPARE(wine->currentData().toString(), a); QVERIFY(with->isChecked()); QVERIFY(note->isHidden());
            QVERIFY(wine->findData(kNativeRunner) < 0); // a choice of its own, not one more Wine
            wine->setCurrentIndex(wine->findData(b));
            QCOMPARE(Settings::load(f).winePath, b);
            QCOMPARE(native->isEnabled(), !nativeWorkerPath().isEmpty());
            if (native->isEnabled()) {
                native->click();
                QCOMPARE(Settings::load(f).winePath, QString(kNativeRunner)); QVERIFY(!wine->isEnabled());
                QCOMPARE(wine->currentData().toString(), b);
                with->click(); // back to the same Proton
                QCOMPARE(Settings::load(f).winePath, b); QVERIFY(wine->isEnabled());
            }
            proton("Proton-C"); // installed while the app is open
            w.showPage(MainWindow::Home); w.showPage(MainWindow::Preferences);
            QVERIFY(wine->findText("Proton-C") >= 0); QCOMPARE(wine->currentData().toString(), b);
        }
        QDir(tools + "Proton-B").removeRecursively();
        {
            LiveFlow lf; MainWindow w(&lf, f, h.filePath("ngx"));
            QVERIFY(w.findChild<QComboBox *>("wine")->currentText().contains("not found"));
            QVERIFY(w.findChild<QLabel *>("wineNote")->text().contains("Proton-A")); // says which one stands in
        }
        qputenv("HOME", home);
    }
    void noticeOnEveryPage() {
        LiveFlow lf; MainWindow w(&lf, dir.filePath("notice.json")); w.show();
        auto *n = w.findChild<QLabel *>("notice"); QVERIFY(!n->isVisible());
        emit lf.notice("Not as asked");
        QVERIFY(n->isVisible()); QCOMPARE(n->text(), QString("Not as asked")); // on the home page
        emit lf.stateChanged(LiveFlow::State::Off, {});
        QVERIFY(!n->isVisible());
    }
    void maximizedComesBackMaximized() {
        LiveFlow lf; MainWindow w(&lf, dir.filePath("max.json")); w.showMaximized();
        w.hide(); w.bringUp();
        QVERIFY(w.isVisible()); QVERIFY(w.isMaximized());
    }
    void removingThePresetInUse() {
        const QString f = dir.filePath("inuse.json");
        { Settings s; s.autoGpu = false; Settings g = s; g.passes = 3; s.games["a"] = g.gameProfile(); s.save(f); }
        LiveFlow lf; MainWindow w(&lf, f);
        w.applyGamePreset("a"); QCOMPARE(lf.passes(), 3);
        w.findChild<QPushButton *>("removeGame")->click();
        QCOMPARE(lf.passes(), 1); QCOMPARE(Settings::load(f).passes, 1); QVERIFY(Settings::load(f).games.isEmpty());
    }
    void gamePresetsListed() {
        const QString f = dir.filePath("games.json");
        { Settings s; s.games["gta6"] = s.gameProfile(); s.games["witcher3"] = s.gameProfile(); s.save(f); }
        LiveFlow lf; MainWindow w(&lf, f, dir.filePath("ngx-g"));
        auto remove = [&] { QList<QPushButton *> l; for (auto *b : w.findChildren<QPushButton *>("removeGame")) if (!b->parentWidget()->isHidden()) l << b; return l; };
        QCOMPARE(remove().size(), 2);
        remove()[0]->click();
        QCOMPARE(Settings::load(f).games.keys(), QStringList("witcher3")); QCOMPARE(remove().size(), 1);
    }
    void autostartAndPrefix() {
        const QString f = dir.filePath("autostart/app.desktop");
        QVERIFY(!autostartOn(f)); QVERIFY(setAutostart(true, f)); QVERIFY(autostartOn(f));
        QFile file(f); QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(file.readAll().contains(("Exec=\"" + QCoreApplication::applicationFilePath() + "\" --tray\n").toUtf8()));
        QVERIFY(setAutostart(false, f)); QVERIFY(!autostartOn(f)); QVERIFY(setAutostart(false, f));
        // the prefix goes, and what its links point at stays
        const QString prefix = dir.filePath("prefix"), outside = dir.filePath("outside");
        QVERIFY(QDir().mkpath(prefix + "/dosdevices")); QVERIFY(QDir().mkpath(outside + "/keep")); QVERIFY(QFile::link(outside, prefix + "/dosdevices/z:"));
        QVERIFY(discardPrefix(prefix)); QVERIFY(!QFileInfo::exists(prefix));
        QTRY_VERIFY(QDir(dir.path()).entryList({"prefix.old-*"}, QDir::Dirs).isEmpty());
        QVERIFY(QFileInfo::exists(outside + "/keep"));
        const QString r = systemReport("Proton-A", "310.9.16", {});
        QVERIFY(r.contains("Proton-A") && r.contains("310.9.16") && !r.contains(QDir::homePath() + "/"));
    }
    void srChoicesAligned() { // Resolution and SR model start at the same x, in both languages
        for (const char *code : {"en", "pt_BR"}) {
            QVERIFY(applyLanguage(code));
            LiveFlow lf; MainWindow w(&lf, file()); w.resize(1280, 800); w.showPage(MainWindow::SuperRes); w.show();
            QVERIFY(QTest::qWaitForWindowExposed(&w));
            auto *res = w.findChild<QComboBox *>("resScale"); auto *sr = w.findChild<QComboBox *>("srModel");
            QCOMPARE(res->mapTo(&w, QPoint()).x(), sr->mapTo(&w, QPoint()).x());
        }
        applyLanguage("en");
    }
    void portugueseTranslation() {
        QVERIFY(applyLanguage("pt_BR"));
        { LiveFlow lf; MainWindow w(&lf, file());
          QCOMPARE(w.findChild<QPushButton *>("onOff")->text(), QString("Ligar"));
          QCOMPARE(w.findChild<QComboBox *>("style")->itemText(0), QString("Padrão")); }
        QVERIFY(applyLanguage("en"));
        LiveFlow lf; MainWindow w(&lf, file());
        QCOMPARE(w.findChild<QPushButton *>("onOff")->text(), QString("Turn on"));
    }
    void chineseTranslation() {
        QVERIFY(applyLanguage("zh_CN"));
        { LiveFlow lf; MainWindow w(&lf, file());
          QCOMPARE(w.findChild<QPushButton *>("onOff")->text(), QString::fromUtf8("开启"));
          QCOMPARE(w.findChild<QComboBox *>("style")->itemText(0), QString::fromUtf8("默认")); }
        QVERIFY(applyLanguage("en"));
    }
    void lookAppliesParams() {
        LiveFlow lf; MainWindow w(&lf, file());
        auto *look = w.findChild<Choices *>("look"), *home = w.findChild<Choices *>("homeLook");
        look->button(look->findData("Strong / Cinematic"))->click();
        QCOMPARE(home->currentIndex(), look->currentIndex()); // the home page shows the same
        QCOMPARE(w.findChild<QSlider *>("intensity")->value(), 100);
        QCOMPARE(w.findChild<QSlider *>("localTone")->value(), 90);
        QCOMPARE(w.findChild<QSlider *>("localStructure")->value(), 150);
        QCOMPARE(w.findChild<QSlider *>("skinStructure")->value(), 100);
        QCOMPARE(lf.params().style, 2);
    }
    void sliderMakesCustom() {
        LiveFlow lf; MainWindow w(&lf, file());
        w.findChild<QSlider *>("intensity")->setValue(150);
        QCOMPARE(w.findChild<Choices *>("look")->currentIndex(), -1); // no look is pressed
        QCOMPARE(w.findChild<StageBar *>("bar2")->value(), QString("Custom"));
        QCOMPARE(lf.params().intensity, 1.5f);
    }
    void sliderSavedOnceItRests() {
        const QString f = dir.filePath("slide.json");
        { LiveFlow lf; MainWindow w(&lf, f, dir.filePath("ngx-sl"));
          auto *s = w.findChild<QSlider *>("intensity");
          s->setValue(120); s->setValue(130);
          QVERIFY(Settings::load(f).params.intensity != 1.3f); // not on every step
          QTRY_COMPARE(Settings::load(f).params.intensity, 1.3f);
          s->setValue(140); }
        QCOMPARE(Settings::load(f).params.intensity, 1.4f); // closed right after: not lost
    }
    void screenModeWarns() {
        LiveFlow lf; MainWindow w(&lf, file()); w.showPage(MainWindow::Capture); w.show();
        auto *warn = w.findChild<QLabel *>("screenWarning");
        QVERIFY(!warn->isVisible());
        w.findChild<QComboBox *>("mode")->setCurrentIndex(1);
        QVERIFY(warn->isVisible());
        QVERIFY(warn->text().contains("Sunshine/OBS"));
    }
    void persists() {
        { LiveFlow lf; MainWindow w(&lf, file()); w.findChild<QComboBox *>("fgMultiplier")->setCurrentText("x4"); }
        QFile f(file()); QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(f.readAll().contains("\"fgMultiplier\": 4"));
    }
    void passesLive() {
        LiveFlow lf; MainWindow w(&lf, file());
        auto *passes = w.findChild<QComboBox *>("passes");
        QCOMPARE(passes->count(), 3);
        passes->setCurrentText("2x");
        QCOMPARE(lf.passes(), 2);
        QFile f(file()); QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(f.readAll().contains("\"passes\": 2"));
    }
    void gameProfileStaysWithItsGame() {
        struct Src : IFrameSource { void close() override {} } src;
        struct Net : INetWorker { bool busy() const override { return false; } void stop() override {}
            bool submit(const QImage &, const QByteArray &, const LfNetParams &, bool, QSize, QPointF) override { return false; } } net;
        struct Ov : IOverlay { void presentImage(const QImage &) override {} void hideOverlay() override {} void setTarget(QRect) override {} } ov;
        const QString f = dir.filePath("games.json");
        { Settings s; s.params.intensity = 1.0f; s.model = 0;
          Settings g = s; g.params.intensity = 3.0f; g.model = 1; g.passes = 3; g.upscaler = true; s.games["a"] = g.gameProfile();
          g.params.intensity = 2.0f; g.passes = 1; s.games["c"] = g.gameProfile(); s.autoGpu = true; s.save(f); }
        LiveFlow lf; MainWindow w(&lf, f, dir.filePath("ngx-g"));
        auto capture = [&](const QString &cls) { lf.run(&src, &net, &ov); emit lf.targetClass(cls); lf.stop(); };
        auto *res = w.findChild<QComboBox *>("resScale");
        capture("a");
        QCOMPARE(lf.params().intensity, 3.0f); QCOMPARE(lf.passes(), 3); QVERIFY(res->isEnabled());
        w.findChild<QCheckBox *>("hudFps")->setChecked(true); // the user's own change, saved with the global settings
        QVERIFY(Settings::load(f).autoGpu); QCOMPARE(Settings::load(f).params.intensity, 1.0f);
        capture("c");
        QCOMPARE(lf.params().intensity, 2.0f); QCOMPARE(lf.passes(), 1);
        capture("b"); // no profile: back to the user's settings
        QCOMPARE(lf.params().intensity, 1.0f); QVERIFY(!res->isEnabled());
        QCOMPARE(w.findChild<QComboBox *>("model")->currentIndex(), 0);
        QVERIFY(w.findChild<QCheckBox *>("autoGpu")->isChecked()); QVERIFY(w.findChild<QCheckBox *>("hudFps")->isChecked());
        w.applyGamePreset("a"); // --game: not tied to the captured window
        capture("d");
        QCOMPARE(lf.params().intensity, 3.0f);
    }
    void hudGlobalSwitch() {
        const QString f = dir.filePath("hud.json");
        LiveFlow lf; MainWindow w(&lf, f, dir.filePath("ngx-hud")); w.resize(1280, 800); w.showPage(MainWindow::Display); w.show();
        auto *hud = w.findChild<QCheckBox *>("hud"); auto *fps = w.findChild<QCheckBox *>("hudFps");
        QVERIFY(hud && hud->isChecked()); QVERIFY(fps->isEnabled());
        fps->setChecked(true);
        QVERIFY(Settings::load(f).hudOn());
        hud->setChecked(false);
        for (const char *n : {"hudFps", "hudFrameTime", "hudNet", "hudLatency"}) QVERIFY(!w.findChild<QCheckBox *>(n)->isEnabled());
        QVERIFY(fps->isChecked()); // kept for when the HUD comes back
        QVERIFY(!Settings::load(f).hudOn()); QVERIFY(Settings::load(f).hudFps);
        hud->setChecked(true);
        QVERIFY(fps->isEnabled()); QVERIFY(Settings::load(f).hudOn());
        // two columns: FPS and Frame time share a row, DLSS time is under FPS
        QCoreApplication::processEvents();
        auto at = [&](const char *n) { auto *t = w.findChild<QCheckBox *>(n); return t->mapTo(&w, QPoint()); };
        QCOMPARE(at("hudFps").y(), at("hudFrameTime").y()); QVERIFY(at("hudFps").x() < at("hudFrameTime").x());
        QCOMPARE(at("hudNet").x(), at("hudFps").x()); QVERIFY(at("hudNet").y() > at("hudFps").y());
        QVERIFY(at("hud").y() < at("hudFps").y()); // the global switch has a row of its own, above the stats
    }
    void upscalingChoice() {
        { Settings s; s.upscaler = true; s.resScale = 50; s.autoGpu = false; s.save(file()); }
        LiveFlow lf; MainWindow w(&lf, file(), dir.filePath("ngx-up"));
        auto *up = w.findChild<QCheckBox *>("upscaler");
        auto *res = w.findChild<QComboBox *>("resScale");
        QVERIFY(up && res);
        QCOMPARE(res->count(), 5);
        { Settings off; off.upscaler = false; off.autoGpu = false; off.save(dir.filePath("off.json"));
          LiveFlow lf2; MainWindow w2(&lf2, dir.filePath("off.json"), dir.filePath("ngx-up"));
          auto *r2 = w2.findChild<QComboBox *>("resScale");
          for (QLabel *l : w2.findChildren<QLabel *>()) if (l->buddy() == r2) QVERIFY(!l->isEnabled()); } // greyed from the start // Ultra Performance, Performance, Equilibrado, Qualidade, DLAA
        QVERIFY(up->isChecked()); QVERIFY(res->isEnabled());
        QCOMPARE(res->currentData().toInt(), 50);
        res->setCurrentIndex(4);
        QCOMPARE(Settings::load(file()).resScale, 100); // DLAA through DLSS SR
        res->setCurrentIndex(0);
        QCOMPARE(Settings::load(file()).resScale, 33);
        auto *sm = w.findChild<QComboBox *>("srModel");
        QVERIFY(sm); QCOMPARE(sm->count(), 5); QVERIFY(sm->isEnabled());
        QCOMPARE(sm->itemData(4).toInt(), 13); // preset M
        sm->setCurrentIndex(4);
        QCOMPARE(Settings::load(file()).srPreset, 13);
        up->setChecked(false);
        QVERIFY(!res->isEnabled()); QVERIFY(!sm->isEnabled());
        QCOMPARE(res->currentData().toInt(), 100); // off shows DLAA (100%)
        bool labelled = false;
        for (QLabel *l : w.findChildren<QLabel *>()) if (l->buddy() == res) { QVERIFY(!l->isEnabled()); labelled = true; }
        QVERIFY(labelled);
        QCOMPARE(Settings::load(file()).resScale, 33); // the choice for when it comes back on
        const Settings s = Settings::load(file());
        QVERIFY(!s.upscaler); QCOMPARE(s.netScale(), 100);
    }
    void anrSuperRes() {
        const QString f = dir.filePath("anr.json");
        { Settings s; s.upscaler = false; s.autoGpu = false; s.save(f); }
        LiveFlow lf; MainWindow w(&lf, f, dir.filePath("ngx-anr"));
        auto *engine = w.findChild<QComboBox *>("srEngine");
        engine->setCurrentIndex(engine->findData("anr")); // off: only the choice, nothing is downloaded
        QCOMPARE(Settings::load(f).srEngine, QString("anr"));
        QVERIFY(w.findChild<QLabel *>("srInfo")->text().startsWith("ANR SDK"));
        { Settings s; s.upscaler = true; s.srEngine = "anr"; s.autoGpu = false; s.save(f); }
        LiveFlow lf2; MainWindow w2(&lf2, f, dir.filePath("ngx-anr"));
        QCOMPARE(w2.findChild<QComboBox *>("srEngine")->currentData().toString(), QString("anr"));
        QVERIFY(w2.findChild<QComboBox *>("resScale")->isEnabled());
        QVERIFY(!w2.findChild<QComboBox *>("srModel")->isEnabled()); // DLSS's models
    }
    void originalDetail() { // nothing to download: it turns on right away
        const QString f = dir.filePath("detail.json");
        { Settings s; s.upscaler = true; s.srEngine = "anr"; s.autoGpu = false; s.save(f); }
        LiveFlow lf; MainWindow w(&lf, f, dir.filePath("ngx-detail"));
        auto *engine = w.findChild<QComboBox *>("srEngine");
        engine->setCurrentIndex(engine->findData("detail"));
        QCOMPARE(Settings::load(f).srEngine, QString("detail"));
        QVERIFY(w.findChild<QPushButton *>("srDownload")->isHidden());
        QVERIFY(w.findChild<QComboBox *>("resScale")->isEnabled());
        QVERIFY(!w.findChild<QComboBox *>("srModel")->isEnabled());
    }
    void modelSaved() {
        { Settings s; s.autoGpu = false; s.save(file());
          LiveFlow lf; MainWindow w(&lf, file());
          auto *m = w.findChild<QComboBox *>("model");
          QVERIFY(m); QCOMPARE(m->count(), 2); QCOMPARE(m->currentIndex(), 0);
          m->setCurrentIndex(1); }
        QCOMPARE(Settings::load(file()).model, 1);
        LiveFlow lf; MainWindow w(&lf, file());
        QCOMPARE(w.findChild<QComboBox *>("model")->currentIndex(), 1);
    }
    void dllButtonsFollowOrigin() { // downloaded: update; manual: change/remove; none: download
        { Settings s; s.dllOrigin = "downloaded"; s.dllPath = "/x/nvngx_dlssnr.dll"; s.save(file()); }
        { LiveFlow lf; MainWindow w(&lf, file(), dir.filePath("ngx-or")); w.showPage(MainWindow::Network); w.show();
          QVERIFY(w.findChild<QPushButton *>("dllUpdate")->isVisible());
          QVERIFY(!w.findChild<QPushButton *>("dllDownload")->isVisible());
          QVERIFY(w.findChild<QPushButton *>("dllRemove")->isVisible()); }
        { Settings s; s.dllOrigin = "manual"; s.save(file()); }
        { LiveFlow lf; MainWindow w(&lf, file(), dir.filePath("ngx-or")); w.showPage(MainWindow::Network); w.show();
          QVERIFY(!w.findChild<QPushButton *>("dllUpdate")->isVisible());
          QVERIFY(!w.findChild<QPushButton *>("dllDownload")->isVisible());
          QVERIFY(w.findChild<QPushButton *>("dllRemove")->isVisible()); }
        { Settings s; s.save(file()); } // removed: the download option comes back
        { LiveFlow lf; MainWindow w(&lf, file(), dir.filePath("ngx-or")); w.showPage(MainWindow::Network); w.show();
          QVERIFY(w.findChild<QPushButton *>("dllDownload")->isVisible());
          QVERIFY(!w.findChild<QPushButton *>("dllUpdate")->isVisible());
          QVERIFY(!w.findChild<QPushButton *>("dllRemove")->isVisible());
          auto *m = w.findChild<QComboBox *>("model"); // choosing by hand turns auto off
          m->setCurrentIndex(m->currentIndex() == 0 ? 1 : 0);
          QCOMPARE(Settings::load(file()).autoGpu, false);
          QVERIFY(!w.findChild<QCheckBox *>("autoGpu")->isChecked()); }
    }
    void srModelTurnsAutoOff() { // else Auto (GPU) puts its own SR model back when the app opens again
        const QString f = dir.filePath("sr.json");
        { Settings s; s.upscaler = true; s.save(f); }
        LiveFlow lf; MainWindow w(&lf, f, dir.filePath("ngx-sr"));
        auto *sr = w.findChild<QComboBox *>("srModel");
        sr->setCurrentIndex(sr->findData(12));
        QCOMPARE(Settings::load(f).srPreset, 12);
        QVERIFY(!Settings::load(f).autoGpu); QVERIFY(!w.findChild<QCheckBox *>("autoGpu")->isChecked());
    }
    void styleChoice() {
        LiveFlow lf; MainWindow w(&lf, file());
        auto *st = w.findChild<QComboBox *>("style");
        QVERIFY(st); QCOMPARE(st->count(), 3);
        QCOMPARE(st->itemText(0), QString("Default")); QCOMPARE(st->itemText(2), QString("Cinematic"));
        w.findChild<Choices *>("look")->button(0)->click();
        QCOMPARE(st->currentIndex(), 0); // a look brings its style
        st->setCurrentIndex(2);
        const Settings s = Settings::load(file());
        QCOMPARE(s.params.style, 2);
        QVERIFY(s.look != "Faithful"); // edited: no longer the preset
    }
    void barsOpenTheirPage() {
        LiveFlow lf; MainWindow w(&lf, file()); w.resize(1280, 800); w.show();
        QCOMPARE(w.page(), int(MainWindow::Home));
        QVERIFY(!w.findChild<QSlider *>("intensity")->isVisible());
        QTest::mouseClick(w.findChild<StageBar *>("bar2"), Qt::LeftButton);
        QCOMPARE(w.page(), int(MainWindow::Network));
        QVERIFY(w.findChild<QSlider *>("intensity")->isVisible()); QVERIFY(!w.findChild<StageBar *>("bar0")->isChecked());
    }
    void lowWindowKeepsTheSidebarWhole() {
        LiveFlow lf; MainWindow w(&lf, file()); w.resize(w.minimumSize()); w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        auto box = [&](const char *n) { auto *x = w.findChild<QWidget *>(n); return QRect(x->mapTo(&w, QPoint()), x->size()); };
        QVERIFY(box("onOff").bottom() < box("status").top()); QVERIFY(box("status").bottom() < box("stagesScroll").top());
        QTest::mouseClick(w.findChild<StageBar *>("bar6"), Qt::LeftButton);
        QCOMPARE(w.page(), int(MainWindow::Preferences)); QVERIFY(!w.findChild<StageBar *>("bar0")->isChecked());
    }
    void narrowWindowUsesOneColumn() {
        LiveFlow lf; MainWindow w(&lf, file()); w.resize(900, 800); w.showPage(MainWindow::Display); w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        auto at = [&](const char *n) { return w.findChild<QCheckBox *>(n)->mapTo(&w, QPoint()); };
        QCOMPARE(at("hudFps").x(), at("hudFrameTime").x()); QVERIFY(at("hudFps").y() < at("hudFrameTime").y());
    }
    void narrowWindowNeedsNoSidewaysScroll() {
        for (const char *code : {"en", "pt_BR"}) {
            QVERIFY(applyLanguage(code));
            LiveFlow lf; MainWindow w(&lf, file()); w.resize(900, 700); w.show();
            QVERIFY(QTest::qWaitForWindowExposed(&w));
            for (int p = 0; p < MainWindow::PageCount; p++) {
                w.showPage(p); QCoreApplication::processEvents();
                for (auto *s : w.findChildren<QScrollArea *>()) if (s->isVisible()) QCOMPARE(s->horizontalScrollBar()->maximum(), 0);
            }
        }
        applyLanguage("en");
    }
    void homeFollowsTheStages() {
        const QString f = dir.filePath("home.json");
        { Settings s; s.autoGpu = false; s.save(f); }
        LiveFlow lf; MainWindow w(&lf, f, dir.filePath("ngx-h"));
        auto *gen = w.findChild<Choices *>("homeFg"); auto *mult = w.findChild<QComboBox *>("fgMultiplier"); auto *bar = w.findChild<StageBar *>("bar4");
        QCOMPARE(gen->currentIndex(), 0); QCOMPARE(bar->value(), QString("Off"));
        gen->button(gen->findData(3))->click();
        QVERIFY(Settings::load(f).fgEnabled); QCOMPARE(Settings::load(f).fgMultiplier, 3);
        QVERIFY(w.findChild<QCheckBox *>("fg")->isChecked()); QCOMPARE(mult->currentText(), QString("x3")); QCOMPARE(bar->value(), QString("x3, FLOW MFG"));
        auto *engine = w.findChild<QComboBox *>("fgEngine");
        engine->setCurrentIndex(engine->findData("fsr")); // x2 only
        QVERIFY(!mult->isEnabled()); QCOMPARE(mult->currentText(), QString("x2")); QVERIFY(!gen->button(2)->isEnabled());
        engine->setCurrentIndex(engine->findData("flow"));
        QCOMPARE(mult->currentText(), QString("x3")); // the choice was kept
        gen->button(0)->click();
        QVERIFY(!Settings::load(f).fgEnabled); QVERIFY(!mult->isEnabled());
        auto *hud = w.findChild<QCheckBox *>("homeHud");
        QVERIFY(!hud->isChecked()); // on, but with no stat to show
        hud->setChecked(true);
        QVERIFY(Settings::load(f).hudOn()); QVERIFY(w.findChild<QCheckBox *>("hudFps")->isChecked());
        hud->setChecked(false);
        QVERIFY(!w.findChild<QCheckBox *>("hud")->isChecked()); QVERIFY(!Settings::load(f).hudEnabled);
    }
    void headlineAndLineWhileOn() {
        struct Src : IFrameSource { void close() override {} } src;
        struct Net : INetWorker { bool busy() const override { return false; } void stop() override {}
            bool submit(const QImage &, const QByteArray &, const LfNetParams &, bool, QSize, QPointF) override { return false; } } net;
        struct Ov : IOverlay { void presentImage(const QImage &) override {} void hideOverlay() override {} void setTarget(QRect) override {} } ov;
        const QString f = dir.filePath("on.json");
        { Settings s; s.fgEnabled = true; s.save(f); }
        LiveFlow lf; MainWindow w(&lf, f, dir.filePath("ngx-on"));
        auto *headline = w.findChild<QLabel *>("headline"), *status = w.findChild<QLabel *>("status");
        QCOMPARE(headline->text(), QString("Ready to turn on")); QVERIFY(!w.findChild<StageBar *>("bar1")->isActive());
        lf.run(&src, &net, &ov);
        emit lf.stats(60, 7.9, {1280, 720}, 120);
        QCOMPARE(headline->text(), QString("120 fps on screen")); QCOMPARE(status->text(), QString("60 fps in the game, 120 fps on screen"));
        QCOMPARE(w.findChild<StageBar *>("bar2")->value(), QString("Natural, 7.9 ms"));
        QVERIFY(w.findChild<StageBar *>("bar1")->isActive()); QVERIFY(w.findChild<StageBar *>("bar4")->isActive());
        QVERIFY(!w.findChild<StageBar *>("bar3")->isActive()); // Super Resolution is off
        lf.stop();
        QCOMPARE(headline->text(), QString("Ready to turn on")); QVERIFY(!w.findChild<StageBar *>("bar4")->isActive());
    }
    void valueBesideName() {
        LiveFlow lf; MainWindow w(&lf, file());
        w.findChild<QSlider *>("intensity")->setValue(150);
        QCOMPARE(w.findChild<QLabel *>("intensityValue")->text(), QString("1.50"));
        w.findChild<QSlider *>("skinStructure")->setValue(-100);
        QCOMPARE(w.findChild<QLabel *>("skinStructureValue")->text(), QString("-1.00"));
    }
    void fgToggle() {
        LiveFlow lf; MainWindow w(&lf, file());
        auto *fg = w.findChild<Toggle *>("fg");
        QVERIFY(fg);
        fg->click();
        QFile f(file()); QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(f.readAll().contains("\"fgEnabled\": true"));
    }
    void changeWindowForgetsChoice() {
        { Settings s; s.restoreToken = "abc"; s.save(file()); }
        LiveFlow lf; MainWindow w(&lf, file());
        auto *b = w.findChild<QPushButton *>("changeWindow");
        QVERIFY(b);
        b->click();
        QCOMPARE(Settings::load(file()).restoreToken, QByteArray()); // the portal asks again on the next Ligar
    }
    void sliderClickJumps() {
        LiveFlow lf; MainWindow w(&lf, file()); w.showPage(MainWindow::Network); w.show();
        auto *s = w.findChild<QSlider *>("intensity"); // 0..300
        QTest::mouseClick(s, Qt::LeftButton, {}, s->rect().center());
        QVERIFY(qAbs(s->value() - 150) <= 3);
        QTest::mouseClick(s, Qt::LeftButton, {}, QPoint(s->width() - 1, s->height() / 2));
        QCOMPARE(s->value(), 300);
    }
    void appIcon() {
        const QIcon i = appIconFallback(); // the embedded SVG, used when the theme has no dlss5-liveflow icon
        QVERIFY(!i.isNull());
        QVERIFY(!i.pixmap(48, 48).isNull());
    }
    void changeDllRejectsBad() {
        { Settings s; s.dllPath = "/old/nvngx_dlssnr.dll"; s.save(file()); }
        LiveFlow lf; MainWindow w(&lf, file(), dir.filePath("ngx-mw"));
        QVERIFY(w.findChild<QPushButton *>("changeDll"));
        const QString bad = dir.filePath("bad/nvngx_dlssnr.dll");
        QDir().mkpath(dir.filePath("bad")); { QFile f(bad); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("x"); }
        QVERIFY(!w.useDll(bad));
        QCOMPARE(Settings::load(file()).dllPath, QString("/old/nvngx_dlssnr.dll")); // unchanged
        QVERIFY(!w.findChild<QLabel *>("error")->isHidden());
    }
    void wizardRejectsBadDll() {
        const QString bad = dir.filePath("nvngx_dlssnr.dll");
        { QFile f(bad); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("not a dll"); }
        const QString dest = dir.filePath("ngx");
        SetupWizard wiz(dest); wiz.show();
        QVERIFY(!wiz.chooseDll(bad));
        QVERIFY(!wiz.findChild<QLabel *>("dllStatus")->text().isEmpty()); QVERIFY(wiz.findChild<QLabel *>("dllStatus")->isVisible());
        QVERIFY(!wiz.findChild<QPushButton *>("next")->isEnabled());
        wiz.next();
        QCOMPARE(wiz.step(), int(SetupWizard::Network));
        QVERIFY(!QFileInfo::exists(dest + "/nvngx_dlssnr.dll"));
    }
    void wizardTestsLive() { // a network that answers: before and after, then it can be finished
        SetupWizard wiz(dir.filePath("ngx-t")); wiz.resize(1280, 860); wiz.show();
        wiz.startNetwork = [](WorkerClient &w) { return w.startProgram(LF_FAKE_WORKER, {}, QProcessEnvironment::systemEnvironment(), {1280, 720}) ? QString() : QString("no"); };
        auto *finish = wiz.findChild<QPushButton *>("finish");
        wiz.go(SetupWizard::Test);
        QVERIFY(!finish->isEnabled());
        QTRY_VERIFY(wiz.testPassed());
        QCOMPARE(wiz.step(), int(SetupWizard::Test)); QVERIFY(finish->isEnabled()); QVERIFY(finish->isVisible());
        auto *cmp = wiz.findChild<Compare *>("compare");
        QVERIFY(cmp->hasAfter());
        QTest::mouseClick(cmp, Qt::LeftButton, {}, QPoint(cmp->width() / 4, 20));
        QVERIFY(qAbs(cmp->split() - 0.25) < 0.01);
        // a network that dies says so, and can be tried again
        wiz.startNetwork = [](WorkerClient &w) { return w.startProgram(LF_FAKE_WORKER, {"--crash-after", "0"}, QProcessEnvironment::systemEnvironment(), {1280, 720}) ? QString() : QString("no"); };
        wiz.findChild<QPushButton *>("again")->click();
        QTRY_VERIFY(wiz.findChild<QLabel *>("testStatus")->isVisible());
        QVERIFY(!wiz.testPassed()); QVERIFY(!finish->isEnabled()); QVERIFY(!cmp->hasAfter());
    }
};
QTEST_MAIN(TestMainWindow)
#include "test_mainwindow.moc"

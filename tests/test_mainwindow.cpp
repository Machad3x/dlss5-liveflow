#include <QtTest>
#include "MainWindow.h"
#include "SetupWizard.h"
#include "Style.h"
#include "AboutDialog.h"
#include "Language.h"
#include <QMenu>
#include <QToolButton>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QSlider>
#include <QStyleHints>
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
        QCOMPARE(texts, QStringList({"Language", "", "Save preset for this game", "Remove this game's preset", "About"}));
        QMenu *lang = b->menu()->actions()[0]->menu();
        QCOMPARE(lang->actions().size(), languages().size());
        QVERIFY(lang->actions()[0]->isChecked()); // English by default
        QSignalSpy asked(&w, &MainWindow::languageRequested);
        lang->actions()[1]->trigger();
        QCOMPARE(asked.size(), 1); QCOMPARE(asked[0][0].toString(), QString("pt_BR"));
        QCOMPARE(Settings::load(file()).language, QString("pt_BR"));
        b->menu()->actions()[4]->trigger(); // About: a modal dialog in front of the window
        auto *about = w.findChild<AboutDialog *>();
        QVERIFY(about); QVERIFY(about->isModal()); QCOMPARE(about->parentWidget(), &w);
        QVERIFY(about->findChild<QLabel *>("aboutLinks")->text().contains(AboutDialog::kRepo));
        QVERIFY(!about->findChild<QLabel *>("aboutLogo")->pixmap().isNull());
        about->close();
        Settings s = Settings::load(file()); s.language = "en"; s.save(file());
    }
    void monitorChoice() { // whole screen: a monitor, Auto (the primary) first; window mode shows Change window instead
        LiveFlow lf; MainWindow w(&lf, file()); w.show();
        auto *mon = w.findChild<QComboBox *>("monitor");
        QVERIFY(mon);
        QCOMPARE(mon->itemData(0).toString(), QString()); // Auto
        QCOMPARE(mon->count(), 1 + int(QGuiApplication::screens().size()));
        w.findChild<QRadioButton *>("modeScreen")->setChecked(true);
        QVERIFY(w.findChild<QWidget *>("monitorField")->isVisible());
        QVERIFY(!w.findChild<QPushButton *>("changeWindow")->isVisible());
        mon->setCurrentIndex(1);
        QCOMPARE(Settings::load(file()).monitor, QGuiApplication::screens()[0]->name());
        QCOMPARE(captureScreen(Settings::load(file()).monitor), QGuiApplication::screens()[0]);
        QCOMPARE(captureScreen(""), QGuiApplication::primaryScreen());
        QCOMPARE(captureScreen("gone"), QGuiApplication::primaryScreen());
        w.findChild<QRadioButton *>("modeWindow")->setChecked(true);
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
        QCOMPARE(dl->width(), w.findChild<QPushButton *>("changeDll")->width()); // one column at the right edge
        for (int i = 0; i < wine->count(); i++) QVERIFY(!wine->itemText(i).contains("DLSS SR"));
    }
    void srChoicesAligned() { // Resolution and SR model start at the same x, in both languages
        for (const char *code : {"en", "pt_BR"}) {
            QVERIFY(applyLanguage(code));
            LiveFlow lf; MainWindow w(&lf, file()); w.resize(860, 820); w.show();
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
        auto *look = w.findChild<QComboBox *>("look");
        look->setCurrentIndex(look->findText("Strong / Cinematic"));
        QCOMPARE(w.findChild<QSlider *>("intensity")->value(), 100);
        QCOMPARE(w.findChild<QSlider *>("localTone")->value(), 90);
        QCOMPARE(w.findChild<QSlider *>("localStructure")->value(), 150);
        QCOMPARE(w.findChild<QSlider *>("skinStructure")->value(), 100);
        QCOMPARE(lf.params().style, 2);
    }
    void sliderMakesCustom() {
        LiveFlow lf; MainWindow w(&lf, file());
        w.findChild<QSlider *>("intensity")->setValue(150);
        QCOMPARE(w.findChild<QComboBox *>("look")->currentText(), QString("Custom"));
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
        LiveFlow lf; MainWindow w(&lf, file()); w.show();
        auto *warn = w.findChild<QLabel *>("screenWarning");
        QVERIFY(!warn->isVisible());
        w.findChild<QRadioButton *>("modeScreen")->setChecked(true);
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
        LiveFlow lf; MainWindow w(&lf, f, dir.filePath("ngx-hud")); w.show();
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
        auto *card = qobject_cast<Card *>(hud->parentWidget()); QVERIFY(card);
        card->setCollapsed(true); // folded, the switch stays in reach
        QVERIFY(hud->isVisible()); QVERIFY(!fps->isVisible());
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
        QVERIFY(w.findChild<QComboBox *>("model")->width() >= 132); // "Qualidade" fits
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
        { LiveFlow lf; MainWindow w(&lf, file(), dir.filePath("ngx-or")); w.show();
          QVERIFY(w.findChild<QPushButton *>("dllUpdate")->isVisible());
          QVERIFY(!w.findChild<QPushButton *>("dllDownload")->isVisible());
          QVERIFY(w.findChild<QPushButton *>("dllRemove")->isVisible()); }
        { Settings s; s.dllOrigin = "manual"; s.save(file()); }
        { LiveFlow lf; MainWindow w(&lf, file(), dir.filePath("ngx-or")); w.show();
          QVERIFY(!w.findChild<QPushButton *>("dllUpdate")->isVisible());
          QVERIFY(!w.findChild<QPushButton *>("dllDownload")->isVisible());
          QVERIFY(w.findChild<QPushButton *>("dllRemove")->isVisible()); }
        { Settings s; s.save(file()); } // removed: the download option comes back
        { LiveFlow lf; MainWindow w(&lf, file(), dir.filePath("ngx-or")); w.show();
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
        w.findChild<QComboBox *>("look")->setCurrentText("Faithful");
        QCOMPARE(st->currentIndex(), 0); // a look brings its style
        st->setCurrentIndex(2);
        const Settings s = Settings::load(file());
        QCOMPARE(s.params.style, 2);
        QVERIFY(s.look != "Faithful"); // edited: no longer the preset
    }
    void cardCollapses() {
        LiveFlow lf; MainWindow w(&lf, file()); w.show();
        auto *card = w.findChild<Card *>("effectCard");
        QVERIFY(card);
        QVERIFY(w.findChild<QSlider *>("intensity")->isVisible());
        card->setCollapsed(true);
        QVERIFY(!w.findChild<QSlider *>("intensity")->isVisible());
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
    void backgroundFollowsScheme() {
        LiveFlow lf; MainWindow w(&lf, file());
        QCOMPARE(w.darkBackground(), systemIsDark());
        QVERIFY(!w.backgroundAnimating());
        const bool dark = w.darkBackground();
        w.setDarkBackground(!dark);
        QCOMPARE(w.darkBackground(), !dark);
        QVERIFY(w.backgroundAnimating());
        QTRY_VERIFY(!w.backgroundAnimating()); // and it ends: nothing runs while idle
        w.setDarkBackground(!dark);
        QVERIFY(!w.backgroundAnimating()); // the same scheme again: no fade
    }
    void schemeChangeFades() {
        LiveFlow lf; MainWindow w(&lf, file());
        const bool dark = w.darkBackground();
        QGuiApplication::styleHints()->setColorScheme(dark ? Qt::ColorScheme::Light : Qt::ColorScheme::Dark);
        const bool switched = systemIsDark() != dark, follows = w.darkBackground() != dark, fading = w.backgroundAnimating();
        QGuiApplication::styleHints()->unsetColorScheme();
        if (!switched) QSKIP("this platform does not switch its colour scheme");
        QVERIFY(follows); QVERIFY(fading);
    }
    void backgroundsDiffer() {
        const QImage dark = renderBackground(true, {860, 820}).toImage(), light = renderBackground(false, {860, 820}).toImage();
        QCOMPARE(dark.size(), QSize(860, 820));
        QVERIFY(dark.pixelColor(430, 410).lightness() < 60);   // calm and dark behind the cards
        QVERIFY(light.pixelColor(430, 410).lightness() > 180);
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
        LiveFlow lf; MainWindow w(&lf, file()); w.show();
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
        SetupWizard wiz(dest);
        QVERIFY(!wiz.chooseDll(bad));
        QVERIFY(!wiz.findChild<QLabel *>("dllStatus")->text().isEmpty());
        QVERIFY(!QFileInfo::exists(dest + "/nvngx_dlssnr.dll"));
    }
};
QTEST_MAIN(TestMainWindow)
#include "test_mainwindow.moc"

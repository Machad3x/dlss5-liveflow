// Pictures of the app's windows, drawn offscreen: manual_shot <out.png> [page] (uses a copy of the real settings file).
// page: 0-6 the main window's (Home, Capture, DLSS 5 network, Super Resolution, Frame generation, Display, Settings), "on" Home
// while running, "about", "menu", 8 OptiScaler, "game" its page for the
// first game (LF_OPTI=<GitHub's answer for F5's stable release, in a file>), or "setup0" to "setup2". LF_LANG=pt_BR: in that language; LF_SIZE=900x700: at that size.
// The setup's test needs the network: manual_wizard.
#include "MainWindow.h"
#include "AboutDialog.h"
#include "Language.h"
#include "OptiPanel.h"
#include "SetupWizard.h"
#include <QApplication>
#include <QFile>
#include <QMenu>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("dlss5-liveflow"); // to find the real settings file
    applyLanguage(qEnvironmentVariable("LF_LANG", "en"));
    const QString out = argc > 1 ? argv[1] : "shot.png", page = argc > 2 ? argv[2] : "0";
    const QStringList wh = qEnvironmentVariable("LF_SIZE", "1280x800").split('x');
    const QSize size(wh.value(0).toInt(), wh.value(1).toInt());
    auto grab = [&](QWidget *w) { w->show(); QTimer::singleShot(500, w, [=, &app] { w->grab().save(out); app.quit(); }); };
    if (page.startsWith("setup")) {
        QTemporaryDir ngx;
        SetupWizard s(ngx.path());
        s.go(page.mid(5).toInt());
        s.resize(size); grab(&s);
        return app.exec();
    }
    QTemporaryDir d;
    QFile::copy(settingsPath(), d.filePath("s.json"));
    LiveFlow lf;
    MainWindow w(&lf, d.filePath("s.json"));
    w.resize(size);
    if (page == "about") { grab(new AboutDialog(&w)); return app.exec(); }
    if (page == "menu") {
        w.show();
        auto *m = w.findChild<QToolButton *>("appMenu")->menu();
        QTimer::singleShot(300, [&, m] { m->popup({}); QTimer::singleShot(300, [&, m] { m->grab().save(out); app.quit(); }); });
        return app.exec();
    }
    struct Src : IFrameSource { void close() override {} } src;
    struct Net : INetWorker { bool busy() const override { return false; } void stop() override {}
        bool submit(const QImage &, const QByteArray &, const LfNetParams &, bool, QSize, QPointF) override { return false; } } net;
    struct Ov : IOverlay { void presentImage(const QImage &) override {} void hideOverlay() override {} void setTarget(QRect) override {} } ov;
    if (page.startsWith("on")) { lf.run(&src, &net, &ov); emit lf.stats(60, 7.9, {2560, 1440}, 120); w.showPage(page.mid(2).toInt()); }
    else if (page == "game") {
        QFile f(qEnvironmentVariable("LF_OPTI"));
        if (f.open(QIODevice::ReadOnly)) OptiScaler::instance()->remember(parseOptiRelease(f.readAll(), "f5", "stable"));
        const auto games = findSteamGames();
        w.showPage(MainWindow::InGame);
        if (!games.isEmpty()) w.findChild<OptiPanel *>()->openGame(games[0]);
        if (const int rtx = qEnvironmentVariableIntValue("LF_RTX")) QTimer::singleShot(150, &w, [&w, rtx] { w.findChild<OptiPanel *>()->setCard(rtx); });
    } else w.showPage(page.toInt());
    grab(&w);
    const int r = app.exec();
    lf.stop();
    return r;
}

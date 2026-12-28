// Drives the first-run setup without clicks: manual_wizard <dll file or folder> [screenshot.png] [seconds]. Point
// XDG_DATA_HOME at a scratch directory to leave the real prefix alone. LF_LANG=pt_BR: in that language.
#include "SetupWizard.h"
#include "Language.h"
#include <QApplication>
#include <QDeadlineTimer>
#include <QLabel>
#include <QStandardPaths>
#include <QTimer>
#include <cstdio>
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("dlss5-liveflow");
    applyLanguage(qEnvironmentVariable("LF_LANG", "en"));
    SetupWizard w(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/ngx");
    w.show();
    auto wait = [&](int ms, auto until) {
        for (QDeadlineTimer t(ms); !until() && !t.hasExpired();) app.processEvents(QEventLoop::AllEvents | QEventLoop::WaitForMoreEvents, 100);
        return until();
    };
    auto label = [&](const char *n) { return qPrintable(w.findChild<QLabel *>(n)->text()); };
    QTimer::singleShot(0, [&] {
        const bool dll = w.chooseDll(argc > 1 ? argv[1] : "");
        std::printf("dll %d %s\n", dll, label("dllStatus")); std::fflush(stdout);
        if (!dll) { app.exit(1); return; }
        w.next(); std::printf("wine %s\n", qPrintable(w.winePath())); std::fflush(stdout);
        w.next(); // prepares the prefix, then moves on to Super Resolution, which is optional
        if (!wait(180000, [&] { return w.step() == SetupWizard::SuperRes; })) { std::printf("prefix: %s\n", label("wineStatus")); app.exit(2); return; }
        w.next();
        const bool passed = wait(90000, [&] { return w.testPassed() || !w.findChild<QLabel *>("testStatus")->text().isEmpty(); }) && w.testPassed();
        wait(argc > 3 ? atoi(argv[3]) * 1000 : 1000, [&] { return false; }); // it keeps running
        if (argc > 2) w.grab().save(argv[2]);
        for (QLabel *l : w.findChildren<QLabel *>()) if (l->isVisible() && !l->text().isEmpty()) std::printf("label: %s\n", qPrintable(l->text().left(200)));
        std::printf("passed %d\n", passed && w.testPassed());
        app.exit(passed && w.testPassed() ? 0 : 2);
    });
    return app.exec();
}

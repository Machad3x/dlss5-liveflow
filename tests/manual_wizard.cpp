// Drives the first-run wizard without clicks: manual_wizard <dll file or folder> [screenshot.png]. Point XDG_DATA_HOME
// at a scratch directory to leave the real prefix alone.
#include "SetupWizard.h"
#include <QApplication>
#include <QDeadlineTimer>
#include <QLabel>
#include <QStandardPaths>
#include <QTimer>
#include <cstdio>
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("dlss5-liveflow");
    SetupWizard w(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/ngx");
    w.show();
    QTimer::singleShot(0, [&] {
        const bool dll = w.chooseDll(argc > 1 ? argv[1] : "");
        std::printf("dll %d %s\n", dll, qPrintable(w.findChild<QLabel *>("dllStatus")->text())); std::fflush(stdout);
        if (!dll) { app.exit(1); return; }
        w.next(); std::printf("wine %s\n", qPrintable(w.winePath())); std::fflush(stdout);
        w.next(); // prepares the prefix, then the self-test runs on entering the last page; both off the GUI thread
        for (QDeadlineTimer t(180000); !(w.nextId() < 0 && w.currentPage()->isComplete()) && !t.hasExpired();)
            app.processEvents(QEventLoop::AllEvents | QEventLoop::WaitForMoreEvents, 100);
        if (argc > 2) w.grab().save(argv[2]);
        for (QLabel *l : w.findChildren<QLabel *>()) if (!l->text().isEmpty()) std::printf("label: %s\n", qPrintable(l->text().left(200)));
        std::printf("page %d complete %d\n", w.currentId(), w.currentPage()->isComplete());
        app.exit(w.currentPage()->isComplete() ? 0 : 2);
    });
    return app.exec();
}

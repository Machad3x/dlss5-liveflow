// Saves a picture of the main window: manual_shot <out.png> [dark|light] [wallpaper] (uses the real settings file read-only copy).
// wallpaper: the bare background at 1600x900 instead of the window. LF_LANG=pt_BR: in that language; LF_SHOT=about: the About dialog.
#include "MainWindow.h"
#include "Style.h"
#include "AboutDialog.h"
#include "Language.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QTimer>
#include <QMenu>
#include <QToolButton>
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("dlss5-liveflow"); // to find the real settings file
    const bool dark = argc > 2 ? QByteArray(argv[2]) == "dark" : systemIsDark();
    if (argc > 3) return !renderBackground(dark, {1600, 900}).save(argv[1]);
    if (qEnvironmentVariableIsSet("LF_LANG")) applyLanguage(qEnvironmentVariable("LF_LANG"));
    QTemporaryDir d;
    QFile::copy(settingsPath(), d.filePath("s.json"));
    LiveFlow lf;
    MainWindow w(&lf, d.filePath("s.json"));
    w.setDarkBackground(dark, false);
    w.resize(860, 820); w.show();
    const QString out = argc > 1 ? argv[1] : "shot.png";
    if (qEnvironmentVariable("LF_SHOT") == "about") {
        auto *a = new AboutDialog(&w); a->show();
        QTimer::singleShot(500, [&, a] { a->grab().save(out); app.quit(); });
    } else if (qEnvironmentVariable("LF_SHOT") == "menu") {
        auto *m = w.findChild<QToolButton *>("appMenu")->menu();
        QTimer::singleShot(300, [&, m] { m->popup(w.mapToGlobal(QPoint(16, 56))); m->setActiveAction(m->actions()[0]); m->actions()[0]->menu()->popup(w.mapToGlobal(QPoint(170, 56))); });
        QTimer::singleShot(800, [&, m] { m->grab().save(out); m->actions()[0]->menu()->grab().save(out + ".sub.png"); app.quit(); });
    } else QTimer::singleShot(500, [&] { w.grab().save(out); app.quit(); });
    return app.exec();
}

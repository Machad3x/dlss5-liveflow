// Saves a picture of the main window: manual_shot <out.png> [dark|light] [wallpaper] (uses the real settings file read-only copy).
// wallpaper: the bare background at 1600x900 instead of the window.
#include "MainWindow.h"
#include "Style.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QTimer>
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("dlss5-liveflow"); // to find the real settings file
    const bool dark = argc > 2 ? QByteArray(argv[2]) == "dark" : systemIsDark();
    if (argc > 3) return !renderBackground(dark, {1600, 900}).save(argv[1]);
    QTemporaryDir d;
    QFile::copy(settingsPath(), d.filePath("s.json"));
    LiveFlow lf;
    MainWindow w(&lf, d.filePath("s.json"));
    w.setDarkBackground(dark, false);
    w.resize(860, 820); w.show();
    QTimer::singleShot(500, [&] { w.grab().save(argc > 1 ? argv[1] : "shot.png"); app.quit(); });
    return app.exec();
}

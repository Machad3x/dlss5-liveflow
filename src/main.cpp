#include "LiveFlow.h"
#include "KWinScreencast.h"
#include "DlssgOpen.h"
#include <clocale>
#include <QCoreApplication>
#include "MainWindow.h"
#include "NgxDll.h"
#include "NvkDriver.h"
#include "SetupWizard.h"
#include "WineEnv.h"
#include "Shortcuts.h"
#include "Style.h"
#include "Language.h"
#include <QPointer>
#include <functional>
#include <QStandardPaths>
#include "Settings.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QWidget>
#include <cstdio>

// The app's D-Bus name, which the KWin script also reports to: one process at a time can hold it, and two would
// fight over settings.json and the script. False when another one runs; without D-Bus the app just goes on.
static bool onlyInstance() {
    auto bus = QDBusConnection::sessionBus();
    return bus.registerService("org.dlss5.LiveFlow") || !bus.interface() || !bus.interface()->isServiceRegistered("org.dlss5.LiveFlow");
}

int main(int argc, char **argv) {
    if (argc == 3 && qstrcmp(argv[1], "--kwin-cast") == 0) { // internal: see KWinScreencast
        QGuiApplication app(argc, argv);
        return runKWinCastHelper(QString::fromLocal8Bit(argv[2]));
    }
    QApplication app(argc, argv);
    std::setlocale(LC_NUMERIC, "C"); // while there is one thread; why: AnrDevice::init()
    QApplication::setApplicationName("dlss5-liveflow");
    QApplication::setDesktopFileName("dlss5-liveflow");
    QApplication::setWindowIcon(appIcon());
    applyLanguage(Settings::load(settingsPath()).language);
    useOwnNvk();
    QCommandLineParser cli;
    cli.addHelpOption();
    cli.addOption({"headless-on", QCoreApplication::translate("main", "Starts Live Flow without a window (testing).")});
    cli.addOption({"screen", QCoreApplication::translate("main", "With --headless-on: whole screen instead of a window.")});
    cli.addOption({"dll", QCoreApplication::translate("main", "Path of nvngx_dlssnr.dll."), "path"});
    cli.addOption({"fg", QCoreApplication::translate("main", "With --headless-on: FLOW MFG with this multiplier (2-6)."), "n"});
    cli.addOption({"fg-engine", QCoreApplication::translate("main", "With --headless-on: frame generator, flow, dlss, fsr or anr."), "name"});
    cli.addOption({"passes", QCoreApplication::translate("main", "With --headless-on: network passes per frame (1-3)."), "n"});
    cli.addOption({"preset", QCoreApplication::translate("main", "Look preset to apply (Faithful, Natural, Strong / Cinematic, Extreme / Overdrive)."), "name"});
    cli.addOption({"game", QCoreApplication::translate("main", "Game whose stored preset to apply (its window class or name)."), "class"});
    cli.addOption({"tray", QCoreApplication::translate("main", "Starts in the tray, without opening the window.")});
    cli.process(app);

    if (cli.isSet("headless-on")) {
        Settings s = Settings::load(settingsPath());
        if (cli.isSet("dll")) s.dllPath = cli.value("dll");
        if (cli.isSet("preset")) { s.applyCliSelection(cli.value("preset"), {}); s.save(settingsPath()); }
        if (s.autoGpu) { int m = s.model, r = s.resScale, p = s.srPreset; suggestGpuPipeline(detectGpuArch(nullptr), m, r, p); s.model = m; s.resScale = r; s.srPreset = p; }
        s.applyCliSelection({}, cli.value("game")); // for this run only; over the GPU's suggestion
        if (cli.isSet("screen")) s.mode = Settings::Mode::Screen;
        if (cli.isSet("fg")) { s.fgEnabled = true; s.fgMultiplier = cli.value("fg").toInt(); }
        if (cli.isSet("passes")) s.passes = qBound(1, cli.value("passes").toInt(), 3);
        if (cli.isSet("fg-engine")) { const QString e = cli.value("fg-engine"); s.fgEngine = e == "dlss" || e == "fsr" || e == "anr" ? e : "flow"; }
        if (s.fgEnabled && s.fgEngine == "dlss" && dlssgOpenNeeded()) dlssgOpenRelaunch(app.arguments());
        if (!onlyInstance()) { std::fprintf(stderr, "dlss5-liveflow is already running\n"); return 1; }
        auto *lf = new LiveFlow(&app);
        QObject::connect(lf, &LiveFlow::stateChanged, [&](LiveFlow::State st, const QString &m) {
            std::printf("state %d %s\n", int(st), qPrintable(m)); std::fflush(stdout);
            if (st == LiveFlow::State::Error || (st == LiveFlow::State::Off && !m.isEmpty())) app.exit(st == LiveFlow::State::Error ? 1 : 0);
        });
        QObject::connect(lf, &LiveFlow::stats, [](double fps, double ms, QSize sz) {
            std::printf("fps %.0f net %.2f ms %dx%d\n", fps, ms, sz.width(), sz.height()); std::fflush(stdout);
        });
        QObject::connect(lf, &LiveFlow::restoreTokenChanged, [](const QByteArray &t) { // the file's settings, not this run's
            Settings f = Settings::load(settingsPath()); f.restoreToken = t; f.save(settingsPath());
        });
        lf->start(s);
        return app.exec();
    }
    if (!onlyInstance()) { // already open, maybe only in the tray: bring that one up instead
        auto bus = QDBusConnection::sessionBus();
        bus.send(QDBusMessage::createSignal("/App", "org.dlss5.LiveFlow", "show"));
        bus.interface()->isServiceRegistered("org.dlss5.LiveFlow"); // a round trip, so the signal is out before we exit
        return 0;
    }
    Settings s = Settings::load(settingsPath());
    if (cli.isSet("preset")) { s.applyCliSelection(cli.value("preset"), {}); s.save(settingsPath()); }
    if (s.usesDlssFg() && dlssgOpenNeeded()) dlssgOpenRelaunch(app.arguments()); // RTX 20/30
    if (!validateNgxDll(s.dllPath).ok) {
        SetupWizard wiz(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/ngx");
        if (wiz.exec() != QDialog::Accepted) return 0;
        s.dllPath = wiz.dllPath(); s.winePath = wiz.winePath(); s.dllOrigin = wiz.dllOrigin();
        s.save(settingsPath());
    }
    auto *lf = new LiveFlow(&app);
    Shortcuts keys;
    keys.bind();
    // Another language: the window is made again with it, where the old one was; Live Flow keeps running.
    QPointer<MainWindow> w;
    std::function<void(const QRect &, int)> open = [&](const QRect &geometry, int page) {
        w = new MainWindow(lf, settingsPath());
        w->setAttribute(Qt::WA_DeleteOnClose, false);
        QObject::connect(&keys, &Shortcuts::toggled, w, &MainWindow::toggle);
        QDBusConnection::sessionBus().connect({}, "/App", "org.dlss5.LiveFlow", "show", w, SLOT(bringUp()));
        QObject::connect(w, &MainWindow::languageRequested, w, [&](const QString &code) {
            applyLanguage(code);
            MainWindow *old = w;
            const QRect g = old->geometry(); const int page = old->page();
            old->hide(); old->deleteLater();
            open(g, page);
        });
        if (geometry.isValid()) w->setGeometry(geometry);
        w->showPage(page);
        if (geometry.isValid() || !cli.isSet("tray")) w->show();
        else w->showInTray();
    };
    open({}, MainWindow::Home);
    if (cli.isSet("game")) w->applyGamePreset(cli.value("game"));
    const int r = app.exec();
    delete w;
    return r;
}

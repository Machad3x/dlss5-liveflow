#include "LiveFlow.h"
#include "MainWindow.h"
#include "NgxDll.h"
#include "SetupWizard.h"
#include "Shortcuts.h"
#include "Style.h"
#include <QStandardPaths>
#include "Settings.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QWidget>
#include <cstdio>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("dlss5-liveflow");
    QApplication::setDesktopFileName("dlss5-liveflow");
    QApplication::setWindowIcon(appIcon());
    QCommandLineParser cli;
    cli.addHelpOption();
    cli.addOption({"headless-on", "Liga o Live Flow sem janela (teste)."});
    cli.addOption({"screen", "Com --headless-on: tela inteira em vez de janela."});
    cli.addOption({"dll", "Caminho da nvngx_dlssnr.dll.", "path"});
    cli.addOption({"fg", "Com --headless-on: FLOW MFG com este multiplicador (2-6).", "n"});
    cli.addOption({"passes", "Com --headless-on: passadas da rede por quadro (1-3).", "n"});
    cli.process(app);

    if (cli.isSet("headless-on")) {
        Settings s = Settings::load(settingsPath());
        if (cli.isSet("dll")) s.dllPath = cli.value("dll");
        if (cli.isSet("screen")) s.mode = Settings::Mode::Screen;
        if (cli.isSet("fg")) { s.fgEnabled = true; s.fgMultiplier = cli.value("fg").toInt(); }
        if (cli.isSet("passes")) s.passes = qBound(1, cli.value("passes").toInt(), 3);
        auto *lf = new LiveFlow(&app);
        QObject::connect(lf, &LiveFlow::stateChanged, [&](LiveFlow::State st, const QString &m) {
            std::printf("state %d %s\n", int(st), qPrintable(m)); std::fflush(stdout);
            if (st == LiveFlow::State::Error || (st == LiveFlow::State::Off && !m.isEmpty())) app.exit(st == LiveFlow::State::Error ? 1 : 0);
        });
        QObject::connect(lf, &LiveFlow::stats, [](double fps, double ms, QSize sz) {
            std::printf("fps %.0f net %.2f ms %dx%d\n", fps, ms, sz.width(), sz.height()); std::fflush(stdout);
        });
        QObject::connect(lf, &LiveFlow::restoreTokenChanged, [&s](const QByteArray &t) { s.restoreToken = t; s.save(settingsPath()); });
        lf->start(s);
        return app.exec();
    }
    Settings s = Settings::load(settingsPath());
    if (!validateNgxDll(s.dllPath).ok) {
        SetupWizard wiz(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/ngx");
        if (wiz.exec() != QDialog::Accepted) return 0;
        s.dllPath = wiz.dllPath(); s.winePath = wiz.winePath();
        s.save(settingsPath());
    }
    auto *lf = new LiveFlow(&app);
    MainWindow w(lf, settingsPath());
    Shortcuts keys;
    QObject::connect(&keys, &Shortcuts::toggled, &w, &MainWindow::toggle);
    keys.bind();
    w.show();
    return app.exec();
}

#pragma once
#include <QScreen>
#include "Looks.h"
#include <QByteArray>
#include <QJsonObject>
#include <QMap>
#include <QString>

LookParams defaultParams(); // Natural with the original's starting intensity 1.8

class Settings {
public:
    enum class Mode { Window, Screen };
    QString look = "Natural";
    LookParams params = defaultParams();
    Mode mode = Mode::Window;
    bool fgEnabled = false;
    QString fgEngine = "flow"; // "flow" (FLOW MFG), "dlss" (DLSS Frame Generation), "fsr" (FSR 3.1) or "anr" (ANR FG)
    int fgMultiplier = 2;
    int passes = 1; // network runs per frame, 1-3
    bool upscaler = false; // Upscaling: the network runs at resScale and srEngine brings it back
    QString srEngine = "dlss"; // "dlss" (DLSS SR, in the network's process), "anr" (ANR SR, in the app) or "detail" (the capture plus the network's change, in the app)
    bool dlssSr() const { return upscaler && srEngine == "dlss"; }
    int resScale = 67;     // with upscaler: % of the capture's size, 33, 50, 58, 67 or 100 (DLAA)
    int srPreset = 0;      // DLSS SR model: 0 DLSS's pick per mode, 10-13 presets J, K, L, M
    int netScale() const { return upscaler ? resScale : 100; } // off: full size (DLAA)
    int model = 0;  // DLSSNR.Hint.Render.Preset: 0 the fast model, 1 the slow one (310.9.16 has both)
    bool hudEnabled = true; // the HUD's global switch: off hides it and keeps the choice of stats
    bool hudFps = false, hudFrameTime = false, hudNet = false, hudLatency = false; // stats drawn over the video
    bool hudOn() const { return hudEnabled && (hudFps || hudFrameTime || hudNet || hudLatency); }
    bool autoGpu = true;  // model and resolution scale follow the detected GPU generation
    QString dllPath, winePath;
    QString protonPath; // the last Wine or Proton picked: what "with Proton" returns to while winePath is the native one
    bool closeToTray = true; // closing the window keeps the app in the tray
    QString dllOrigin; // "downloaded", "manual" or "" (none): only a downloaded DLL gets the updater
    QString monitor; // Whole screen: a QScreen name, or "" = Auto (the primary monitor)
    QString language = "en"; // a code from languages(): "en" or "pt_BR"
    QByteArray restoreToken;
    QMap<QString, QJsonObject> games; // captured window's class -> pipeline overrides, applied when it is captured

    static Settings load(const QString &path); // missing or corrupt file -> defaults
    bool save(const QString &path) const;
    QJsonObject gameProfile() const; // the pipeline fields only: what a game profile stores
    bool usesDlssFg() const; // here or in a game's profile, which can take over at any time
    void applyGameProfile(const QJsonObject &o); // keys the object lacks keep their current value
    // The CLI's declarative config: --preset applies a look by name, --game a stored profile by key.
    void applyCliSelection(const QString &preset, const QString &game);
};

QString settingsPath();

// The monitor for Whole screen: the named one when it is connected, else the primary.
QScreen *captureScreen(const QString &name);

#include "Settings.h"
#include <QGuiApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <algorithm>

LookParams defaultParams() {
    LookParams p = lookByName("Natural");
    p.intensity = 1.8f;
    return p;
}

static void applyJson(Settings &s, const QJsonObject &o) {
    auto str = [&](const char *k, QString &v) { if (o.contains(k)) v = o[k].toString(); };
    auto boolean = [&](const char *k, bool &v) { if (o.contains(k)) v = o[k].toBool(v); };
    auto integer = [&](const char *k, int &v) { if (o.contains(k)) v = o[k].toInt(v); };
    str("look", s.look);
    const QJsonObject p = o["params"].toObject();
    if (!p.isEmpty()) {
        s.params.style = p["style"].toInt(s.params.style);
        s.params.autoMask = p["autoMask"].toBool(s.params.autoMask);
        auto pn = [&](const char *k, float &v) { if (p.contains(k)) v = float(p[k].toDouble(v)); };
        pn("intensity", s.params.intensity); pn("localTone", s.params.localTone);
        pn("localStructure", s.params.localStructure); pn("skinStructure", s.params.skinStructure);
        s.params = clampParams(s.params);
    }
    if (o.contains("mode")) s.mode = o["mode"].toString() == "screen" ? Settings::Mode::Screen : Settings::Mode::Window;
    boolean("fgEnabled", s.fgEnabled);
    str("fgEngine", s.fgEngine);
    if (s.fgEngine != "dlss" && s.fgEngine != "fsr" && s.fgEngine != "anr") s.fgEngine = "flow";
    integer("fgMultiplier", s.fgMultiplier);
    s.fgMultiplier = std::clamp(s.fgMultiplier, 2, 6);
    integer("passes", s.passes);
    s.passes = std::clamp(s.passes, 1, 3);
    integer("model", s.model);
    s.model = std::clamp(s.model, 0, 1);
    integer("resScale", s.resScale);
    if (s.resScale != 33 && s.resScale != 50 && s.resScale != 58 && s.resScale != 100) s.resScale = 67;
    integer("srPreset", s.srPreset);
    if (s.srPreset < 10 || s.srPreset > 13) s.srPreset = 0;
    boolean("upscaler", s.upscaler);
    str("srEngine", s.srEngine);
    if (s.srEngine != "anr" && s.srEngine != "detail") s.srEngine = "dlss";
    boolean("hudEnabled", s.hudEnabled);
    boolean("hudFps", s.hudFps); boolean("hudFrameTime", s.hudFrameTime); boolean("hudNet", s.hudNet); boolean("hudLatency", s.hudLatency);
    if (o.contains("hud") && !o.contains("hudFps")) s.hudFps = o["hud"].toBool(); // file from before the HUD card
    str("dllPath", s.dllPath);
    str("dllOrigin", s.dllOrigin);
    boolean("autoGpu", s.autoGpu);
    str("winePath", s.winePath);
    str("protonPath", s.protonPath);
    boolean("closeToTray", s.closeToTray);
    str("language", s.language);
    str("monitor", s.monitor);
    if (o.contains("restoreToken")) s.restoreToken = QByteArray::fromBase64(o["restoreToken"].toString().toLatin1());
}

Settings Settings::load(const QString &path) {
    Settings s;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return s;
    const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    if (o.isEmpty()) return s;
    applyJson(s, o);
    const QJsonObject g = o["games"].toObject();
    for (auto it = g.begin(); it != g.end(); ++it) s.games[it.key()] = it.value().toObject();
    return s;
}

bool Settings::save(const QString &path) const {
    QJsonObject p{{"style", params.style}, {"autoMask", params.autoMask}, {"intensity", params.intensity},
                  {"localTone", params.localTone}, {"localStructure", params.localStructure},
                  {"skinStructure", params.skinStructure}};
    QJsonObject o{{"look", look}, {"params", p}, {"mode", mode == Mode::Screen ? "screen" : "window"},
                  {"fgEnabled", fgEnabled}, {"fgEngine", fgEngine}, {"fgMultiplier", fgMultiplier}, {"passes", passes}, {"model", model}, {"resScale", resScale}, {"upscaler", upscaler}, {"srEngine", srEngine}, {"srPreset", srPreset}, {"hudEnabled", hudEnabled}, {"hudFps", hudFps}, {"hudFrameTime", hudFrameTime}, {"hudNet", hudNet}, {"hudLatency", hudLatency}, {"dllPath", dllPath}, {"dllOrigin", dllOrigin}, {"autoGpu", autoGpu},
                  {"winePath", winePath}, {"protonPath", protonPath}, {"closeToTray", closeToTray}, {"language", language}, {"monitor", monitor}, {"restoreToken", QString::fromLatin1(restoreToken.toBase64())}};
    QJsonObject g;
    for (auto it = games.constBegin(); it != games.constEnd(); ++it) g[it.key()] = it.value();
    o.insert("games", g);
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile f(path); // atomic: never leaves a half-written settings file
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(QJsonDocument(o).toJson());
    return f.commit();
}

QJsonObject Settings::gameProfile() const {
    // the pipeline fields only: the machine-level ones (DLL, Wine, language, monitor, mode) stay global
    QJsonObject p{{"style", params.style}, {"autoMask", params.autoMask}, {"intensity", params.intensity},
                  {"localTone", params.localTone}, {"localStructure", params.localStructure},
                  {"skinStructure", params.skinStructure}};
    return {{"look", look}, {"params", p}, {"fgEnabled", fgEnabled}, {"fgEngine", fgEngine}, {"fgMultiplier", fgMultiplier},
            {"passes", passes}, {"model", model}, {"resScale", resScale}, {"upscaler", upscaler}, {"srEngine", srEngine}, {"srPreset", srPreset}};
}

bool Settings::usesDlssFg() const {
    if (fgEnabled && fgEngine == "dlss") return true;
    return std::any_of(games.begin(), games.end(), [](const QJsonObject &g) { return g["fgEnabled"].toBool() && g["fgEngine"].toString() == "dlss"; });
}

void Settings::applyGameProfile(const QJsonObject &o) { applyJson(*this, o); }

void Settings::applyCliSelection(const QString &preset, const QString &game) {
    if (!preset.isEmpty()) {
        bool found = false;
        const LookParams p = lookByName(preset, &found);
        if (found) { look = preset; params = p; }
    }
    if (!game.isEmpty() && games.contains(game)) applyGameProfile(games[game]);
}

QString settingsPath() {
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + "/settings.json";
}

QScreen *captureScreen(const QString &name) {
    for (QScreen *s : QGuiApplication::screens()) if (!name.isEmpty() && s->name() == name) return s;
    return QGuiApplication::primaryScreen();
}

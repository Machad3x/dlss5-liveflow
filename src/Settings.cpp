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

Settings Settings::load(const QString &path) {
    Settings s;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return s;
    const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    if (o.isEmpty()) return s;
    auto str = [&](const char *k, QString &v) { if (o.contains(k)) v = o[k].toString(); };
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
    s.mode = o["mode"].toString() == "screen" ? Mode::Screen : Mode::Window;
    s.fgEnabled = o["fgEnabled"].toBool(false);
    s.fgEngine = o["fgEngine"].toString();
    if (s.fgEngine != "dlss" && s.fgEngine != "fsr") s.fgEngine = "flow";
    s.fgMultiplier = std::clamp(o["fgMultiplier"].toInt(2), 2, 6);
    s.passes = std::clamp(o["passes"].toInt(1), 1, 3);
    s.model = std::clamp(o["model"].toInt(0), 0, 1);
    s.resScale = o["resScale"].toInt(67);
    if (s.resScale != 33 && s.resScale != 50 && s.resScale != 58 && s.resScale != 100) s.resScale = 67;
    s.srPreset = o["srPreset"].toInt(0);
    if (s.srPreset < 10 || s.srPreset > 13) s.srPreset = 0;
    s.upscaler = o["upscaler"].toBool(false);
    str("dllPath", s.dllPath);
    str("winePath", s.winePath);
    str("language", s.language);
    str("monitor", s.monitor);
    s.restoreToken = QByteArray::fromBase64(o["restoreToken"].toString().toLatin1());
    return s;
}

bool Settings::save(const QString &path) const {
    QJsonObject p{{"style", params.style}, {"autoMask", params.autoMask}, {"intensity", params.intensity},
                  {"localTone", params.localTone}, {"localStructure", params.localStructure},
                  {"skinStructure", params.skinStructure}};
    QJsonObject o{{"look", look}, {"params", p}, {"mode", mode == Mode::Screen ? "screen" : "window"},
                  {"fgEnabled", fgEnabled}, {"fgEngine", fgEngine}, {"fgMultiplier", fgMultiplier}, {"passes", passes}, {"model", model}, {"resScale", resScale}, {"upscaler", upscaler}, {"srPreset", srPreset}, {"dllPath", dllPath},
                  {"winePath", winePath}, {"language", language}, {"monitor", monitor}, {"restoreToken", QString::fromLatin1(restoreToken.toBase64())}};
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile f(path); // atomic: never leaves a half-written settings file
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(QJsonDocument(o).toJson());
    return f.commit();
}

QString settingsPath() {
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + "/settings.json";
}

QScreen *captureScreen(const QString &name) {
    for (QScreen *s : QGuiApplication::screens()) if (!name.isEmpty() && s->name() == name) return s;
    return QGuiApplication::primaryScreen();
}

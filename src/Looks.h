#pragma once
#include <QList>
#include <QPair>
#include <QString>

// Parameters of the DLSS 5 network (DLSSNR.*) plus the app-side intensity.
struct LookParams {
    int style = 1;
    bool autoMask = true;
    float intensity = 1.0f, localTone = 0.5f, localStructure = 1.0f, skinStructure = -1.0f;
};

// The original app's presets (preferences.py LOOKS), in its order.
const QList<QPair<QString, LookParams>> &looks();
LookParams lookByName(const QString &name, bool *found = nullptr);
LookParams clampParams(LookParams p);

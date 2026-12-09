#include "Looks.h"
#include <algorithm>

const QList<QPair<QString, LookParams>> &looks() {
    static const QList<QPair<QString, LookParams>> table = {
        {"Faithful", {0, true, 0.70f, 0.25f, 0.75f, -1.0f}},
        {"Natural", {1, true, 1.00f, 0.50f, 1.00f, -1.0f}},
        {"Strong / Cinematic", {2, true, 1.00f, 0.90f, 1.50f, 1.0f}},
        {"Extreme / Overdrive", {2, true, 1.00f, 1.50f, 1.50f, 1.5f}},
    };
    return table;
}

LookParams lookByName(const QString &name, bool *found) {
    for (const auto &l : looks())
        if (l.first == name) { if (found) *found = true; return l.second; }
    if (found) *found = false;
    return looks()[1].second;
}

LookParams clampParams(LookParams p) {
    p.style = std::clamp(p.style, 0, 2);
    p.intensity = std::clamp(p.intensity, 0.0f, 3.0f);
    p.localTone = std::clamp(p.localTone, 0.0f, 2.0f);
    p.localStructure = std::clamp(p.localStructure, 0.0f, 2.0f);
    p.skinStructure = std::clamp(p.skinStructure, -1.0f, 2.5f);
    return p;
}

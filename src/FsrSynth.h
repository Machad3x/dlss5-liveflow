#pragma once
#include <QByteArray>
#include <QImage>
#include <QString>
#include <memory>

// FidelityFX optical flow + frame interpolation on a Vulkan device of its own (kept apart from Qt's Vulkan headers).
class FsrSynth {
public:
    FsrSynth();
    ~FsrSynth();
    bool init(QString *why);
    // Takes `real` (RGBA8888) as the new back buffer, `mv` as the game's motion (RG16F current -> previous in pixels,
    // empty = zero) and returns the frame halfway from the previous one; null after a reset or on failure.
    QImage interpolate(const QImage &real, const QByteArray &mv, bool reset, double frameTimeMs);
private:
    struct Impl;
    std::unique_ptr<Impl> d;
};

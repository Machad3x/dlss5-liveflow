#pragma once
#include "VkCompute.h"
#include <QByteArray>
#include <QImage>
#include <QPointF>
#include <memory>

class AnrDevice;

// Apex Neural Rendering's Super Resolution on the network's result: from the size the network ran at to the window's.
// It runs in the app, so it is the same with a Proton or without one, while the network is on the next frame.
class AnrSr {
public:
    explicit AnrSr(std::shared_ptr<AnrDevice> dev);
    ~AnrSr();
    bool init(QString *why);
    bool prepare(QSize small, QSize size); // creates it for these sizes now
    // small, its motion (RG16F, current -> previous in its pixels; empty: none) and jitter (LfJitter's convention), up to
    // `size`. The result is on the app's card when onGpu, else in *image. False when it failed.
    bool upscale(const QImage &small, const QByteArray &motion, QPointF jitter, bool reset, QSize size, GpuFrame *frame, QImage *image);
    bool onGpu() const; // frames can go to the app's card without the host
private:
    struct Impl;
    std::unique_ptr<Impl> d;
};

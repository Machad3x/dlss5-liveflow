#pragma once
#include <QImage>
#include <QList>

// A frame generator: the frames between the previous real frame and this one.
class IFrameGen {
public:
    virtual ~IFrameGen() = default;
    // Empty for the first frame, after a reset and for the pair that starts the history.
    virtual QList<QImage> generate(const QImage &real, int count, double interval, bool reset) = 0;
    virtual int maxMultiplier() const { return 6; } // generated + real frames per real frame
};

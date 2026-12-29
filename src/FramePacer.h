#pragma once
#include <QList>
#include <QtGlobal>

// When to show the frames of one real-frame interval: the generated ones and then the real one,
// evenly spaced by the mean real interval / multiplier, never closer than the display refresh. The generated frames take
// time to make: the schedule starts after it (its mean, so a slower frame now and then does not shift the pace).
class FramePacer {
public:
    void setRefreshNs(qint64 ns) { m_refreshNs = ns; }
    void onRealFrame(qint64 arrivalNs);
    int frames(int multiplier) const; // how many to show for the last real frame, itself included; 0 without one
    // Target instants (ns, same clock as onRealFrame) of `n` frames that were ready at readyNs; the last is the real frame.
    QList<qint64> schedule(int n, qint64 readyNs);
    qint64 intervalNs() const { return m_intervalNs; }
private:
    qint64 m_refreshNs = 16666667, m_last = -1, m_intervalNs = 0, m_workNs = 0; // m_workNs: mean time from a frame's arrival to its generated ones being ready
    bool m_stalled = false; // the last frame came after a pause
};

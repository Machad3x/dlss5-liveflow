#pragma once
#include <QList>
#include <QtGlobal>

// When to show the frames of one real-frame interval: the generated ones and then the real one,
// evenly spaced by the mean real interval / multiplier, never closer than the display refresh.
class FramePacer {
public:
    void setRefreshNs(qint64 ns) { m_refreshNs = ns; }
    void onRealFrame(qint64 arrivalNs);
    // Target instants (ns, same clock as onRealFrame) from the last arrival; the last is the real frame.
    QList<qint64> schedule(int multiplier) const;
    qint64 intervalNs() const { return m_intervalNs; }
private:
    qint64 m_refreshNs = 16666667, m_last = -1, m_intervalNs = 0;
    bool m_stalled = false; // the last frame came after a pause
};

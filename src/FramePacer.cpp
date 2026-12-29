#include "FramePacer.h"
#include <cmath>

void FramePacer::onRealFrame(qint64 arrivalNs) {
    if (m_last >= 0) {
        const qint64 d = arrivalNs - m_last;
        // smoothed; a stall (> 250 ms: a still window sends no frames) is not an interval and leaves the average alone
        m_stalled = d > 250000000;
        if (!m_stalled) m_intervalNs = m_intervalNs == 0 ? d : (m_intervalNs * 7 + d) / 8;
    }
    m_last = arrivalNs;
}

int FramePacer::frames(int multiplier) const {
    if (m_last < 0) return 0;
    if (m_stalled || m_intervalNs <= 0 || m_refreshNs <= 0) return 1; // nothing to fill in between: show it now
    return qBound(1, qMin(multiplier, int(std::floor(double(m_intervalNs) / m_refreshNs + 0.15)) /* sources run a little fast or slow */), 6);
}

QList<qint64> FramePacer::schedule(int n, qint64 readyNs) {
    if (n < 1 || m_last < 0) return {};
    if (n == 1) return {m_last};
    // a one-off (the first frame builds the shaders, for seconds) must not weigh on the mean
    const qint64 work = qBound<qint64>(0, readyNs - m_last, m_intervalNs);
    m_workNs = m_workNs == 0 ? work : (m_workNs * 7 + work) / 8;
    const qint64 start = qMax(m_last + m_workNs, readyNs);
    QList<qint64> out;
    for (int k = 0; k < n; k++) out << start + m_intervalNs * k / n;
    return out;
}

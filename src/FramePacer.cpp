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

QList<qint64> FramePacer::schedule(int multiplier) const {
    if (m_last < 0) return {};
    if (m_stalled) return {m_last}; // nothing to fill in between: show it now
    int n = 1;
    if (m_intervalNs > 0 && m_refreshNs > 0)
        n = qBound(1, qMin(multiplier, int(std::floor(double(m_intervalNs) / m_refreshNs + 0.15)) /* sources run a little fast or slow */), 6);
    QList<qint64> out;
    for (int k = 0; k < n; k++) out << m_last + m_intervalNs * k / n;
    return out;
}

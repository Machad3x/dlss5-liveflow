#include "FramePacer.h"
#include <cmath>

void FramePacer::onRealFrame(qint64 arrivalNs) {
    if (m_last >= 0) {
        const qint64 d = arrivalNs - m_last;
        // smoothed; a stall (> 250 ms) restarts the average instead of skewing it
        m_intervalNs = (m_intervalNs == 0 || d > 250000000) ? d : (m_intervalNs * 7 + d) / 8;
    }
    m_last = arrivalNs;
}

QList<qint64> FramePacer::schedule(int multiplier) const {
    if (m_last < 0) return {};
    int n = 1;
    if (m_intervalNs > 0 && m_refreshNs > 0)
        n = qBound(1, qMin(multiplier, int(std::floor(double(m_intervalNs) / m_refreshNs + 0.15)) /* sources run a little fast or slow */), 6);
    QList<qint64> out;
    for (int k = 0; k < n; k++) out << m_last + m_intervalNs * k / n;
    return out;
}

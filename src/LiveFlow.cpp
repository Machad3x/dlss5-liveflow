#include "LiveFlow.h"
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <chrono>
#include <functional>
#include <unistd.h>
#include "AnrDevice.h" // first: Vulkan before Qt's
#include "AnrFg.h"
#include "AnrSdk.h"
#include "AnrSr.h"
#include "DlssFg.h"
#include "FsrFg.h"
#include "DlssgOpen.h"
#include "FrameGen.h"
#include "KWinScripts.h"
#include "NgxDll.h"
#include "Overlay.h"
#include "PwStream.h"
#include "ScreenCast.h"
#include "VkCompute.h"
#include "WineEnv.h"
#include "WorkerClient.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QStringList>
#include <QFileInfo>
#include <QGuiApplication>
#include <QPainter>
#include <QScreen>
#include <QStandardPaths>

// The worker creates the network once at the largest screen's size; any window up to it costs no
// re-creation, and a smaller frame only costs its own size (the network runs on a subrect).
static QSize maxNetSize() {
    QSize m(1, 1);
    for (QScreen *s : QGuiApplication::screens()) m = m.expandedTo(s->geometry().size() * s->devicePixelRatio());
    return m.boundedTo({8192, 8192}); // the worker's protocol limit
}

static constexpr qint64 kLogBytes = 5 << 20; // hours of use, at a line per second

QString srDllDir() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/ngx"; }

static qint64 steadyNs() { return std::chrono::steady_clock::now().time_since_epoch().count(); }

static double halton(int i, int base) {
    double f = 1, r = 0;
    for (; i > 0; i /= base) { f /= base; r += f * (i % base); }
    return r;
}
int jitterPhases(int scalePercent) { const double r = 100.0 / qBound(1, scalePercent, 100); return qRound(8 * r * r / 8) * 8; }
QPointF haltonJitter(int i) { return {halton(i + 1, 2) - 0.5, halton(i + 1, 3) - 0.5}; }

QImage jitteredDownscale(const QImage &fullIn, QSize out, QPointF j) {
    const QImage full = fullIn.format() == QImage::Format_RGBA8888 ? fullIn : fullIn.convertToFormat(QImage::Format_RGBA8888);
    QImage o(out, QImage::Format_RGBA8888);
    const double sx = double(full.width()) / out.width(), sy = double(full.height()) / out.height();
    const int W = full.width(), H = full.height();
    // per column: the two source columns and the weight, shared by every row
    QVector<int> x0(out.width()), x1(out.width()); QVector<int> wx(out.width());
    for (int x = 0; x < out.width(); x++) {
        const double fx = qBound(0.0, (x + 0.5 + j.x()) * sx - 0.5, double(W - 1));
        x0[x] = int(fx); x1[x] = qMin(x0[x] + 1, W - 1); wx[x] = int((fx - x0[x]) * 256);
    }
    for (int y = 0; y < out.height(); y++) {
        const double fy = qBound(0.0, (y + 0.5 + j.y()) * sy - 0.5, double(H - 1));
        const int y0 = int(fy), y1 = qMin(y0 + 1, H - 1), wy = int((fy - y0) * 256);
        const uchar *r0 = full.constScanLine(y0), *r1 = full.constScanLine(y1);
        uchar *d = o.scanLine(y);
        for (int x = 0; x < out.width(); x++) {
            const uchar *a = r0 + x0[x] * 4, *b = r0 + x1[x] * 4, *c = r1 + x0[x] * 4, *e = r1 + x1[x] * 4;
            for (int k = 0; k < 4; k++) {
                const int top = a[k] * (256 - wx[x]) + b[k] * wx[x], bot = c[k] * (256 - wx[x]) + e[k] * wx[x];
                d[x * 4 + k] = uchar((top * (256 - wy) + bot * wy + 32768) >> 16);
            }
        }
    }
    return o;
}

QSize netInputSize(QSize capture, int scalePercent, QSize cap) {
    auto even = [](double v) { return qMax(2, 2 * qRound(v / 2)); };
    QSize s(even(capture.width() * scalePercent / 100.0), even(capture.height() * scalePercent / 100.0));
    if (s.width() > cap.width() || s.height() > cap.height()) s = s.scaled(cap, Qt::KeepAspectRatio);
    return s;
}

LfNetParams toNetParams(const LookParams &p) {
    return {qMin(p.intensity, 1.0f), p.localTone, p.localStructure, p.skinStructure, uint32_t(p.style), p.autoMask ? 1u : 0u, 0u};
}

QString workerExePath() {
    const QString dir = QCoreApplication::applicationDirPath();
    for (const QString &p : {dir + "/worker/nvngx.dll.exe", dir + "/../lib/dlss5-liveflow/nvngx.dll.exe"})
        if (QFileInfo::exists(p)) return QFileInfo(p).canonicalFilePath();
    return {};
}

QString nativeWorkerPath() {
    const QString dir = QCoreApplication::applicationDirPath();
    for (const QString &p : {dir + "/dlss5-net", dir + "/../lib/dlss5-liveflow/dlss5-net"})
        if (QFileInfo(p).isExecutable()) return QFileInfo(p).canonicalFilePath();
    return {};
}

QList<WineInfo> findRunners() { return findRunners(findWines(), !nativeWorkerPath().isEmpty()); }

bool nativeSrBuilt() {
#ifdef LF_HAVE_DLSS_FG // the same SDK
    return true;
#else
    return false;
#endif
}

WineInfo runnerFor(const Settings &s) { return chooseRunner(findRunners(), s.winePath, s.dlssSr() && !nativeSrBuilt()); }

LiveFlow::LiveFlow(QObject *parent) : QObject(parent) {
    qRegisterMetaType<QSharedPointer<QImage>>();
    m_hideTimer.setSingleShot(true);
    m_hideTimer.setInterval(500);
    connect(&m_hideTimer, &QTimer::timeout, this, [this] { log("network stalled: hiding overlay"); if (m_overlay) m_overlay->hideOverlay(); });
    // a worker that never answers (hung, or Wine stuck on a crash) is a failure, not a pause
    m_stallTimer.setSingleShot(true);
    m_stallTimer.setInterval(5000);
    connect(&m_stallTimer, &QTimer::timeout, this, [this] { finish(State::Error, QCoreApplication::translate("LiveFlow", "The network stopped responding.")); });
    m_aheadTimer.setSingleShot(true);
    m_aheadTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_aheadTimer, &QTimer::timeout, this, &LiveFlow::prepareNext);
    m_statsTimer.setInterval(1000);
    connect(&m_statsTimer, &QTimer::timeout, this, [this] {
        if (const int onScreen = m_overlay ? m_overlay->takeShown() : -1; onScreen >= 0) m_shownFrames = onScreen; // what got there, not what was made
        emit stats(m_frames, m_netMs, m_size, m_shownFrames);
        if (hudOn() && !m_paused) { m_hudFpsHist.append(m_frames); if (m_hudFpsHist.size() > 48) m_hudFpsHist.removeFirst(); renderHud(); }
        // the last frame's times, then means over the second: prepare, gain + frame generation, the wait for a captured frame
        if (m_frames) log(QString("fps=%1 out_fps=%7 net_ms=%2 latency_ms=%3 assist_ms=%4 size=%5x%6").arg(m_frames).arg(m_netMs, 0, 'f', 2)
                              .arg(m_latencyMs, 0, 'f', 1).arg(m_assistMs, 0, 'f', 1).arg(m_size.width()).arg(m_size.height()).arg(m_shownFrames)
                          + QString(" cap_fps=%1 trip_ms=%2 prep_ms=%3 post_ms=%4 wait_ms=%5 ahead=%6 on_card=%7").arg(m_captured).arg(m_turnMs, 0, 'f', 1)
                              .arg(m_sumPrep / m_frames, 0, 'f', 1).arg(m_sumPost / m_frames, 0, 'f', 1).arg(m_sumWait / m_frames, 0, 'f', 1).arg(int(m_ahead)).arg(int(m_onCard)));
        m_frames = 0; m_shownFrames = 0; m_captured = 0; m_sumPrep = m_sumPost = m_sumWait = 0;
    });
    m_clock.start();
    m_gpuPool.setMaxThreadCount(1); m_anrPool.setMaxThreadCount(1);
    m_gpuPool.setExpiryTimeout(-1); // one thread, kept
}


void LiveFlow::setState(State s, const QString &msg) {
    m_state = s;
    emit stateChanged(s, msg);
}

void LiveFlow::log(const QString &line) {
    if (m_log.isOpen() && m_log.size() > kLogBytes) m_log.close();
    if (!m_log.isOpen()) {
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
        QDir().mkpath(dir);
        m_log.setFileName(dir + "/liveflow.log");
        if (m_log.size() > kLogBytes) { // one older file is kept
            QFile::remove(dir + "/liveflow.log.1");
            QFile::rename(m_log.fileName(), dir + "/liveflow.log.1");
        }
        if (!m_log.open(QIODevice::Append | QIODevice::Text)) return;
    }
    m_log.write((QDateTime::currentDateTime().toString(Qt::ISODateWithMs) + " " + line + "\n").toUtf8());
    m_log.flush();
}

void LiveFlow::run(IFrameSource *source, INetWorker *worker, IOverlay *overlay, Settings::Mode mode) {
    m_source = source; m_worker = worker; m_overlay = overlay;
    m_pending.reset(); m_newest.reset(); m_paused = m_onCard = false; m_lastSize = {}; m_sceneCut.reset();
    if (overlay) overlay->takeShown(); // from here on
    m_turnMs = m_prepMs = m_sumPrep = m_sumPost = m_sumWait = 0; m_captured = 0; m_idleSince = -1;
    m_ahead = !qEnvironmentVariableIntValue("LF_SERIAL");
    connect(source, &IFrameSource::frame, this, &LiveFlow::onFrame);
    const QString endMsg = mode == Settings::Mode::Screen ? QCoreApplication::translate("LiveFlow", "Screen sharing was interrupted.") : QCoreApplication::translate("LiveFlow", "The captured window was closed.");
    connect(source, &IFrameSource::ended, this, [this, endMsg] { finish(State::Off, endMsg); });
    connect(worker, &INetWorker::result, this, &LiveFlow::onResult);
    // run() owns the worker's failures from here on: drop the handler startPrepared installed for the
    // Starting window, so one failed() emits stateChanged(Error) exactly once instead of twice.
    QObject::disconnect(worker, &INetWorker::failed, this, nullptr);
    connect(worker, &INetWorker::failed, this, [this](const QString &why) {
        finish(State::Error, m_native ? why + ' ' + QCoreApplication::translate("LiveFlow", "The network was running without Proton: choose a Proton under DLSS 5 network if it happens again.") : why);
    });
    m_statsTimer.start();
    setState(State::Running);
}

void LiveFlow::onFrame(QSharedPointer<QImage> img, quint64 ptsNs, const GpuFrame &onCard) {
    if (m_state != State::Running || (!onCard && (!img || img->isNull()))) return;
    m_captured++;
    m_onCard = bool(onCard);
    // the compositor's own time for the frame, when it is on our clock
    const qint64 now = steadyNs(), age = now - qint64(ptsNs);
    if (onCard) img.reset();
    m_newest = img;
    m_pending = {img, onCard, age > 0 && age < 1000000000 ? qint64(ptsNs) : now}; // newest wins; older unsent frames are dropped
    prepareNext();
}

void LiveFlow::setPaused(bool on) {
    if (on == m_paused || m_state != State::Running) return;
    m_paused = on;
    log(on ? "paused: the target is not in front" : "resumed");
    emit pausedChanged(on);
    if (on) { m_aheadTimer.stop(); m_idleSince = -1; return; }
    m_lastSize = {}; // what the network saw last is old: the history starts over
    if (!m_pending && (m_newest || (m_onCard && m_assist))) m_pending = {m_newest, {}, steadyNs(), !m_newest}; // still what the window shows
    prepareNext();
}

// The GPU work of one frame takes tens of ms and waits for the card: it runs on m_gpuPool's one thread, and `done`
// comes back to this thread, unless stop() came in between. Never two at a time (one thread), so what only the work
// touches (m_assist, m_gen, m_pacer, m_sceneCut) needs no lock. Without a GPU there is nothing to wait for: in place.
void LiveFlow::runGpu(std::function<void()> work, std::function<void()> done) {
    if (!m_assist && !m_gen && !m_anrSr) { work(); done(); return; }
    m_gpuJobs++;
    (void)QtConcurrent::run(&m_gpuPool, [this, work = std::move(work), done = std::move(done), gen = m_startGen] {
        work();
        QMetaObject::invokeMethod(this, [this, done, gen] {
            if (gen != m_startGen) return;
            m_gpuJobs--;
            done();
        }, Qt::QueuedConnection);
    });
}

// Takes the newest captured frame and makes it ready for the network. While the network is busy this waits until
// the frame will be ready just as the network frees up: earlier would only make it older.
void LiveFlow::prepareNext() {
    if (!m_worker || m_paused || m_ready || m_gpuJobs) return;
    if (!m_pending) {
        if (!m_worker->busy() && m_idleSince < 0) m_idleSince = m_clock.nsecsElapsed();
        return;
    }
    if (m_worker->busy()) {
        if (!m_ahead || (!m_assist && !m_gen)) return;
        const double left = m_turnMs - m_prepMs - 2 - (m_clock.nsecsElapsed() - m_sentAt) / 1e6;
        if (left >= 1) { m_aheadTimer.start(int(left)); return; }
    }
    if (m_idleSince >= 0) { m_sumWait += (m_clock.nsecsElapsed() - m_idleSince) / 1e6; m_idleSince = -1; }
    const QImage captured = m_pending.img ? *m_pending.img : QImage();
    GpuFrame onCard = m_pending.tex;
    const QSize size = onCard ? onCard->size : m_pending.again ? m_captureSize : captured.size();
    m_captureSize = size;
    auto r = std::make_shared<Prepared>();
    r->capturedAt = m_pending.at;
    m_pending.reset(); // a frame captured from here on is the next one
    r->seq = ++m_prepSeq;
    r->net = netInputSize(size, m_resScale, m_maxNet);
    r->full = netInputSize(size, 100, m_maxNet);
    if (m_upscaler && !m_anrUpscaler && !m_detail) r->out = r->full; // the worker's DLSS SR; at 100% it runs as DLAA (anti-aliasing only)
    // Super Resolution rebuilds the full size from frames sampled at a different sub-pixel spot each (a Halton
    // sequence, as a game's camera jitter); motion and scene cuts still see the steady frame.
    // At full size there is nothing to rebuild, and sampling between pixels would only soften the network's input.
    std::optional<QPointF> jitter;
    if (m_upscaler && !m_detail && r->net != r->full) jitter = r->jitter = haltonJitter(m_jitterIndex++ % jitterPhases(m_resScale));
    r->reset = r->net != m_lastSize;
    m_lastSize = r->net;
    // the size the generator's frames will have, if it can use the motion estimated here
    const QSize pair = m_gen && m_fgMult > 1 && m_gen->takesMotion() ? (m_detail ? size : m_upscaler ? r->full : r->net) : QSize();
    runGpu([this, r, captured, jitter, pair, onCard = std::move(onCard)]() mutable {
        const qint64 t0 = m_clock.nsecsElapsed();
        if (m_assist && !pair.isEmpty() && m_pacer.intervalNs() > 0) m_assist->setInterval(m_pacer.intervalNs() / 1e9);
        if (!m_assist || !m_assist->prepare(captured, r->net, jitter, r->reset, r->toNet, r->mvec, pair, onCard)) { // no Vulkan: the same on the CPU, without motion
            if (captured.isNull()) { r->toNet = {}; return; } // no picture to go on with
            r->mvec.clear();
            r->toNet = jitter ? jitteredDownscale(captured, r->net, *jitter)
                              : r->net != captured.size() ? captured.scaled(r->net, Qt::IgnoreAspectRatio, Qt::SmoothTransformation) : captured;
        }
        onCard.reset(); // the compositor's again
        // on the small frame (scaling the capture costs up to 8 ms at 4K); fed every submitted frame so the next compares against this one
        if (m_sceneCut.feed(r->toNet)) { r->reset = true; r->mvec.clear(); }
        r->ms = (m_clock.nsecsElapsed() - t0) / 1e6;
    }, [this, r] {
        if (m_state != State::Running || !m_worker) return;
        if (r->toNet.isNull()) {
            m_gpuLost = true;
            return finish(State::Error, QCoreApplication::translate("LiveFlow", "The GPU stopped responding. Turn it on again to start over."));
        }
        m_prepMs = m_prepMs > 0 ? m_prepMs * 0.8 + r->ms * 0.2 : r->ms;
        m_ready = r;
        sendReady();
    });
}

void LiveFlow::sendReady() {
    if (!m_ready || !m_worker || m_worker->busy()) return;
    if (m_paused) { m_ready.reset(); m_lastSize = {}; return; }
    const auto r = std::exchange(m_ready, {});
    LfNetParams np = toNetParams(m_params);
    np.passes = uint32_t(m_passes);
    if (!m_worker->submit(r->toNet, r->mvec, np, r->reset, r->out, r->jitter)) { m_lastSize = {}; return; } // the next one starts the history over
    m_inFlight = r;
    m_sentAt = m_clock.nsecsElapsed();
    m_hideTimer.start(); // the network stalled if no result comes back in time
    m_stallTimer.start();
    prepareNext();
}

void LiveFlow::renderHud() {
    // dark rounded card in the reference's style: big green fps number, stat lines, fps sparkline
    const int pad = 14, graphH = 34;
    QFont big = QGuiApplication::font(); big.setPixelSize(40); big.setBold(true);
    QFont small = QGuiApplication::font(); small.setPixelSize(15);
    const QFontMetrics bm(big), sm(small);
    const QString num = m_shownFrames > m_frames
        ? QString("%1 (%2)").arg(m_frames).arg(m_shownFrames) : QString::number(m_frames);
    const QString fpsLabel = QCoreApplication::translate("LiveFlow", "FPS");
    QStringList lines;
    if (m_hudFrame && m_frames) lines << QString(QCoreApplication::translate("LiveFlow", "%1 ms/frame")).arg(1000.0 / m_frames, 0, 'f', 1);
    if (m_hudNet) lines << QString(QCoreApplication::translate("LiveFlow", "DLSS %1 ms")).arg(m_netMs, 0, 'f', 1);
    if (m_hudLat) lines << QString(QCoreApplication::translate("LiveFlow", "Input %1 ms")).arg(m_latencyMs, 0, 'f', 1);
    int w = pad * 2 + 170; // the sparkline wants some width
    if (m_hudFps) w = qMax(w, pad + bm.horizontalAdvance(num) + 6 + sm.horizontalAdvance(fpsLabel) + pad);
    for (const QString &l : lines) w = qMax(w, pad * 2 + sm.horizontalAdvance(l));
    const int h = pad + (m_hudFps ? bm.height() + 2 : 0) + lines.size() * (sm.height() + 2)
                + (m_hudFps ? graphH + 8 : 0) + pad;
    m_hudImg = QImage(w, h, QImage::Format_ARGB32_Premultiplied);
    m_hudImg.fill(Qt::transparent);
    QPainter p(&m_hudImg);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(14, 17, 14, 215)); // dark panel, a hair green
    p.drawRoundedRect(m_hudImg.rect(), 12, 12);
    int y = pad;
    if (m_hudFps) {
        p.setFont(big); p.setPen(QColor("#76b900")); // NVIDIA green
        p.drawText(pad, y + bm.ascent(), num);
        p.setFont(small); p.setPen(QColor(168, 174, 168));
        p.drawText(pad + bm.horizontalAdvance(num) + 6, y + bm.ascent(), fpsLabel);
        y += bm.height() + 2;
    }
    p.setFont(small);
    for (const QString &l : lines) {
        p.setPen(QColor(206, 212, 206));
        p.drawText(pad, y + sm.ascent(), l);
        y += sm.height() + 2;
    }
    if (m_hudFps && m_hudFpsHist.size() > 1) {
        // fps history as a sparkline along the bottom, green on the dark panel
        double top = 1; for (double v : m_hudFpsHist) top = qMax(top, v);
        const double xw = double(w - pad * 2) / (m_hudFpsHist.size() - 1);
        QVector<QPointF> pts;
        for (int i = 0; i < m_hudFpsHist.size(); ++i)
            pts << QPointF(pad + i * xw, y + 6 + (graphH - 10) * (1.0 - m_hudFpsHist[i] / top));
        p.setPen(QPen(QColor("#76b900"), 2));
        p.drawPolyline(pts);
    }
}

void LiveFlow::onResult(const QImage &img, float gpuMs) {
    if (m_state != State::Running || !m_inFlight) return;
    m_hideTimer.stop(); m_stallTimer.stop();
    const auto sent = std::exchange(m_inFlight, {});
    const double trip = (m_clock.nsecsElapsed() - m_sentAt) / 1e6;
    m_turnMs = m_turnMs > 0 ? m_turnMs * 0.8 + trip * 0.2 : trip;
    const bool newer = m_prepSeq != sent->seq; // the assist has moved on to the next frame
    const bool reset = sent->reset || (m_fgMult > 1 && std::exchange(m_fgFresh, false));
    struct Shown { QList<QImage> frames; QList<GpuFrame> onGpu; QList<qint64> at; double ms = 0; QSize size; bool failed = false; QString problem; }; // frames in one of the two
    auto r = std::make_shared<Shown>();
    const qint64 arrived = steadyNs();
    const bool sameGpu = m_assist && m_overlay && m_overlay->gpu() == m_assist->gpu();
    r->size = img.size();
    runGpu([this, r, img, sent, arrived, sameGpu, refresh = m_refreshNs, intensity = m_params.intensity, mult = m_fgMult, detail = m_detail, reset, newer, hud = hudOn() ? m_hudImg : QImage()] {
        const qint64 t0 = m_clock.nsecsElapsed();
        const QPoint hudAt(24, 20);
        int n = 1;
        if (m_gen && mult > 1) {
            // FLOW MFG: the frames between the last real frame and this one, paced over one real interval
            m_pacer.setRefreshNs(refresh);
            m_pacer.onRealFrame(arrived);
            n = m_pacer.frames(mult);
        }
        const bool generate = m_gen && mult > 1;
        const double interval = m_pacer.intervalNs() / 1e9;
        // on the card from here to the screen, when the generator and the overlay can
        const bool onCard = sameGpu && (!generate || m_gen->onGpu());
        QImage net = img;
        GpuFrame real;
        if (m_anrSr) {
            if (!m_anrSr->upscale(img, sent->mvec, sent->jitter, sent->reset, sent->full, onCard ? &real : nullptr, &net)) { r->failed = true; return; }
        }
        if (real) real = m_assist->gainOnGpu(real, intensity, newer);
        else if (onCard) real = m_assist->gainOnGpu(net, intensity, newer, detail);
        if (generate) { // the motion prepare() found, when it is between the generator's last frame and this one
            if (m_assist && !reset && sent->seq == m_genSeq + 1) m_gen->setMotion(m_assist->pairMotion(newer));
            m_genSeq = sent->seq;
        }
        if (real) {
            r->size = real->size;
            if (generate) r->onGpu = m_gen->generateOnGpu(real, n - 1, interval, reset);
            if (r->onGpu.size() != n - 1) r->onGpu.clear();
            r->onGpu << real;
            if (!hud.isNull()) m_assist->drawHud(r->onGpu, hud, hudAt); // after the generator: the text never goes into the network
        } else {
            const QImage shown = m_assist ? m_assist->gain(net, intensity, newer, detail) : net;
            r->size = shown.size();
            if (generate) r->frames = m_gen->generate(shown, n - 1, interval, reset);
            if (r->frames.size() != n - 1) r->frames.clear();
            r->frames << shown;
            if (!hud.isNull())
                for (QImage &f : r->frames) { QPainter p(&f); p.drawImage(hudAt, hud); }
        }
        if (generate) r->problem = m_gen->problem();
        r->ms = (m_clock.nsecsElapsed() - t0) / 1e6;
        // timed once they are ready: from the arrival, the first ones would already be late
        const int count = int(real ? r->onGpu.size() : r->frames.size());
        if (count > 1) r->at = m_pacer.schedule(count, steadyNs());
        else r->at = {0};
    }, [this, r, gpuMs, sent] {
        if (m_state != State::Running) return;
        if (r->failed) {
            finish(State::Error, QCoreApplication::translate("LiveFlow", "ANR Super Resolution stopped working. Turn it on again, or choose DLSS SR under Super Resolution."));
            m_anrSr.reset();
            if (m_fgEngine == "anr") m_gen.reset(); // the same device: the next start opens another
            return;
        }
        if (r->problem != m_genProblem) { m_genProblem = r->problem; showNotices(); }
        if (r->ms > 500) log(QString("a frame took %1 ms after the network (a new size or generator builds its programs)").arg(r->ms, 0, 'f', 0));
        m_assistMs = sent->ms + r->ms;
        m_sumPrep += sent->ms; m_sumPost += r->ms;
        m_shownFrames += int(r->at.size());
        if (m_overlay && !r->onGpu.isEmpty()) m_overlay->presentGpuFrames(r->onGpu, r->at);
        else if (m_overlay) m_overlay->presentFrames(r->frames, r->at);
        m_frames++; m_netMs = gpuMs; m_size = r->size;
        // From the capture to the real frame's turn on screen, which comes after the generated ones: the closest thing to input
        // latency an external app can see.
        m_latencyMs = (qMax(steadyNs(), r->at.last()) - sent->capturedAt) / 1e6;
        prepareNext();
    });
    sendReady(); // prepared ahead: the network goes on while this result is being shown
}

void LiveFlow::finish(State s, const QString &msg) {
    if (m_state == State::Off && s == State::Off) return;
    if (!msg.isEmpty()) log(msg);
    stop();
    setState(s, msg);
}

void LiveFlow::stop() {
    ++m_startGen; // a start still preparing in the background is dropped, and a GPU job's result
    // The pool, not the last job's future: waiting for a future whose job is still queued runs it on this thread, next to
    // the one the pool is working on.
    m_gpuPool.waitForDone(); // tens of ms, or about a second when a generator is being made for a new size; after it nothing else touches the generator and its device
    m_gpuJobs = 0;
    m_aheadTimer.stop(); m_ready.reset(); m_inFlight.reset();
    m_hideTimer.stop(); m_statsTimer.stop(); m_stallTimer.stop();
    if (m_overlay) m_overlay->hideOverlay();
    m_pending.reset(); // before its stream goes: it may be one of its buffers
    if (m_source) { disconnect(m_source, nullptr, this, nullptr); m_source->close(); }
    if (m_worker) { disconnect(m_worker, nullptr, this, nullptr); m_worker->stop(); }
    // start() may still be waiting for the worker or the portal: its objects are not in run() yet.
    // Disconnected, not destroyed: stop() can run inside their own failed() signal.
    if (m_realWorker) { disconnect(m_realWorker.get(), nullptr, this, nullptr); m_realWorker->stop(); }
    if (m_realSource) { disconnect(m_realSource.get(), nullptr, this, nullptr); m_realSource->close(); }
    if (m_cast) { disconnect(m_cast.get(), nullptr, this, nullptr); m_cast->close(); }
    if (m_direct) { disconnect(m_direct.get(), nullptr, this, nullptr); m_direct->stop(); }
    if (m_kwin) { m_kwin->unloadFollow(); m_kwin->unloadExclude(); }
    m_source = nullptr; m_worker = nullptr; m_overlay = nullptr; m_pending.reset(); m_newest.reset(); m_paused = false;
    m_preparingAnr = false;
    const bool wasActive = m_state == State::Running || m_state == State::Starting;
    m_state = State::Off;
    if (wasActive) emit stateChanged(State::Off, {});
}

void LiveFlow::start(const Settings &s) {
    stop();
    setState(State::Starting);
    auto fail = [this](const QString &m) { finish(State::Error, m); };
    m_params = s.params;
    setFrameGen(s.fgEnabled, s.fgMultiplier);
    setFrameGenEngine(s.fgEngine);
    m_runNotice.clear(); m_anrFgWhy.clear();
    setPasses(s.passes);
    setResScale(s.netScale());
    setUpscaler(s.upscaler, s.srEngine);

    const NgxDllInfo dll = validateNgxDll(s.dllPath);
    if (!dll.ok) return fail(QCoreApplication::translate("LiveFlow", "DLSS 5 DLL: ") + dll.error);
    const WineInfo wine = runnerFor(s);
    if (wine.wineBin.isEmpty()) return fail(QCoreApplication::translate("LiveFlow", "No Wine/Proton found."));
    m_native = wine.native();
    const QString exe = m_native ? nativeWorkerPath() : workerExePath();
    if (exe.isEmpty()) return fail(QCoreApplication::translate("LiveFlow", "The network process (nvngx.dll.exe) was not found next to the app."));
    const QString prefix = defaultPrefixPath();
    // Prefix creation (about a minute the first time) and nvidia-smi run off the GUI thread; the rest
    // goes on here only if this start is still the current one (stop() bumps m_startGen).
    struct Prep { unsigned arch = 0; QString err; };
    auto *watch = new QFutureWatcher<Prep>(this);
    connect(watch, &QFutureWatcher<Prep>::finished, this, [this, watch, s, dll, wine, exe, prefix, gen = m_startGen] {
        watch->deleteLater();
        const Prep r = watch->result();
        if (gen != m_startGen || m_state != State::Starting) return;
        if (!r.arch) return finish(State::Error, r.err);
        startPrepared(s, dll, wine, exe, prefix, r.arch);
    });
    watch->setFuture(QtConcurrent::run([wine, prefix] {
        Prep r;
        if (wine.native()) { r.arch = detectGpuArch(&r.err); return r; }
        if (!QFileInfo::exists(prefix + "/drive_c/windows/system32/nvngx.dll") &&
            !prepareWinePrefix(wine, prefix, "/usr/lib/nvidia/wine", &r.err)) return r;
        QString ignored;
        refreshNgxRuntime(prefix, "/usr/lib/nvidia/wine", &ignored); // after a driver update; the copy there still serves if this fails
        ensureCrashDialogOff(wine, prefix, &ignored); // older prefixes; the stall watchdog covers a failure here
        r.arch = detectGpuArch(&r.err);
        return r;
    }));
}

void LiveFlow::startPrepared(const Settings &s, const NgxDllInfo &dll, const WineInfo &wine, const QString &exe, const QString &prefix, unsigned arch) {
    auto fail = [this](const QString &m) { finish(State::Error, m); };
    // Before anything is captured, a network that does not start without Proton starts again in one.
    auto workerFailed = [this, s, native = wine.native()](const QString &why) {
        const WineInfo wine = chooseRunner(findWines(), s.protonPath, false); // the user's Proton, else the first
        if (!native || wine.wineBin.isEmpty() || (s.dlssSr() && !srReady(srDllDir(), false))) return finish(State::Error, why); // nothing to fall back to
        log("without Proton: " + why + " - trying " + wine.label);
        Settings again = s; again.winePath = wine.wineBin;
        QMetaObject::invokeMethod(this, [this, again, label = wine.label, gen = m_startGen] { // not inside the worker's own signal
            if (gen != m_startGen || m_state != State::Starting) return;
            start(again);
            m_runNotice = QCoreApplication::translate("LiveFlow", "The network did not start without Proton. Using %1.").arg(label);
            showNotices();
        }, Qt::QueuedConnection);
    };
    QString err;

    if (m_gpuLost) releaseGpu();
    if (!m_vk) {
        m_vk = std::make_unique<VkCompute>();
        if (!m_vk->init(&err)) { m_vk.reset(); return fail(err); }
    }
    if (!m_realOverlay) {
        m_realOverlay = std::make_unique<Overlay>(m_vk.get());
        connect(m_realOverlay.get(), &Overlay::gpuFailed, this, [this] {
            m_gpuLost = true;
            finish(State::Error, QCoreApplication::translate("LiveFlow", "The GPU stopped responding. Turn it on again to start over."));
        });
    }
    if (prepareAnr(s, [=, this] { startPrepared(s, dll, wine, exe, prefix, arch); })) return;
    if (!attachGpu(*m_vk, &err)) return fail(QCoreApplication::translate("LiveFlow", "ANR Super Resolution is unavailable: %1").arg(err));
    m_realWorker = std::make_unique<WorkerClient>();
    m_realSource = std::make_unique<PwStream>();
    m_cast = std::make_unique<ScreenCast>();
    if (!m_kwin) {
        m_kwin = std::make_unique<KWinScripts>();
        connect(m_kwin.get(), &KWinScripts::targetGeometry, this, [this](QRect r, bool visible) {
            log(QString("target %1,%2 %3x%4 visible=%5").arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height()).arg(visible));
            if (!m_realOverlay || m_state != State::Running) return;
            if (visible && !r.isEmpty()) { setRefresh(QGuiApplication::screenAt(r.center())); m_realOverlay->setTarget(r); } else m_realOverlay->waitForTarget();
            setPaused(!visible || r.isEmpty());
        });
        connect(m_kwin.get(), &KWinScripts::targetClass, this, &LiveFlow::targetClass);
        connect(m_kwin.get(), &KWinScripts::targetMissing, this, [this] {
            if (m_state == State::Running) finish(State::Error, QCoreApplication::translate("LiveFlow", "The captured window was not found on the screen. Turn it on again, with the window in front."));
        });
    }
    const Settings::Mode mode = s.mode;
    log(QString("start mode=%1 dll=%2 (%3) wine=%4 arch=0x%5").arg(mode == Settings::Mode::Window ? "window" : "screen", s.dllPath, dll.version, wine.label).arg(arch, 0, 16));

    connect(m_realWorker.get(), &INetWorker::failed, this, [this, workerFailed](const QString &why) { if (m_state == State::Starting) workerFailed(why); });
    QPointer<QScreen> screen = captureScreen(s.monitor);
    if (mode == Settings::Mode::Screen) setRefresh(screen); // a window: the monitor it is on, once KWin says where
    connect(m_realWorker.get(), &WorkerClient::started, this, [this, mode, tok = s.restoreToken, screen] {
        if (m_state != State::Starting) return;
        // Whole screen: KWin's own feed of the chosen monitor; the portal (its dialog picks) only without it
        if (mode == Settings::Mode::Screen && screen && m_direct) {
            log("capture: KWin screencast of " + screen->name());
            m_direct->streamOutput(screen);
        } else {
            m_cast->start(mode, tok);
        }
    });
    if (mode == Settings::Mode::Screen && !m_direct) m_direct = std::make_unique<KWinScreencast>();
    if (m_direct) {
        connect(m_direct.get(), &KWinScreencast::failed, this, [this](const QString &m) { finish(State::Error, m); });
        connect(m_direct.get(), &KWinScreencast::unavailable, this, [this, mode, tok = s.restoreToken] {
            if (m_state != State::Starting) return;
            log("capture: KWin screencast not offered to this build, using the portal");
            m_cast->start(mode, tok);
        });
        connect(m_direct.get(), &KWinScreencast::closed, this, [this] {
            if (m_state == State::Running || m_state == State::Starting) finish(State::Off, QCoreApplication::translate("LiveFlow", "Screen sharing was interrupted."));
        });
        connect(m_direct.get(), &KWinScreencast::ready, this, [this, screen](quint32 node) {
            if (m_state != State::Starting) return;
            log(QString("capture node=%1 (KWin)").arg(node));
            if (!m_realSource->open(-1, node, m_assist ? m_vk.get() : nullptr)) return finish(State::Error, QCoreApplication::translate("LiveFlow", "Could not open PipeWire."));
            m_realOverlay->setFullScreen(screen);
            m_kwin->loadExclude(); // the overlay must not feed back into the capture
            run(m_realSource.get(), m_realWorker.get(), m_realOverlay.get(), Settings::Mode::Screen);
        });
    }
    connect(m_cast.get(), &ScreenCast::failed, this, [this](CaptureError, const QString &m) { finish(State::Error, m); });
    connect(m_cast.get(), &ScreenCast::ready, this, [this, mode, screen](int fd, quint32 node, QSize size, QByteArray token) {
        if (m_state != State::Starting) { ::close(fd); return; }
        emit restoreTokenChanged(token);
        log(QString("capture node=%1 size=%2x%3").arg(node).arg(size.width()).arg(size.height()));
        if (!m_realSource->open(fd, node, m_assist ? m_vk.get() : nullptr)) return finish(State::Error, QCoreApplication::translate("LiveFlow", "Could not open PipeWire."));
        if (mode == Settings::Mode::Screen) {
            m_realOverlay->setFullScreen(screen);
            m_kwin->loadExclude(); // full screen: the overlay must not feed back into the capture
        } else {
            m_realOverlay->waitForTarget();
            // KDE's portal leaves the stream size out; the first frame has the window's real size.
            auto once = std::make_shared<QMetaObject::Connection>();
            *once = connect(m_realSource.get(), &IFrameSource::frame, this, [this, once](QSharedPointer<QImage> img, quint64, const GpuFrame &onCard) {
                disconnect(*once);
                if (m_kwin && (img || onCard)) m_kwin->loadFollow({}, onCard ? onCard->size : img->size());
            });
        }
        run(m_realSource.get(), m_realWorker.get(), m_realOverlay.get(), mode);
    });
    QProcessEnvironment env = workerEnvironment(prefix, arch);
    env.insert("LF_NR_PRESET", QString::number(s.model)); // read when the worker creates the network
    env.insert("LF_SR_PRESET", QString::number(s.srPreset));
    QString workerExe = exe;
    if (s.dlssSr() && wine.native()) {
        if (!srReady(srDllDir(), true)) return fail(QCoreApplication::translate("LiveFlow", "DLSS Super Resolution was not downloaded. Turn it on again under Super Resolution."));
        env.insert("LF_SR_DIR", srDllDir());
        addNvmlShim(env);
    } else if (s.dlssSr()) {
        // The driver's NGX core loads nvngx_dlss.dll from the worker's own folder: run a copy that sits beside it.
        const QString dir = srDllDir();
        if (!isSrDll(dir + "/nvngx_dlss.dll")) return fail(QCoreApplication::translate("LiveFlow", "DLSS Super Resolution was not downloaded. Turn it on again under Super Resolution."));
        if (!prepareSrRuntime(wine, prefix, &err)) return fail(err);
        workerExe = dir + "/nvngx.dll.exe";
        if (QFileInfo(workerExe).size() != QFileInfo(exe).size() || QFileInfo(workerExe).lastModified() < QFileInfo(exe).lastModified()) {
            QFile::remove(workerExe);
            if (!QFile::copy(exe, workerExe)) return fail(QCoreApplication::translate("LiveFlow", "Could not prepare the network process for DLSS Super Resolution."));
        }
        addSrEnvironment(env);
    }
    if (!m_realWorker->start(wine, env, workerExe, s.dllPath, m_maxNet = maxNetSize(), s.dlssSr()))
        return workerFailed(QCoreApplication::translate("LiveFlow", "Could not start the network process."));
}

bool LiveFlow::attachGpu(VkCompute &vk, QString *why) {
    if (!m_assist) {
        m_assist = std::make_unique<FrameAssist>();
        if (!m_assist->init(vk)) { m_assist.reset(); log("motion estimate unavailable - running without it"); }
    }
    m_gpu = &vk;
    makeGenerator();
    showNotices();
    setRefresh(QGuiApplication::primaryScreen());
    if (!m_anrUpscaler) { m_anrSr.reset(); return true; }
    QString ignored;
    return openAnrSr(why ? why : &ignored);
}

void LiveFlow::changeFrameGen(bool on, int multiplier, const QString &engine) {
    m_gpuPool.waitForDone(); // nothing uses the generator now, and only this thread starts jobs
    setFrameGen(on, multiplier);
    setFrameGenEngine(engine);
    m_fgFresh = true; // the last frame it saw may be old
    if (m_gpu) makeGenerator();
    showNotices();
    if (m_hideTimer.isActive()) m_hideTimer.start(); // starting a generator takes a while: not the network's fault
    log(QString("frame generation changed: x%1 %2").arg(m_fgMult).arg(m_fgEngine));
}

void LiveFlow::showNotices() {
    QStringList l{m_runNotice, m_fgMult > 1 ? m_genNotice : QString(), m_fgMult > 1 ? m_genProblem : QString()};
    l.removeAll({});
    emit notice(l.join('\n'));
}

// The generator for the engine chosen, or the one kept from before; within its limits.
void LiveFlow::makeGenerator() {
    VkCompute &vk = *m_gpu;
    if (!m_gen) m_genNotice.clear();
    m_genProblem.clear();
    if (!m_gen && m_fgMult > 1 && m_fgEngine == "dlss") {
        auto g = std::make_unique<DlssFg>();
        QString why;
        if (g->init(dlssFgDir(), &why, &vk)) {
            if (g->maxMultiplier() < m_fgMult) log(QString("DLSS FG: at most x%1 on this GPU").arg(g->maxMultiplier()));
            log(QString("frame generation: DLSS FG (max x%1%2)").arg(g->maxMultiplier()).arg(dlssgOpenActive() ? ", dlssg-open" : ""));
            m_gen = std::move(g);
        } else {
            log("DLSS FG unavailable (" + why + ") - using FLOW MFG");
            m_genNotice = QCoreApplication::translate("LiveFlow", "DLSS Frame Generation is unavailable: %1 FLOW MFG is used instead.").arg(why);
        }
    }
    if (!m_gen && m_fgMult > 1 && m_fgEngine == "fsr") {
        auto g = std::make_unique<FsrFg>();
        QString why;
        if (g->init(vk, &why)) {
            if (m_fgMult > 2) log("FSR 3.1 FG: x2 only");
            m_gen = std::move(g);
            log("frame generation: FSR 3.1 FG");
        } else {
            log("FSR 3.1 FG unavailable (" + why + ") - using FLOW MFG");
            m_genNotice = QCoreApplication::translate("LiveFlow", "FSR 3.1 frame generation is unavailable: %1 FLOW MFG is used instead.").arg(why);
        }
    }
    if (!m_gen && m_fgMult > 1 && m_fgEngine == "anr") {
        QString why = m_anrFgWhy;
        std::unique_ptr<AnrFg> g;
        if (auto dev = why.isEmpty() ? anrDevice(&why) : nullptr) g = std::make_unique<AnrFg>(std::move(dev));
        if (g && g->init(&why)) {
            log(QString("frame generation: ANR FG (max x%1%2)").arg(g->maxMultiplier()).arg(g->onGpu() ? ", on the card" : ""));
            m_gen = std::move(g);
        } else {
            log("ANR FG unavailable (" + why + ") - using FLOW MFG");
            m_genNotice = QCoreApplication::translate("LiveFlow", "ANR Frame Generation is unavailable: %1 FLOW MFG is used instead.").arg(why);
        }
    }
    if (!m_gen && m_fgMult > 1) {
        auto g = std::make_unique<FrameGen>();
        if (g->init(vk)) m_gen = std::move(g);
        else log("FLOW MFG unavailable - running without frame generation");
    }
    // on every start, not only when the generator is made: it is kept from one to the next
    if (m_gen) m_fgMult = qMin(m_fgMult, m_gen->maxMultiplier());
}

std::shared_ptr<AnrDevice> LiveFlow::anrDevice(QString *why) {
    if (auto dev = m_anr.lock()) return dev;
    if (!anrReady()) { *why = QCoreApplication::translate("LiveFlow", "The ANR SDK was not downloaded. Choose ANR again to download it."); return nullptr; }
    auto dev = AnrDevice::open(anrDir(), m_gpu, why);
    m_anr = dev;
    return dev;
}

bool LiveFlow::prepareAnr(const Settings &s, std::function<void()> then) {
    const bool sr = m_anrUpscaler && !m_anrSr, fg = m_fgMult > 1 && m_fgEngine == "anr" && !m_gen && m_anrFgWhy.isEmpty();
    if ((!sr && !fg) || !anrReady()) return false; // attachGpu() says what is missing
    m_preparingAnr = true;
    setState(State::Starting);
    log("preparing ANR");
    const QSize full = m_size.isEmpty() ? QSize(1920, 1080) : m_size;
    auto *watch = new QFutureWatcher<std::shared_ptr<AnrParts>>(this);
    watch->setObjectName("anr");
    connect(watch, &QFutureWatcher<std::shared_ptr<AnrParts>>::finished, this, [this, watch, sr, fg, then = std::move(then), gen = m_startGen, t0 = m_clock.elapsed()] {
        watch->deleteLater();
        const auto p = watch->result();
        if (gen != m_startGen || m_state != State::Starting) { // turned off meanwhile; closed where another may be opening
            (void)QtConcurrent::run(&m_anrPool, [drop = std::make_unique<AnrParts>(std::move(*p))]() mutable { drop.reset(); });
            return;
        }
        m_preparingAnr = false;
        log(QString("ANR prepared in %1 ms").arg(m_clock.elapsed() - t0));
        if (sr && !p->sr) return finish(State::Error, QCoreApplication::translate("LiveFlow", "ANR Super Resolution is unavailable: %1").arg(p->why));
        if (sr) { m_anrSr = std::move(p->sr); log(QString("super resolution: ANR SR%1").arg(m_anrSr->onGpu() ? " (on the card)" : "")); }
        m_anr = p->dev;
        if (fg && p->fg) { m_gen = std::move(p->fg); log(QString("frame generation: ANR FG (max x%1)").arg(m_gen->maxMultiplier())); }
        else if (fg) m_anrFgWhy = p->fgWhy.isEmpty() ? QStringLiteral("?") : p->fgWhy;
        then();
    });
    watch->setFuture(QtConcurrent::run(&m_anrPool, [vk = m_vk.get(), dev = m_anr.lock(), sr, fg, full, small = netInputSize(full, s.netScale(), full)]() mutable {
        auto p = std::make_shared<AnrParts>();
        if (!dev) dev = AnrDevice::open(anrDir(), vk, &p->why);
        p->dev = dev;
        if (!dev) { p->fgWhy = p->why; return p; }
        if (sr) {
            auto u = std::make_unique<AnrSr>(dev);
            if (u->init(&p->why)) { u->prepare(small, full); p->sr = std::move(u); }
        }
        if (fg) {
            auto g = std::make_unique<AnrFg>(dev);
            if (g->init(&p->fgWhy)) { g->prepare(full); p->fg = std::move(g); }
        }
        return p;
    }));
    return true;
}

bool LiveFlow::openAnrSr(QString *why) {
    if (m_anrSr) return true;
    auto dev = anrDevice(why);
    if (!dev) return false;
    auto sr = std::make_unique<AnrSr>(std::move(dev));
    if (!sr->init(why)) return false;
    log(QString("super resolution: ANR SR%1").arg(sr->onGpu() ? " (on the card)" : ""));
    m_anrSr = std::move(sr);
    return true;
}

void LiveFlow::setRefresh(const QScreen *screen) {
    if (screen) m_refreshNs = qint64(1e9 / qMax(30.0, screen->refreshRate()));
}

LiveFlow::~LiveFlow() {
    stop();
    releaseGpu();
}

void LiveFlow::releaseGpu() {
    m_anrPool.waitForDone(); // it may be opening ANR next to m_vk
    qDeleteAll(findChildren<QFutureWatcherBase *>("anr")); // and one may still hold what it made
    // in this order: everything holding Vulkan objects goes before the device itself
    m_gen.reset(); m_anrSr.reset(); m_assist.reset(); m_realOverlay.reset(); m_vk.reset(); m_gpu = nullptr;
    m_gpuLost = false;
}

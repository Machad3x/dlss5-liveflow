#pragma once
#include "KWinScreencast.h"
#include "Interfaces.h"
#include "Settings.h"
#include "FrameGen.h"
#include "FrameAssist.h"
#include "FramePacer.h"
#include "NgxDll.h"
#include "WineEnv.h"
#include <QElapsedTimer>
#include <QFile>
#include <QFuture>
#include <QThreadPool>
#include <QPointer>
#include <QTimer>
#include <functional>
#include <memory>

class AnrDevice; class AnrSr; class KWinScripts; class Overlay; class QScreen; class PwStream; class ScreenCast; class VkCompute; class WorkerClient;

// The size the network runs at: scalePercent of the capture (even sides), within cap (the largest screen).
QSize netInputSize(QSize capture, int scalePercent, QSize cap);
QString srDllDir();
// Halton(2,3) sub-pixel offset in [-0.5, 0.5) for frame index i (DLSS's recommended jitter pattern).
QPointF haltonJitter(int i);
// How many jitter offsets before repeating, for a network at scalePercent of the output (DLSS guide 3.7.1.1).
int jitterPhases(int scalePercent);
// Point-samples full at out's pixel centers moved by jitter (bilinear between full's pixels), the way a
// renderer with that sub-pixel jitter would have drawn the frame at out's size.
QImage jitteredDownscale(const QImage &full, QSize out, QPointF jitter); // where nvngx_dlss.dll is downloaded (the app data ngx folder)
LfNetParams toNetParams(const LookParams &p); // the network takes intensity <= 1; above that is app-side gain
QString workerExePath(); // the Wine worker next to the app binary, or empty
bool nativeSrBuilt(); // dlss5-net was built with DLSS SR (NVIDIA's NGX SDK)
WineInfo runnerFor(const Settings &s); // what start(s) runs the network in
QString nativeWorkerPath(); // the same for the Linux worker (dlss5-net), which needs no Wine
QList<WineInfo> findRunners(); // every way to run the network on this machine

class LiveFlow : public QObject {
    Q_OBJECT
public:
    enum class State { Off, Starting, Running, Error };
    Q_ENUM(State)
    explicit LiveFlow(QObject *parent = nullptr);
    ~LiveFlow() override;
    // Real wiring: Wine worker + portal capture + overlay (+ KWin follow/exclude scripts).
    void start(const Settings &s);
    // The loop itself, over any source/worker/overlay. Does not take ownership.
    void run(IFrameSource *source, INetWorker *worker, IOverlay *overlay, Settings::Mode mode = Settings::Mode::Window);
    void stop();
    void setParams(const LookParams &p) { m_params = p; }
    LookParams params() const { return m_params; }
    void setPasses(int n) { m_passes = qBound(1, n, 3); } // live: goes with every frame
    void setResScale(int percent) { m_resScale = qBound(25, percent, 100); } // live; the overlay scales the result back up
    // The result goes back to the capture's size: by DLSS SR, which the worker must have, or here: by ANR SR (start()
    // opens it), or with "detail" as the capture itself plus the change the network made.
    void setUpscaler(bool on, const QString &engine = "dlss") { m_upscaler = on; m_anrUpscaler = on && engine == "anr"; m_detail = on && engine == "detail"; }
    int passes() const { return m_passes; }
    // Motion, gain and FLOW MFG on this device (start() does it; tools running run() directly may too).
    // False, with why: ANR SR was chosen and cannot run here.
    bool attachGpu(VkCompute &vk, QString *why = nullptr);
    void setFrameGen(bool on, int multiplier) { m_fgMult = on ? qBound(2, multiplier, 6) : 1; }
    void changeFrameGen(bool on, int multiplier, const QString &engine); // while running: the network goes on
    int frameGenMultiplier() const { return m_fgMult; } // within what the generator can do once attachGpu() ran
    void setFrameGenEngine(const QString &engine) { if (engine != m_fgEngine) { m_fgEngine = engine; m_gen.reset(); } }
    void setHud(const Settings &s) { m_hudOn = s.hudOn(); m_hudFps = s.hudFps; m_hudFrame = s.hudFrameTime; m_hudNet = s.hudNet; m_hudLat = s.hudLatency; if (!m_hudOn) { m_hudImg = {}; m_hudFpsHist.clear(); } } // stats over the video
    State state() const { return m_state; }
    void setPaused(bool on); // nothing shows (the game is not in front): the network rests, the capture goes on
    bool paused() const { return m_paused; }
    bool nextReady() const { return m_ready != nullptr; } // a frame is prepared and waits for the network
    bool preparingAnr() const { return m_preparingAnr; } // part of Starting
    // Changing to this generator while running would hold the picture back for seconds: start again instead.
    bool needsRestartFor(const QString &fgEngine) const { return fgEngine == "anr" && (m_fgEngine != "anr" || !m_gen); }
    void driverChanged() { if (m_vk) m_gpuLost = true; } // Vulkan has another driver: the next start makes a new device
signals:
    void stateChanged(LiveFlow::State state, QString message);
    void stats(double fps, double netMs, QSize size, double shownFps); // the last second; shownFps counts the generated frames too
    void pausedChanged(bool paused);
    void restoreTokenChanged(QByteArray token);
    void notice(QString message); // what the user should know while Live Flow keeps running; empty: nothing (any more)
    void targetClass(QString resourceClass); // window mode: the captured window's class, for per-game presets
private:
    friend class TestLiveFlow;
    void setState(State s, const QString &msg = {});
    void onFrame(QSharedPointer<QImage> img, quint64 ptsNs, const GpuFrame &onCard);
    void onResult(const QImage &img, float gpuMs);
    void prepareNext();
    void sendReady();
    void runGpu(std::function<void()> work, std::function<void()> done);
    void renderHud(); // the stats image over every frame, redrawn once per second
    void finish(State s, const QString &msg);
    void startPrepared(const Settings &s, const NgxDllInfo &dll, const WineInfo &wine, const QString &exe, const QString &prefix, unsigned arch);
    void log(const QString &line);
    void releaseGpu();

    State m_state = State::Off;
    quint64 m_startGen = 0;
    bool m_native = false; // the network runs without Wine
    LookParams m_params = defaultParams();
    QPointer<IFrameSource> m_source;
    QPointer<INetWorker> m_worker;
    IOverlay *m_overlay = nullptr;
    // In memory or, as a capture that stayed on the card, in tex; or (again) the one prepared last. at: when it was captured, steady_clock ns.
    struct Captured {
        QSharedPointer<QImage> img; GpuFrame tex; qint64 at = 0; bool again = false;
        explicit operator bool() const { return img || tex || again; }
        void reset() { *this = {}; }
    };
    Captured m_pending; // waiting to be prepared
    QSharedPointer<QImage> m_newest; // the last one in memory, taken or not: a still window sends no other after a pause
    bool m_paused = false;
    QSize m_lastSize, m_captureSize; // given to the network last; of the capture that came from
    SceneCut m_sceneCut;
    // the GPU helpers below use m_vk: ~LiveFlow releases them first
    std::unique_ptr<FrameAssist> m_assist;
    std::unique_ptr<IFrameGen> m_gen; // the engine chosen, or FLOW MFG; absent without a GPU
    std::unique_ptr<AnrSr> m_anrSr;
    std::weak_ptr<AnrDevice> m_anr; // shared by m_anrSr and ANR FG, gone with the last of them
    std::shared_ptr<AnrDevice> anrDevice(QString *why);
    QString m_anrFgWhy; // why ANR FG did not start this time: not tried again
    bool openAnrSr(QString *why);
    // Opening ANR takes seconds, and building its programs the first time some ten more: before anything is captured, on
    // m_anrPool's thread, with sizes likely to be the right ones.
    struct AnrParts { std::shared_ptr<AnrDevice> dev; std::unique_ptr<AnrSr> sr; std::unique_ptr<IFrameGen> fg; QString why, fgWhy; };
    bool prepareAnr(const Settings &s, std::function<void()> then); // false: nothing to prepare
    QThreadPool m_anrPool; // one thread
    bool m_preparingAnr = false;
    VkCompute *m_gpu = nullptr; // what attachGpu() got
    void makeGenerator();
    void showNotices();
    bool m_fgFresh = false; // the generator starts its history over with the next frame
    QString m_genNotice, m_genProblem, m_runNotice; // why m_gen is not the engine that was chosen; why Proton runs the network
    QString m_fgEngine = "flow";
    FramePacer m_pacer;
    qint64 m_refreshNs = 16666667; // of the monitor the overlay is on; handed to m_pacer with each frame
    void setRefresh(const QScreen *screen);
    int m_fgMult = 1, m_shownFrames = 0, m_passes = 1;
    // One frame on its way to the network. With a GPU the next one is prepared while the network works on this one.
    struct Prepared { QImage toNet; QByteArray mvec; QSize net, out, full; QPointF jitter; bool reset = false; double ms = 0; qint64 capturedAt = 0; quint64 seq = 0; };
    std::shared_ptr<Prepared> m_ready, m_inFlight; // prepared and waiting for the network; in the network
    quint64 m_genSeq = 0; // the last of them the generator got (GPU thread)
    quint64 m_prepSeq = 0; // frames handed to FrameAssist::prepare()
    bool m_ahead = true; // LF_SERIAL=1: one step at a time, to compare
    QTimer m_aheadTimer; // starts the next prepare() just in time, so the frame it takes is a fresh one
    qint64 m_sentAt = 0;
    double m_turnMs = 0, m_prepMs = 0; // running means: network round trip and prepare()
    bool m_onCard = false; // the last capture was
    int m_captured = 0; double m_sumPrep = 0, m_sumPost = 0, m_sumWait = 0; // since the last log line
    qint64 m_idleSince = -1; // ns: the network is free and no captured frame waits
    int m_resScale = 100;
    bool m_upscaler = false, m_anrUpscaler = false, m_detail = false;
    int m_jitterIndex = 0;
    QSize m_maxNet{2560, 1440};
    QThreadPool m_gpuPool; // one thread
    int m_gpuJobs = 0; // GUI thread: jobs running, queued or with the result on the way
    QTimer m_hideTimer, m_statsTimer, m_stallTimer;
    QElapsedTimer m_clock;
    int m_frames = 0; double m_netMs = 0, m_latencyMs = 0, m_assistMs = 0; QSize m_size;
    bool m_hudOn = false, m_hudFps = false, m_hudFrame = false, m_hudNet = false, m_hudLat = false;
    QList<double> m_hudFpsHist; // fps per second for the sparkline, GUI thread only
    bool hudOn() const { return m_hudOn; }
    QImage m_hudImg; // both guarded by the GUI thread (stats timer and onResult share it)
    QFile m_log;
    // owned by start()
    std::unique_ptr<VkCompute> m_vk;
    bool m_gpuLost = false; // the overlay reported a dead GPU device: the next start makes a new one
    std::unique_ptr<Overlay> m_realOverlay;
    std::unique_ptr<WorkerClient> m_realWorker;
    std::unique_ptr<PwStream> m_realSource;
    std::unique_ptr<ScreenCast> m_cast;
    std::unique_ptr<KWinScreencast> m_direct; // Whole screen on the chosen monitor, when KWin offers it
    std::unique_ptr<KWinScripts> m_kwin;
};

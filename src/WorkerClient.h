#pragma once
#include "Interfaces.h"
#include "WineEnv.h"
#include "lf_protocol.h"
#include <QImage>
#include <QObject>
#include <QProcess>
#include <QTimer>

// Runs nvngx.dll.exe --serve under Wine (or dlss5-net, the same without Wine) and feeds it frames through /dev/shm (common/lf_protocol.h).
// At most one frame in flight: submit() while busy() returns false and the caller drops the frame.
class WorkerClient : public INetWorker {
    Q_OBJECT
public:
    explicit WorkerClient(QObject *parent = nullptr);
    ~WorkerClient() override;
    // workerExe goes with the runner: the Windows program for a Wine, dlss5-net for the native one.
    // withSr: the worker also loads DLSS Super Resolution (nvngx_dlss.dll next to workerExe,
    // or for the native one the Linux library in env's LF_SR_DIR).
    bool start(const WineInfo &wine, const QProcessEnvironment &env, const QString &workerExe, const QString &dllPath, QSize maxSize, bool withSr = false);
    // Starts `program extraArgs... <shm-path>` (the real start() passes the worker and --serve <dll>).
    bool startProgram(const QString &program, const QStringList &extraArgs, const QProcessEnvironment &env, QSize maxSize);
    bool busy() const override { return m_inFlight; }
    bool isRunning() const { return m_ready; }
    // rgba: Format_RGBA8888 (converted otherwise); mvecRG16F: w*h*4 bytes or empty for no motion.
    bool submit(const QImage &rgba, const QByteArray &mvecRG16F, const LfNetParams &p, bool reset, QSize outSize = {}, QPointF jitter = {}) override;
    void stop() override;
    QString shmPath() const { return m_shmPath; }
    static void removeStaleShm(); // shared memory left by app runs that died (their pid is gone)
    static QString describeError(const QString &code); // worker error code -> message in Portuguese
signals:
    void started();
private:
    void onOutput();
    void fail(const QString &reason);
    void releaseShm();
    QProcess m_proc;
    QTimer m_helloTimeout;
    QByteArray m_buf;
    QString m_shmPath;
    uchar *m_shm = nullptr;
    size_t m_shmSize = 0;
    QSize m_max, m_outSize;
    quint32 m_seq = 0, m_slot = 0;
    bool m_ready = false, m_inFlight = false, m_stopping = false;
};

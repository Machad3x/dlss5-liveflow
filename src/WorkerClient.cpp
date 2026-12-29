#include <QFileInfo>
#include "WorkerClient.h"
#include <QCoreApplication>
#include <QStandardPaths>
#include <QDir>
#include <cstring>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

WorkerClient::WorkerClient(QObject *parent) : INetWorker(parent) {
    m_helloTimeout.setSingleShot(true);
    connect(&m_helloTimeout, &QTimer::timeout, this, [this] { fail(QCoreApplication::translate("WorkerClient", "The network process did not start in time.")); });
    connect(&m_proc, &QProcess::readyReadStandardOutput, this, &WorkerClient::onOutput);
    connect(&m_proc, &QProcess::finished, this, [this](int code, QProcess::ExitStatus) {
        if (!m_stopping) fail(QString(QCoreApplication::translate("WorkerClient", "The network process ended unexpectedly (code %1).")).arg(code));
    });
    connect(&m_proc, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) fail(QCoreApplication::translate("WorkerClient", "Could not start the network process."));
    });
}

WorkerClient::~WorkerClient() { stop(); }

bool WorkerClient::start(const WineInfo &wine, const QProcessEnvironment &env, const QString &workerExe, const QString &dllPath, QSize maxSize, bool withSr) {
    QStringList args{"--serve", dllPath};
    if (withSr) args << "--sr"; // goes before the shm path (startProgram appends it): see worker/main.c
    if (wine.native()) return startProgram(workerExe, args, env, maxSize);
    args.prepend(workerExe);
    return startProgram(wine.wineBin, args, env, maxSize);
}

bool WorkerClient::startProgram(const QString &program, const QStringList &extraArgs, const QProcessEnvironment &env, QSize maxSize) {
    stop();
    m_stopping = false; m_ready = false; m_inFlight = false; m_buf.clear();
    m_max = maxSize;
    static int counter = 0;
    if (counter == 0) removeStaleShm(); // once per app run
    m_shmPath = QString("/dev/shm/dlss5-lf-%1-%2").arg(QCoreApplication::applicationPid()).arg(++counter);
    m_shmSize = lf_shm_bytes(uint32_t(maxSize.width()), uint32_t(maxSize.height()));
    const int fd = ::open(m_shmPath.toLocal8Bit().constData(), O_RDWR | O_CREAT | O_TRUNC, 0600);
    if (fd < 0 || ::ftruncate(fd, off_t(m_shmSize)) != 0) { if (fd >= 0) ::close(fd); releaseShm(); return false; }
    void *p = ::mmap(nullptr, m_shmSize, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    ::close(fd);
    if (p == MAP_FAILED) { releaseShm(); return false; }
    m_shm = static_cast<uchar *>(p);

    const QString logDir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(logDir);
    m_proc.setStandardErrorFile(logDir + "/worker.log"); // Wine's noise stays out of the protocol
    m_proc.setProcessEnvironment(env);
    m_proc.start(program, extraArgs + QStringList{m_shmPath});
    if (!m_proc.waitForStarted(10000)) { releaseShm(); return false; }
    LfHello h{LF_HELLO, ++m_seq, LF_PROTO_VERSION, uint32_t(maxSize.width()), uint32_t(maxSize.height()), {}};
    m_proc.write(reinterpret_cast<const char *>(&h), 64);
    m_helloTimeout.start(20000);
    return true;
}

bool WorkerClient::submit(const QImage &rgbaIn, const QByteArray &mvec, const LfNetParams &p, bool reset, QSize outSize, QPointF jitter) {
    const QSize out = outSize.isValid() ? outSize : rgbaIn.size();
    if (!m_ready || m_inFlight || rgbaIn.isNull() || rgbaIn.width() > m_max.width() || rgbaIn.height() > m_max.height() ||
        out.width() > m_max.width() || out.height() > m_max.height())
        return false;
    const QImage rgba = rgbaIn.format() == QImage::Format_RGBA8888 ? rgbaIn : rgbaIn.convertToFormat(QImage::Format_RGBA8888);
    const uint32_t w = uint32_t(rgba.width()), h = uint32_t(rgba.height()), mw = uint32_t(m_max.width()), mh = uint32_t(m_max.height());
    m_slot ^= 1u;
    uchar *color = m_shm + lf_color_off(m_slot, mw, mh), *mv = m_shm + lf_mvec_off(m_slot, mw, mh);
    for (uint32_t y = 0; y < h; y++) std::memcpy(color + size_t(y) * w * 4, rgba.constScanLine(int(y)), size_t(w) * 4);
    const size_t plane = size_t(w) * h * 4;
    if (size_t(mvec.size()) == plane) std::memcpy(mv, mvec.constData(), plane); else std::memset(mv, 0, plane);
    const LfJitter j{float(jitter.x()), float(jitter.y())};
    std::memcpy(m_shm + lf_jitter_off(m_slot), &j, sizeof j);
    LfFrame f{LF_FRAME, ++m_seq, m_slot, w, h, reset ? 1u : 0u, p, uint32_t(outSize.isValid() ? out.width() : 0), uint32_t(outSize.isValid() ? out.height() : 0)}; // 0: no DLSS SR
    m_outSize = out;
    m_inFlight = true;
    m_proc.write(reinterpret_cast<const char *>(&f), 64);
    return true;
}

void WorkerClient::onOutput() {
    m_buf += m_proc.readAllStandardOutput();
    while (m_buf.size() >= 64) {
        LfMsgHeader m; std::memcpy(&m, m_buf.constData(), 64); m_buf.remove(0, 64);
        if (m.type == LF_HELLO && !m_ready) {
            m_helloTimeout.stop(); m_ready = true; emit started();
        } else if (m.type == LF_DONE && m_inFlight) {
            const auto *d = reinterpret_cast<const LfDone *>(&m);
            QImage out(m_outSize, QImage::Format_RGBA8888);
            const uchar *src = m_shm + lf_out_off(d->slot, uint32_t(m_max.width()), uint32_t(m_max.height()));
            for (int y = 0; y < out.height(); y++) std::memcpy(out.scanLine(y), src + size_t(y) * out.width() * 4, size_t(out.width()) * 4);
            m_inFlight = false;
            emit result(out, d->gpu_ms);
        } else if (m.type == LF_ERROR) {
            const auto *e = reinterpret_cast<const LfError *>(&m);
            fail(describeError(QString::fromLatin1(e->text, int(strnlen(e->text, sizeof e->text)))));
            return;
        }
    }
}

QString WorkerClient::describeError(const QString &code) {
    static const QHash<QString, QString> msg = {
        {"sr-load-dll", QCoreApplication::translate("WorkerClient", "The driver's NGX runtime (_nvngx.dll) is not in the Wine prefix.")},
        {"sr-exports", QCoreApplication::translate("WorkerClient", "The driver's NGX runtime is incompatible with DLSS Super Resolution.")},
        {"sr-init", QCoreApplication::translate("WorkerClient", "DLSS Super Resolution did not start (in a Wine, it needs DXVK-NVAPI from a Proton).")},
        {"sr-create", QCoreApplication::translate("WorkerClient", "DLSS Super Resolution could not create the upscaler. Turn it off under Super Resolution.")},
        {"no-vulkan", QCoreApplication::translate("WorkerClient", "Vulkan is not available to the network process, or the driver lacks what the network needs.")},
        {"load-dll", QCoreApplication::translate("WorkerClient", "Could not load the DLSS 5 DLL.")},
        {"exports", QCoreApplication::translate("WorkerClient", "The chosen DLL is not the DLSS 5 network.")},
        {"arch-pattern", QCoreApplication::translate("WorkerClient", "This DLSS 5 DLL version is not supported (the architecture patch was not found).")},
        {"init", QCoreApplication::translate("WorkerClient", "NVIDIA refused to start the network (NGX). Check the driver.")},
        {"create", QCoreApplication::translate("WorkerClient", "The DLSS 5 network refused this image size.")},
        {"evaluate", QCoreApplication::translate("WorkerClient", "The DLSS 5 network failed on a frame.")},
        {"shm", QCoreApplication::translate("WorkerClient", "The network process could not open the shared memory.")},
        {"proto", QCoreApplication::translate("WorkerClient", "Error talking to the network process.")},
    };
    return msg.value(code, QCoreApplication::translate("WorkerClient", "Network process error: ") + code);
}

void WorkerClient::fail(const QString &reason) {
    if (m_stopping) return;
    const bool wasStarted = m_proc.state() != QProcess::NotRunning || m_ready;
    stop();
    if (wasStarted || !reason.isEmpty()) emit failed(reason);
}

void WorkerClient::stop() {
    m_stopping = true;
    m_helloTimeout.stop();
    if (m_proc.state() != QProcess::NotRunning) {
        LfMsgHeader q{LF_QUIT, ++m_seq, 0, 0, 0, 0, {}};
        m_proc.write(reinterpret_cast<const char *>(&q), 64);
        m_proc.closeWriteChannel();
        if (!m_proc.waitForFinished(2000)) { m_proc.kill(); m_proc.waitForFinished(1000); }
    }
    m_ready = false; m_inFlight = false;
    releaseShm();
}

void WorkerClient::releaseShm() {
    if (m_shm) { ::munmap(m_shm, m_shmSize); m_shm = nullptr; }
    if (!m_shmPath.isEmpty()) ::unlink(m_shmPath.toLocal8Bit().constData());
}

void WorkerClient::removeStaleShm() {
    const QDir shm("/dev/shm");
    for (const QString &name : shm.entryList({"dlss5-lf-*"}, QDir::Files)) {
        const QString pid = name.section('-', 2, 2);
        if (!pid.isEmpty() && !QFileInfo::exists("/proc/" + pid)) QFile::remove(shm.filePath(name));
    }
}

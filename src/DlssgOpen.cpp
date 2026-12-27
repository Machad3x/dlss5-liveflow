#include "DlssgOpen.h"
#include <QDBusConnection>
#include <QDir>
#include <QFileInfo>
#include <dlfcn.h>
#include <cstdlib>
#include <vector>
#include <unistd.h>

static const char *kFlag = "LF_DLSSG_OPEN";
static const char *kLayer = "VK_LAYER_DLSSG_OPEN_cubin";

// The executable's folder, read before QCoreApplication exists.
static QString exeDir() {
    char buf[4096];
    const ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1);
    if (n <= 0) return {};
    buf[n] = 0;
    return QFileInfo(QString::fromLocal8Bit(buf)).absolutePath();
}

QString dlssgOpenDir() {
    const QString exe = exeDir();
    for (const QString &d : {exe + "/dlssg-open", exe + "/../lib/dlss5-liveflow/dlssg-open"})
        if (QFileInfo::exists(d + "/libnvidia-ml.so.1") && QFileInfo::exists(d + "/VkLayer_dlssg_open.json"))
            return QDir(d).absolutePath();
    return {};
}

// NVML's architecture of the first GPU: 6 Turing, 7 Ampere, 8 Ada, 10 Blackwell; 0 when unknown (no NVIDIA driver).
static unsigned gpuArch() {
    void *h = dlopen("libnvidia-ml.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!h) return 0;
    using Init = int (*)(); using Shutdown = int (*)();
    using Handle = int (*)(unsigned, void **); using Arch = int (*)(void *, unsigned *);
    auto init = reinterpret_cast<Init>(dlsym(h, "nvmlInit_v2"));
    auto shutdown = reinterpret_cast<Shutdown>(dlsym(h, "nvmlShutdown"));
    auto handle = reinterpret_cast<Handle>(dlsym(h, "nvmlDeviceGetHandleByIndex_v2"));
    auto arch = reinterpret_cast<Arch>(dlsym(h, "nvmlDeviceGetArchitecture"));
    unsigned a = 0;
    void *dev = nullptr;
    if (init && shutdown && handle && arch && init() == 0) {
        if (handle(0, &dev) == 0) arch(dev, &a);
        shutdown();
    }
    dlclose(h);
    return a;
}

bool dlssgOpenActive() { return qEnvironmentVariableIsSet(kFlag); }

bool dlssgOpenNeeded() {
    if (dlssgOpenActive() || dlssgOpenDir().isEmpty()) return false;
    const unsigned arch = gpuArch();
    return arch == 6 || arch == 7; // Turing, Ampere; Ada and newer run DLSS FG natively
}

void dlssgOpenRelaunch(const QStringList &args) {
    const QString dir = dlssgOpenDir();
    const unsigned arch = gpuArch();
    auto prepend = [](const char *var, const QString &v) {
        const QByteArray old = qgetenv(var);
        qputenv(var, v.toLocal8Bit() + (old.isEmpty() ? QByteArray() : ":" + old));
    };
    prepend("LD_LIBRARY_PATH", dir);
    prepend("VK_ADD_LAYER_PATH", dir);
    prepend("VK_INSTANCE_LAYERS", kLayer);
    qputenv("DLSSG_OPEN_RETARGET_SM", arch == 6 ? "75" : "86");
    qputenv("DLSSG_OPEN_GPU_ARCH", "GB200"); // as Blackwell: NGX then offers multi frame generation (up to 6x)
    qputenv(kFlag, "1");
    QList<QByteArray> store;
    for (const QString &a : args) store << a.toLocal8Bit();
    std::vector<char *> argv;
    for (QByteArray &a : store) argv.push_back(a.data());
    argv.push_back(nullptr);
    QDBusConnection::sessionBus().unregisterService("org.dlss5.LiveFlow"); // or the new process may still find this one's name
    execv("/proc/self/exe", argv.data());
    for (const char *v : {"VK_INSTANCE_LAYERS", "DLSSG_OPEN_GPU_ARCH", "DLSSG_OPEN_RETARGET_SM", kFlag}) qunsetenv(v); // exec failed
}

void stripDlssgOpen(QProcessEnvironment &env) {
    if (!env.contains(kFlag)) return;
    const QString dir = dlssgOpenDir();
    auto drop = [&env](const QString &var, const QString &item) {
        QStringList parts = env.value(var).split(':', Qt::SkipEmptyParts);
        parts.removeAll(item);
        if (parts.isEmpty()) env.remove(var); else env.insert(var, parts.join(':'));
    };
    drop("LD_LIBRARY_PATH", dir);
    drop("VK_ADD_LAYER_PATH", dir);
    drop("VK_INSTANCE_LAYERS", kLayer);
    for (const char *v : {"DLSSG_OPEN_GPU_ARCH", "DLSSG_OPEN_RETARGET_SM", kFlag}) env.remove(v);
}

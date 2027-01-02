#include "DlssgOpen.h"
#include "WineEnv.h"
#include <QDBusConnection>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QUuid>
#include <dlfcn.h>
#include <cstdlib>
#include <vector>
#include <unistd.h>

static const char *kFlag = "LF_DLSSG_OPEN";
static const char *kLayer = "VK_LAYER_DLSSG_OPEN_cubin";
static const char *const kVars[] = {"DLSSG_OPEN_GPU_ARCH", "DLSSG_OPEN_RETARGET_SM", "DLSSG_OPEN_NVK_ARCH", "DLSSG_OPEN_NVK_UUID",
                                    "DLSSG_OPEN_PTXAS", "DLSSG_OPEN_PTXAS_CACHE", kFlag};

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
    if (!nvidiaModuleLoaded() && !nvkDevice().name.isEmpty()) return 0; // NVK: NVML would only fail, noisily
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

// NVML's architecture number of the card under Mesa's NVK, 0 with another driver. NVML itself cannot answer there.
static unsigned nvkNvmlArch(const NvkDevice &dev) {
    switch (archFromNvkName(dev.name)) {
    case 0x160: return 6;
    case 0x170: return 7;
    case 0x190: return 8;
    case 0x1B0: return 10;
    default: return 0;
    }
}

static QByteArray nvmlUuid(const NvkDevice &dev) { return "GPU-" + QUuid::fromRfc4122(dev.uuid).toByteArray(QUuid::WithoutBraces); }

// NVIDIA's PTX assembler. NVK has no PTX compiler, and part of DLSS FG has bytecode for RTX 40 only.
static QString ptxas() {
    const QString own = qEnvironmentVariable("LF_PTXAS");
    for (const QString &p : {own, QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/ptxas",
                             QStandardPaths::findExecutable("ptxas"), QString("/opt/cuda/bin/ptxas"), QString("/usr/local/cuda/bin/ptxas")})
        if (!p.isEmpty() && QFileInfo(p).isExecutable()) return QFileInfo(p).absoluteFilePath();
    return {};
}

bool dlssgOpenActive() { return qEnvironmentVariableIsSet(kFlag); }

bool dlssgOpenNeeded() {
    if (dlssgOpenActive() || dlssgOpenDir().isEmpty()) return false;
    const unsigned arch = gpuArch();
    if (arch) return arch == 6 || arch == 7; // Turing, Ampere; Ada and newer run DLSS FG natively
    return nvkNvmlArch(nvkDevice()); // NVK: any card, since NGX finds none without NVML
}

void dlssgOpenRelaunch(const QStringList &args) {
    const QString dir = dlssgOpenDir();
    unsigned arch = gpuArch();
    if (!arch) {
        const NvkDevice dev = nvkDevice();
        if ((arch = nvkNvmlArch(dev))) {
            const QString cache = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/nvk-cubins";
            QDir().mkpath(cache);
            qputenv("DLSSG_OPEN_NVK_ARCH", QByteArray::number(arch));
            qputenv("DLSSG_OPEN_NVK_UUID", nvmlUuid(dev));
            qputenv("DLSSG_OPEN_PTXAS", ptxas().toLocal8Bit());
            qputenv("DLSSG_OPEN_PTXAS_CACHE", cache.toLocal8Bit());
            QByteArrayList flags = qgetenv("NVK_EXPERIMENTAL").split(',');
            flags.removeAll({});
            if (!flags.contains("dlss")) flags << "dlss"; // shows VK_NVX_binary_import
            qputenv("NVK_EXPERIMENTAL", flags.join(','));
        }
    }
    auto prepend = [](const char *var, const QString &v) {
        const QByteArray old = qgetenv(var);
        qputenv(var, v.toLocal8Bit() + (old.isEmpty() ? QByteArray() : ":" + old));
    };
    prepend("LD_LIBRARY_PATH", dir);
    prepend("VK_ADD_LAYER_PATH", dir);
    prepend("VK_INSTANCE_LAYERS", kLayer);
    if (arch < 8) qputenv("DLSSG_OPEN_RETARGET_SM", arch == 6 ? "75" : "86");
    qputenv("DLSSG_OPEN_GPU_ARCH", "GB200"); // as Blackwell: NGX then offers multi frame generation (up to 6x)
    qputenv(kFlag, "1");
    QList<QByteArray> store;
    for (const QString &a : args) store << a.toLocal8Bit();
    std::vector<char *> argv;
    for (QByteArray &a : store) argv.push_back(a.data());
    argv.push_back(nullptr);
    QDBusConnection::sessionBus().unregisterService("org.dlss5.LiveFlow"); // or the new process may still find this one's name
    execv("/proc/self/exe", argv.data());
    qunsetenv("VK_INSTANCE_LAYERS");
    for (const char *v : kVars) qunsetenv(v); // exec failed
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
    for (const char *v : kVars) env.remove(v);
}

void addNvmlShim(QProcessEnvironment &env) {
    const QString dir = dlssgOpenDir();
    if (dir.isEmpty() || nvidiaModuleLoaded()) return;
    const NvkDevice dev = nvkDevice();
    const unsigned arch = nvkNvmlArch(dev);
    if (!arch) return;
    const QString old = env.value("LD_LIBRARY_PATH");
    env.insert("LD_LIBRARY_PATH", old.isEmpty() ? dir : dir + ':' + old);
    env.insert("DLSSG_OPEN_NVK_ARCH", QString::number(arch));
    env.insert("DLSSG_OPEN_NVK_UUID", QString::fromLatin1(nvmlUuid(dev)));
}

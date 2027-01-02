#include "WineEnv.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QtConcurrent/QtConcurrentRun>
#include "DlssgOpen.h"
#include <QStandardPaths>
#include <vulkan/vulkan.h>
#include <link.h>
#include <vector>

static const char *const kSystemCompatRoot = "/usr/share/steam/compatibilitytools.d";

QStringList defaultWineRoots() {
    const QString h = QDir::homePath();
    return {h + "/.local/share/Steam/compatibilitytools.d", h + "/.steam/root/compatibilitytools.d",
            h + "/.local/share/Steam/steamapps/common", kSystemCompatRoot};
}

QList<WineInfo> findWines(const QStringList &roots) {
    QList<WineInfo> found;
    QStringList seen; // ~/.steam/root is a link to the same Steam
    const QString sysMark = QCoreApplication::translate("WineEnv", "(system)");
    for (const QString &root : roots)
        for (const QFileInfo &d : QDir(root).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
            const QString bin = d.absoluteFilePath() + "/files/bin/wine";
            QString label = root == kSystemCompatRoot ? d.fileName() + ' ' + sysMark : d.fileName();
            const QString real = d.canonicalFilePath();
            if (!QFileInfo(bin).isExecutable() || seen.contains(real)) continue;
            seen << real;
            if (std::any_of(found.begin(), found.end(), [&](const WineInfo &w) { return w.label == label; })) // another install of that name
                label += " (" + (root.startsWith(QDir::homePath() + '/') ? '~' + root.mid(QDir::homePath().size()) : root) + ')';
            found << WineInfo{bin, label};
        }
    std::stable_sort(found.begin(), found.end(), [](const WineInfo &a, const WineInfo &b) {
        return a.label.contains("CachyOS", Qt::CaseInsensitive) > b.label.contains("CachyOS", Qt::CaseInsensitive);
    });
    const QString sys = QStandardPaths::findExecutable("wine");
    if (!sys.isEmpty()) found << WineInfo{sys, QCoreApplication::translate("WineEnv", "Wine") + ' ' + sysMark};
    return found;
}

QList<WineInfo> findRunners(const QList<WineInfo> &wines, bool haveNative) {
    QList<WineInfo> all = wines;
    if (haveNative) all << WineInfo{kNativeRunner, QCoreApplication::translate("WineEnv", "Without Proton (experimental)")};
    return all;
}

WineInfo chooseRunner(const QList<WineInfo> &runners, const QString &winePath, bool needWine) {
    WineInfo first;
    for (const WineInfo &r : runners) {
        if (needWine && r.native()) continue;
        if (r.wineBin == winePath) return r;
        if (first.wineBin.isEmpty()) first = r;
    }
    return first;
}

static bool runWine(const WineInfo &wine, const QString &prefix, const QStringList &args, QString *err) {
    QProcess p;
    QProcessEnvironment e = QProcessEnvironment::systemEnvironment();
    stripDlssgOpen(e);
    e.insert("WINEPREFIX", prefix); e.insert("WINEDEBUG", "-all"); e.insert("WINEDLLOVERRIDES", "mscoree,mshtml=");
    p.setProcessEnvironment(e);
    p.start(wine.wineBin, args);
    if (!p.waitForFinished(180000) || p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0) {
        if (err) *err = QString(QCoreApplication::translate("WineEnv", "Running Wine failed (%1): %2")).arg(args.join(' '), QString::fromLocal8Bit(p.readAllStandardError()).right(300));
        return false;
    }
    return true;
}

// dst becomes a copy of src unless it already is one (by content: another version may have the same size); a failed
// copy leaves the old file.
static bool copyIfChanged(const QString &src, const QString &dst) {
    QFile a(src), b(dst);
    if (!a.open(QIODevice::ReadOnly)) return false;
    if (b.open(QIODevice::ReadOnly) && a.size() == b.size() && a.readAll() == b.readAll()) return true;
    const QString part = dst + ".part";
    QFile::remove(part);
    if (QFile::copy(src, part) && (!QFile::exists(dst) || QFile::remove(dst)) && QFile::rename(part, dst)) return true;
    QFile::remove(part);
    return false;
}

QString nvidiaWineDir(const QStringList &dirs) {
    for (const QString &d : dirs)
        if (QFileInfo::exists(d + "/_nvngx.dll")) return d;
    return dirs.value(0);
}

bool refreshNgxRuntime(const QString &prefixDir, const QString &nvidiaWineDir, QString *err) {
    for (const char *name : {"_nvngx.dll", "nvngx.dll"}) {
        const QString src = nvidiaWineDir + "/" + name;
        if (!QFileInfo::exists(src)) { if (err) *err = QString(QCoreApplication::translate("WineEnv", "%1 not found (install the NVIDIA driver with Wine support).")).arg(src); return false; }
        if (!copyIfChanged(src, prefixDir + "/drive_c/windows/system32/" + name)) { if (err) *err = QCoreApplication::translate("WineEnv", "Could not copy the NGX runtime into the prefix."); return false; }
    }
    return true;
}

bool prepareWinePrefix(const WineInfo &wine, const QString &prefixDir, const QString &nvidiaWineDir, QString *err) {
    if (!QFileInfo::exists(prefixDir + "/system.reg")) {
        QDir().mkpath(prefixDir);
        if (!runWine(wine, prefixDir, {"wineboot", "-u"}, err)) return false;
    }
    // NVIDIA's runtime serves only DLSS Super Resolution (the worker reports it missing); Mesa's NVK comes without it
    if (QFileInfo::exists(nvidiaWineDir + "/_nvngx.dll") && !refreshNgxRuntime(prefixDir, nvidiaWineDir, err)) return false;
    return ensureCrashDialogOff(wine, prefixDir, err) &&
           runWine(wine, prefixDir, {"reg", "add", R"(HKLM\SOFTWARE\NVIDIA Corporation\Global\NGXCore)", "/v", "FullPath",
                                     "/t", "REG_SZ", "/d", R"(C:\Windows\System32)", "/f"}, err);
}

unsigned archFromComputeCap(const QString &cc) {
    const int major = cc.section('.', 0, 0).trimmed().toInt(), minor = cc.section('.', 1, 1).trimmed().toInt();
    if (major == 7 && minor == 5) return 0x160;          // Turing
    if (major == 8 && minor == 9) return 0x190;          // Ada
    if (major == 8) return 0x170;                        // Ampere
    if (major == 9) return 0x180;                        // Hopper
    if (major == 10 || major == 12) return 0x1B0;        // Blackwell
    return 0;
}

void suggestGpuPipeline(unsigned arch, int &model, int &resScale, int &srPreset) {
    // RTX 20 (Turing) and 30 (Ampere) get the fast model; 40 (Ada) and 50 (Blackwell) have headroom
    // for the quality model. The share is Balanced on 20 and Quality on 30+, with SR preset K on
    // 20/30 and M on 40+. Unknown arch: leave the choices as-is.
    switch (arch) {
    case 0x160: model = 0; resScale = 58; srPreset = 11; break; // RTX 20: Balanced, K
    case 0x170: model = 0; resScale = 67; srPreset = 11; break; // RTX 30: Quality, K
    case 0x190:
    case 0x1B0: model = 1; resScale = 67; srPreset = 13; break; // RTX 40/50: Quality, M
    default: break;
    }
}

unsigned archFromNvkName(const QString &deviceName) {
    static const QRegularExpression re(R"(\bNVK (TU|GA|AD|GB)\d)");
    const QString family = re.match(deviceName).captured(1);
    if (family == "TU") return 0x160;
    if (family == "GA") return 0x170;
    if (family == "AD") return 0x190;
    if (family == "GB") return 0x1B0;
    return 0;
}

NvkDevice nvkDevice() {
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_2; // driverID is core from here on
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance inst = VK_NULL_HANDLE;
    if (vkCreateInstance(&ici, nullptr, &inst) != VK_SUCCESS) return {};
    uint32_t n = 0;
    vkEnumeratePhysicalDevices(inst, &n, nullptr);
    std::vector<VkPhysicalDevice> pds(n);
    vkEnumeratePhysicalDevices(inst, &n, pds.data());
    pds.resize(n);
    NvkDevice found;
    for (VkPhysicalDevice pd : pds) {
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(pd, &p);
        if (p.vendorID != 0x10DE || p.apiVersion < VK_API_VERSION_1_2) continue;
        VkPhysicalDeviceIDProperties id{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
        VkPhysicalDeviceDriverProperties drv{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES, &id};
        VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &drv};
        vkGetPhysicalDeviceProperties2(pd, &p2);
        if (drv.driverID == VK_DRIVER_ID_MESA_NVK) {
            found = {QString::fromUtf8(p.deviceName), QByteArray(reinterpret_cast<const char *>(id.deviceUUID), VK_UUID_SIZE), {}};
            // the last one loaded: a driver from before a switch (NvkDriver.h) may still be in use
            dl_iterate_phdr([](dl_phdr_info *i, size_t, void *out) {
                const QString lib = QString::fromLocal8Bit(i->dlpi_name);
                if (lib.contains("libvulkan_nouveau")) static_cast<NvkDevice *>(out)->driverLib = lib;
                return 0;
            }, &found);
            break;
        }
    }
    vkDestroyInstance(inst, nullptr);
    return found;
}

bool nvidiaModuleLoaded() { return QFileInfo::exists("/proc/driver/nvidia/version"); }

unsigned detectGpuArch(QString *err) {
    // without NVIDIA's module, nvidia-smi only makes the kernel try to load it and log that nouveau has the card
    if (!nvidiaModuleLoaded())
        if (const unsigned nvk = archFromNvkName(nvkDevice().name)) return nvk;
    QProcess p;
    p.start("nvidia-smi", {"--query-gpu=compute_cap", "--format=csv,noheader"});
    unsigned a = 0;
    if (p.waitForFinished(10000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0) {
        a = archFromComputeCap(QString::fromLatin1(p.readAllStandardOutput()).section('\n', 0, 0));
    } else { // no proprietary driver running: Mesa's NVK names the chip
        const QString nvk = nvkDevice().name;
        if (nvk.isEmpty()) { if (err) *err = QCoreApplication::translate("WineEnv", "Could not query the NVIDIA GPU (nvidia-smi)."); return 0; }
        a = archFromNvkName(nvk);
    }
    if (!a && err) *err = QCoreApplication::translate("WineEnv", "This GPU is not supported by the DLSS 5 network (it needs an RTX 20 or newer).");
    return a;
}

namespace {
// One nvidia-smi run for the whole app; late callers get the cached answer on the main thread.
QList<std::function<void(unsigned)>> g_archWaiters;
bool g_archHave = false;
unsigned g_archValue = 0;
void deliverGpuArch(unsigned arch) {
    g_archHave = true; g_archValue = arch;
    const auto waiters = g_archWaiters;
    g_archWaiters.clear();
    for (const auto &w : waiters) w(arch);
}
} // namespace

void detectGpuArchOnce(const std::function<void(unsigned arch)> &done) {
    if (g_archHave) { done(g_archValue); return; }
    g_archWaiters.append(done);
    if (g_archWaiters.size() > 1) return; // a detection is already in flight
    QtConcurrent::run([] {
        const unsigned arch = detectGpuArch(nullptr);
        if (auto *app = QCoreApplication::instance())
            QMetaObject::invokeMethod(app, [arch] { deliverGpuArch(arch); }, Qt::QueuedConnection);
        else
            deliverGpuArch(arch);
    });
}

QProcessEnvironment workerEnvironment(const QString &prefixDir, unsigned arch) {
    QProcessEnvironment e = QProcessEnvironment::systemEnvironment();
    stripDlssgOpen(e); // DLSS SR in the worker keeps the real GPU
    e.insert("WINEPREFIX", prefixDir);
    e.insert("WINEDEBUG", "-all");
    e.insert("LF_GPU_ARCH", "0x" + QString::number(arch, 16));
    e.insert("NVIDIA_WINE_DLL_DIR", nvidiaWineDir());
    // Mesa's NVK hides VK_NVX_binary_import, which the network runs on, behind this; other drivers ignore it
    QStringList nvk = e.value("NVK_EXPERIMENTAL").split(',', Qt::SkipEmptyParts);
    if (!nvk.contains("dlss")) nvk << "dlss";
    if (arch == 0x190 && !nvk.contains("dlss_backwards_compat")) nvk << "dlss_backwards_compat"; // no sm_89 code in the DLL: sm_86 runs
    e.insert("NVK_EXPERIMENTAL", nvk.join(','));
    return e;
}

QString defaultPrefixPath() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/prefix"; }

bool crashDialogOff(const QString &prefixDir) {
    QFile f(prefixDir + "/user.reg");
    return f.open(QIODevice::ReadOnly) && f.readAll().contains("\"ShowCrashDialog\"=dword:00000000");
}

bool ensureCrashDialogOff(const WineInfo &wine, const QString &prefixDir, QString *err) {
    // a crashing worker must exit, not wait behind winedbg's dialog
    if (crashDialogOff(prefixDir)) return true;
    return runWine(wine, prefixDir, {"reg", "add", R"(HKCU\Software\Wine\WineDbg)", "/v", "ShowCrashDialog", "/t", "REG_DWORD", "/d", "0", "/f"}, err);
}

static const char *const kSrDlls[][2] = {{"nvapi", "nvapi64"}, {"dxvk", "d3d11"}, {"dxvk", "dxgi"},
                                         {"vkd3d-proton", "d3d12"}, {"vkd3d-proton", "d3d12core"}};

bool hasDxvkNvapi(const WineInfo &wine) {
    return QFileInfo::exists(QFileInfo(wine.wineBin).absoluteDir().absoluteFilePath("../lib/wine/nvapi/x86_64-windows/nvapi64.dll"));
}

bool prepareSrRuntime(const WineInfo &wine, const QString &prefixDir, QString *err) {
    const QString lib = QFileInfo(wine.wineBin).absoluteDir().absoluteFilePath("../lib/wine");
    const QString sys = prefixDir + "/drive_c/windows/system32/";
    for (const auto &d : kSrDlls) {
        const QString src = QString("%1/%2/x86_64-windows/%3.dll").arg(lib, d[0], d[1]), dst = sys + d[1] + ".dll";
        if (!QFileInfo::exists(src)) {
            if (err) *err = QCoreApplication::translate("WineEnv", "DLSS Super Resolution needs a Proton (with DXVK-NVAPI); the chosen Wine has none.");
            return false;
        }
        if (!copyIfChanged(src, dst)) { if (err) *err = QCoreApplication::translate("WineEnv", "Could not copy DXVK-NVAPI into the prefix."); return false; }
    }
    return true;
}

void addSrEnvironment(QProcessEnvironment &env) {
    env.insert("DXVK_ENABLE_NVAPI", "1");
    QString o = env.value("WINEDLLOVERRIDES");
    env.insert("WINEDLLOVERRIDES", (o.isEmpty() ? QString() : o + ";") + "nvapi64,d3d11,dxgi,d3d12,d3d12core=n");
}

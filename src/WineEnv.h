#pragma once
#include <QList>
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>
#include <functional>

// What runs the network: a Wine, or the Linux worker that needs none (wineBin is then kNativeRunner).
inline constexpr const char *kNativeRunner = "native"; // also what the settings keep as winePath
struct WineInfo { QString wineBin; QString label; bool native() const { return wineBin == QLatin1String(kNativeRunner); } };

QStringList defaultWineRoots(); // Steam compatibility tools and Proton installs
// <root>/<name>/files/bin/wine, Proton-CachyOS first, then other Protons, then the system wine.
QList<WineInfo> findWines(const QStringList &roots = defaultWineRoots());
// The Wines found and, when the app came with the Linux worker, the way without one, last: it is experimental.
QList<WineInfo> findRunners(const QList<WineInfo> &wines, bool haveNative);
// The runner the settings name (else the first). needWine: never the native one.
WineInfo chooseRunner(const QList<WineInfo> &runners, const QString &winePath, bool needWine);
// The Wine brings DXVK-NVAPI (a Proton does), which DLSS Super Resolution needs.
bool hasDxvkNvapi(const WineInfo &wine);
// Where the driver's packages put NVIDIA's NGX runtime for Wine: /usr/lib on Arch, /usr/lib64 on Fedora, the multiarch
// folder on Debian. The first one that has it, else the first.
QString nvidiaWineDir(const QStringList &dirs = {"/usr/lib/nvidia/wine", "/usr/lib64/nvidia/wine", "/usr/lib/x86_64-linux-gnu/nvidia/wine"});
// Creates the prefix if needed, copies NVIDIA's Wine NGX runtime (when installed) into system32 and sets the
// NGXCore registry key the network looks for. Safe to run again.
bool prepareWinePrefix(const WineInfo &wine, const QString &prefixDir, const QString &nvidiaWineDir, QString *err);
// The driver's NGX runtime again into an existing prefix, when a driver update changed it.
bool refreshNgxRuntime(const QString &prefixDir, const QString &nvidiaWineDir, QString *err);
unsigned archFromComputeCap(const QString &cc); // NVIDIA architecture id the DLL expects, 0 = unsupported
unsigned archFromNvkName(const QString &deviceName); // the same from the chip in NVK's device name: "... (NVK GA102)"
bool nvidiaModuleLoaded(); // the proprietary (or NVIDIA's open) kernel module runs the card
struct NvkDevice { QString name; QByteArray uuid; QString driverLib; }; // driverLib: the libvulkan_nouveau.so in use
NvkDevice nvkDevice(); // the NVIDIA card under Mesa's NVK, as Vulkan reports it; an empty name with any other driver
unsigned detectGpuArch(QString *err); // nvidia-smi, or Vulkan when the card runs on Mesa's NVK
// Same, but runs nvidia-smi off the GUI thread and caches the answer; done is called on the main thread.
void detectGpuArchOnce(const std::function<void(unsigned arch)> &done);
// Suggested network model, upscaler scale and SR preset for a GPU generation (unknown: leaves them as-is).
void suggestGpuPipeline(unsigned arch, int &model, int &resScale, int &srPreset);
QString defaultPrefixPath();
// DLSS Super Resolution goes through the driver's NGX core, which needs NVAPI: copies DXVK-NVAPI and the
// DXVK/vkd3d-proton it links against from wine's Proton into the prefix. Fails for a wine without them.
bool prepareSrRuntime(const WineInfo &wine, const QString &prefixDir, QString *err);
void addSrEnvironment(QProcessEnvironment &env); // the overrides and DXVK_ENABLE_NVAPI those need
bool crashDialogOff(const QString &prefixDir); // WineDbg ShowCrashDialog=0 already in user.reg
// Turns winedbg's crash dialog off in a prefix made before prepareWinePrefix did it (one wine run, once).
bool ensureCrashDialogOff(const WineInfo &wine, const QString &prefixDir, QString *err); // AppDataLocation/prefix: the app's own Wine prefix
QProcessEnvironment workerEnvironment(const QString &prefixDir, unsigned arch);

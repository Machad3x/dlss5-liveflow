#pragma once
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <functional>

class QNetworkAccessManager;

// OptiScaler inside a game: what its two builds publish on GitHub, and putting one into a game's folder and out again.

struct OptiFile { QString name, url, sha256; qint64 size = 0; bool ok() const { return !url.isEmpty() && sha256.size() == 64 && size > 0; } };

// Something to add to OptiScaler: a set of kernels, model weights, or a part of the download that is off by default.
struct OptiPack {
    QString id, name; // name: a set of kernels' is also its folder in OptiScaler/nr_kernels
    OptiFile file;    // none: what it needs is already in the main download
    QList<int> series; // RTX generations it runs on; empty: any
    bool kernels = false, base = false; // base: runs on files of wilsjo2's kernels (kOptiKernelBase)
    // Not the kernel sets: their engine calls NvAPI_D3D12_CreateCuModule, CreateCuFunction and LaunchCuKernelChain,
    // which Proton's dxvk-nvapi has not (0.9.3). OptiScaler then runs the DLL's own kernels.
    bool fits(int rtx) const { return !kernels && (!rtx || series.isEmpty() || series.contains(rtx)); }
};

// "f5": janblade's OptiScaler F5 (channel "stable" or "nightly"); "unlocked": ShyVortex's DLSS Unlocked
struct OptiRelease { bool ok = false; QString error, source, channel, tag, date; OptiFile main, packList; QList<OptiPack> packs; };
QString optiReleaseApi(const QString &source, const QString &channel);
OptiRelease parseOptiRelease(const QByteArray &json, const QString &source, const QString &channel);
void addListedPacks(OptiRelease &rel, const QByteArray &packsJson, const QByteArray &releaseJson); // F5's Optional-Packs.json

// The DLSS 5 DLL, which OptiScaler F5 does not bring: NVIDIA's file and the ones changed to run on older cards.
struct OptiRuntime { const char *id, *name; QList<int> series; OptiFile zip; const char *dllSha256; bool untested = false; };
// The app's own copy of the DLL is one of them too (V7b today): then it is copied instead of downloaded again.
QString appDllSha256(); // "" until lookAtAppDll has read it
void lookAtAppDll(const std::function<void()> &done); // off the GUI thread: half a gigabyte; done on the main one
const QList<OptiRuntime> &optiRuntimes(); // pinned; the first that fits a card is the one to suggest
const OptiFile &optiKernelBase();

inline constexpr const char *kOptiProxies[] = {"dxgi.dll", "version.dll", "winmm.dll", "dbghelp.dll", "d3d12.dll", "wininet.dll", "winhttp.dll"};
QString optiLaunchOptions(const QString &proxy, bool dinput8); // what Steam has to start the game with

struct OptiPlan { QHash<QString, QString> files; QString error; }; // path in the game's folder -> file on disk
// Which of an unpacked download goes where. `proxy`: the name the game loads OptiScaler by.
void planMain(OptiPlan &plan, const QString &unpacked, const QString &source, const QString &proxy, const QStringList &packs);
void planPack(OptiPlan &plan, const QString &unpacked, const OptiPack &pack);
// The files of wilsjo2's kernels the set needs, by its own list; each "" when its size is unknown.
QHash<QString, qint64> optiBaseFiles(const OptiPlan &plan, const OptiPack &pack);

inline constexpr const char *kOptiManifest = "OptiScaler.liveflow.json"; // in the game's folder, next to its program
QJsonObject optiInstalled(const QString &exeDir); // what this app put there ({} nothing): source, channel, tag, sha256, proxy, packs, runtime, files
// The name an OptiScaler not put there by this app runs by; "" when there is none.
QString foreignOptiScaler(const QString &exeDir);
// Moves the plan's files in. Files of the game are kept aside and come back with removeOptiScaler. An OptiScaler.ini
// of the same build is kept. A failure takes a first install out again.
bool applyOptiScaler(const QString &exeDir, const OptiPlan &plan, QJsonObject info, QString *err);
bool removeOptiScaler(const QString &exeDir, QString *err);
// Picks the first of the sets just added in OptiScaler.ini, which otherwise runs the DLL's own kernels. A set the
// user picked stays, unless it is one of those taken out.
void pickKernelSet(const QString &exeDir, const QStringList &added, const QStringList &dropped);
// Unpacks a .zip (all of it, or only `members`), whichever way its paths are written.
bool unpackZip(const QString &zip, const QString &dir, const QStringList &members = {});

struct OptiRequest {
    QString gameDir, exeDir, proxy; // gameDir: the one the app lists it by
    OptiRelease release;
    QList<OptiPack> packs;
    QString runtime; // an OptiRuntime's id, "" for none
    QList<OptiFile> downloads() const;
};

// One install at a time, going on while the user looks at other pages.
class OptiScaler : public QObject {
    Q_OBJECT
public:
    enum class Stage { Idle, Download, Unpack, Install, Failed };
    static OptiScaler *instance();
    // done comes on the main thread; the answer is kept for the session unless `again`.
    void fetch(const QString &source, const QString &channel, bool again, const std::function<void(OptiRelease)> &done);
    void remember(const OptiRelease &r) { m_releases.insert(r.source + '/' + r.channel, r); } // fetch's answer from now on
    void install(const OptiRequest &r);
    void cancel(); // only while it downloads
    bool remove(const QString &gameDir, const QString &exeDir);
    Stage stage() const { return m_stage; }
    bool busy() const { return m_stage != Stage::Idle && m_stage != Stage::Failed; }
    int percent() const { return m_percent; } // of the download; -1: no number for it
    QString gameDir() const { return m_gameDir; } // the last install's
    QString error() const { return m_error; }
    static QString downloadDir();
    static bool downloaded(const OptiFile &f);
    static qint64 downloadedBytes();
    void clearDownloads();
    // Games with OptiScaler, by the folder the app lists them by -> the program's folder.
    static QHash<QString, QString> installs();
signals:
    void changed();
private:
    using QObject::QObject;
    void set(Stage s, int percent = -1, const QString &error = {});
    void download(const OptiRequest &r, QList<OptiFile> left, qint64 got, qint64 total);
    void unpack(const OptiRequest &r);
    Stage m_stage = Stage::Idle;
    int m_percent = -1;
    QString m_error, m_gameDir;
    QNetworkAccessManager *m_net = nullptr; // the running download's; deleting it stops it
    QHash<QString, OptiRelease> m_releases;
};

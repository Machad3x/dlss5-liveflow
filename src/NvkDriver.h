#pragma once
#include "WineEnv.h"
#include <QFile>
#include <QImage>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QTimer>
#include <functional>
#include <memory>

class WorkerClient;

// Mesa's NVK runs the DLSS 5 network only with packaging/mesa-nvk-dlss5.patch. The app can build that driver into a
// folder of its own data (packaging/nvk-build.sh) and use it for itself; the system's Mesa stays as it is.
enum class NvkPatch { NotNvk, Missing, Outdated, Current }; // Outdated: only part of today's patch

// What a libvulkan_nouveau.so has of the patch. In the app's own folder, the build's name counts too.
NvkPatch nvkPatchOf(const QString &driverLib);
NvkPatch detectNvkPatch(); // of the driver Vulkan gives this process now; NotNvk too for cards the network cannot use. Slow.
QString nvkBuildId();      // "<Mesa version>-<patch hash>": the folder a build goes to
QString nvkRoot();         // where those folders are
// The ICD file of the app's own driver: today's build, else an older one; "" without one that loads.
QString ownNvkIcd(const QString &root = nvkRoot());
// Points Vulkan (this process and the network's) at the app's own driver, if there is one and the card is not on
// NVIDIA's. Before Vulkan is first used. A driver the user chose by environment stays, unless force.
void useOwnNvk(bool force = false);

// Builds the patched driver, then runs the network on it. One for the whole app: a build goes on when its window is
// closed or made again.
class NvkBuilder : public QObject {
    Q_OBJECT
public:
    enum class Stage { Idle, Check, Download, Configure, Compile, Install, Test, Done, Failed };
    struct Test { WineInfo wine; QString dll; }; // without a DLL the driver is built but not tested

    explicit NvkBuilder(QObject *parent = nullptr);
    ~NvkBuilder() override;
    static NvkBuilder *instance(); // the app's; goes with it

    void detect(); // asks Vulkan off the GUI thread, then changed()
    NvkPatch patch() const { return m_patch; }
    void setPatch(NvkPatch p);

    // Looks for the programs a build needs, before the user asks for one: checked() and missing() then tell.
    void check();
    bool checked() const { return m_checked; }
    QString missing() const { return m_missing; } // their names, "" when nothing is

    void build(const Test &test);
    void test(const Test &test); // the network again, on the driver in use
    void cancel();
    Stage stage() const { return m_stage; }
    bool busy() const { return m_stage > Stage::Idle && m_stage < Stage::Done; }
    int percent() const { return m_percent; } // of this stage; -1: unknown
    QString error() const { return m_error; }
    QString installCommand() const { return m_install; } // installs what the build misses; "" when it is not that
    double testMs() const { return m_ms; }               // the network's best time; 0: not tested
    const QStringList &log() const { return m_log; }
    static QString logPath();

    // For the unit tests: another script, and something else than the real network (answers why it could not start, or "").
    QString script = ":/nvk/nvk-build.sh", root = nvkRoot();
    std::function<QString(WorkerClient &)> startNetwork;
signals:
    void changed();
    void logged(const QString &line);
    void driverChanged(); // Vulkan has another driver from here on
private:
    void setStage(Stage s, int percent = -1);
    void begin(bool keepLog = false); // a test on its own goes after the build's log
    void output();
    bool requirement(const QString &line); // one of the script's lines about what is missing
    void line(const QString &text);
    void append(const QString &text);
    void built(int exitCode);
    void fail(const QString &why);
    void startTest();
    void feed();
    void stopWorker();
    void finish();

    NvkPatch m_patch = NvkPatch::NotNvk;
    Stage m_stage = Stage::Idle;
    int m_percent = -1, m_run = 0, m_frames = 0;
    double m_ms = 0;
    Test m_test;
    QString m_error, m_install, m_missing;
    bool m_checked = false;
    QProcess m_check;
    QStringList m_log;
    QFile m_logFile;
    QByteArray m_buf;
    QProcess m_proc;
    std::unique_ptr<WorkerClient> m_worker;
    QTimer m_stall;
    QImage m_picture;
};
double pictureDifference(const QImage &a, const QImage &b); // mean of the colour channels' differences, 0-255; -1: other sizes

#include "NvkDriver.h"
#include "DlssgOpen.h"
#include "LiveFlow.h"
#include "WorkerClient.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QtConcurrent/QtConcurrentRun>
#include <csignal>
#include <dlfcn.h>

static const char *const kLib = "libvulkan_nouveau.so";
static const int kTestFrames = 30, kTestPasses = 2; // as the setup's test

static QByteArray resource(const QString &path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

QString nvkRoot() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/nvk"; }

QString nvkBuildId() {
    static const QString id = [] {
        static const QRegularExpression re("^version=(\\S+)$", QRegularExpression::MultilineOption);
        return re.match(QString::fromUtf8(resource(":/nvk/nvk-build.sh"))).captured(1) + '-' +
               QString::fromLatin1(QCryptographicHash::hash(resource(":/nvk/mesa-nvk-dlss5.patch"), QCryptographicHash::Sha256).toHex().left(8));
    }();
    return id;
}

NvkPatch nvkPatchOf(const QString &driverLib) {
    QFile f(driverLib);
    if (!f.open(QIODevice::ReadOnly) || !f.size()) return NvkPatch::Missing;
    const uchar *p = f.map(0, f.size());
    if (!p) return NvkPatch::Missing;
    const QByteArray lib = QByteArray::fromRawData(reinterpret_cast<const char *>(p), f.size());
    // text only the patch brings: its first version had just the decompression
    if (!lib.contains("Failed to decompress bytecode in fatbin")) return NvkPatch::Missing;
    // what later versions added; a text counts from the moment the app's own patch has it
    static const QByteArray patch = resource(":/nvk/mesa-nvk-dlss5.patch");
    for (const char *text : {".nv.constant2.", "Defined function with no size!"})
        if (patch.contains(text) && !lib.contains(text)) return NvkPatch::Outdated;
    const QString own = QDir(nvkRoot()).canonicalPath(), path = QFileInfo(driverLib).canonicalFilePath();
    if (!own.isEmpty() && path.startsWith(own + '/') && !path.startsWith(own + '/' + nvkBuildId() + '/')) return NvkPatch::Outdated;
    return NvkPatch::Current;
}

NvkPatch detectNvkPatch() {
    if (nvidiaModuleLoaded()) return NvkPatch::NotNvk;
    const NvkDevice dev = nvkDevice();
    return archFromNvkName(dev.name) ? nvkPatchOf(dev.driverLib) : NvkPatch::NotNvk;
}

QString ownNvkIcd(const QString &root) {
    QStringList ids = QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Time);
    if (ids.removeAll(nvkBuildId())) ids.prepend(nvkBuildId());
    for (const QString &id : ids) {
        const QString dir = root + '/' + id;
        const QStringList icd = QDir(dir + "/share/vulkan/icd.d").entryList({"nouveau_icd*.json"}, QDir::Files);
        if (icd.isEmpty()) continue;
        // a system update may have taken a library it needs: Vulkan would then find no card at all
        void *h = dlopen(QFile::encodeName(dir + "/lib/" + kLib).constData(), RTLD_NOW | RTLD_LOCAL);
        if (!h) continue;
        dlclose(h);
        return dir + "/share/vulkan/icd.d/" + icd.first();
    }
    return {};
}

void useOwnNvk(bool force) {
    if (nvidiaModuleLoaded()) return;
    const QString chosen = qEnvironmentVariable("VK_DRIVER_FILES", qEnvironmentVariable("VK_ICD_FILENAMES"));
    const bool ours = chosen.startsWith(nvkRoot() + '/'); // from before the app restarted itself
    if (!chosen.isEmpty() && !ours && !force) return;
    const QString icd = ownNvkIcd();
    if (!icd.isEmpty()) qputenv("VK_DRIVER_FILES", QFile::encodeName(icd));
    else if (ours) qunsetenv("VK_DRIVER_FILES");
}

double pictureDifference(const QImage &a, const QImage &b) {
    if (a.isNull() || a.size() != b.size()) return -1;
    const QImage x = a.convertToFormat(QImage::Format_RGBA8888), y = b.convertToFormat(QImage::Format_RGBA8888);
    quint64 sum = 0;
    for (int r = 0; r < x.height(); r++) {
        const uchar *p = x.constScanLine(r), *q = y.constScanLine(r);
        for (int i = 0; i < x.width() * 4; i++) if (i % 4 != 3) sum += quint64(qAbs(int(p[i]) - int(q[i])));
    }
    return double(sum) / (3.0 * x.width() * x.height());
}

NvkBuilder::NvkBuilder(QObject *parent) : QObject(parent) {
    m_proc.setProcessChannelMode(QProcess::MergedChannels);
    m_proc.setUnixProcessParameters(QProcess::UnixProcessFlag::CreateNewSession); // cancel() stops the compilers too
    connect(&m_proc, &QProcess::readyRead, this, &NvkBuilder::output);
    connect(&m_proc, &QProcess::finished, this, [this](int code, QProcess::ExitStatus st) { built(st == QProcess::NormalExit ? code : -1); });
    connect(&m_proc, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) fail(tr("Could not start the build (bash was not found)."));
    });
    connect(&m_check, &QProcess::finished, this, [this](int code, QProcess::ExitStatus st) {
        if (busy() || st != QProcess::NormalExit || (code != 0 && code != 3)) return; // the build checks again
        m_missing.clear(); m_install.clear();
        for (const QString &l : QString::fromUtf8(m_check.readAllStandardOutput()).split('\n')) requirement(l);
        m_checked = true;
        if (m_stage == Stage::Failed && m_missing.isEmpty()) m_stage = Stage::Idle; // an earlier "missing" is solved
        emit changed();
    });
    m_stall.setSingleShot(true); m_stall.setInterval(60000);
    connect(&m_stall, &QTimer::timeout, this, [this] { fail(tr("The network did not answer within 60 s.")); });
}

NvkBuilder::~NvkBuilder() { disconnect(&m_check, nullptr, this, nullptr); disconnect(&m_proc, nullptr, this, nullptr); cancel(); }

NvkBuilder *NvkBuilder::instance() {
    static QPointer<NvkBuilder> one;
    if (!one) one = new NvkBuilder(QCoreApplication::instance());
    return one;
}

QString NvkBuilder::logPath() { return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/nvk-build.log"; }

void NvkBuilder::detect() {
    auto *watch = new QFutureWatcher<NvkPatch>(this);
    connect(watch, &QFutureWatcher<NvkPatch>::finished, this, [this, watch] { watch->deleteLater(); setPatch(watch->result()); });
    watch->setFuture(QtConcurrent::run(detectNvkPatch));
}

void NvkBuilder::setPatch(NvkPatch p) {
    if (p == m_patch) return;
    m_patch = p;
    emit changed();
}

void NvkBuilder::setStage(Stage s, int percent) {
    if (s == m_stage && percent == m_percent) return;
    m_stage = s; m_percent = percent;
    emit changed();
}

void NvkBuilder::begin(bool keepLog) {
    m_error.clear(); m_install.clear(); m_missing.clear(); m_log.clear(); m_buf.clear(); m_ms = 0;
    m_logFile.close(); m_logFile.setFileName(logPath());
    QDir().mkpath(QFileInfo(logPath()).absolutePath());
    if (!m_logFile.open(QIODevice::WriteOnly | (keepLog ? QIODevice::Append : QIODevice::Truncate))) m_logFile.setFileName({});
}

void NvkBuilder::append(const QString &text) {
    m_log << text;
    if (m_logFile.isOpen()) { m_logFile.write(text.toUtf8() + '\n'); m_logFile.flush(); }
    emit logged(text);
}

bool NvkBuilder::requirement(const QString &line) {
    if (line.startsWith("::missing")) m_install = line.mid(10).trimmed();
    else if (line.startsWith("::needs ")) m_missing = line.mid(8).trimmed();
    else return false;
    return true;
}

void NvkBuilder::check() {
    if (busy() || m_check.state() != QProcess::NotRunning) return;
    m_check.start("bash", {"-c", QString::fromUtf8(resource(script)), "nvk-build", "--check"});
}

void NvkBuilder::build(const Test &test) {
    if (busy()) return;
    begin();
    m_test = test;
    const QString cache = QFileInfo(logPath()).absolutePath(), patch = cache + "/mesa-nvk-dlss5.patch";
    QFile f(patch);
    if (!f.open(QIODevice::WriteOnly) || f.write(resource(":/nvk/mesa-nvk-dlss5.patch")) <= 0) { fail(tr("Could not write to %1.").arg(cache)); return; }
    f.close();
    QProcessEnvironment e = QProcessEnvironment::systemEnvironment();
    stripDlssgOpen(e);
    m_proc.setProcessEnvironment(e);
    m_proc.setWorkingDirectory(cache);
    setStage(Stage::Check);
    m_proc.start("bash", {"-c", QString::fromUtf8(resource(script)), "nvk-build", patch, cache + "/nvk-build", root + '/' + nvkBuildId()});
    m_proc.closeWriteChannel(); // nothing in it may wait for an answer
}

void NvkBuilder::output() {
    m_buf += m_proc.readAll();
    for (qsizetype i; (i = qMin(size_t(m_buf.indexOf('\n')), size_t(m_buf.indexOf('\r')))) >= 0;) { // curl's progress ends in \r
        const QString text = QString::fromUtf8(m_buf.left(i));
        m_buf.remove(0, i + 1);
        if (!text.trimmed().isEmpty()) line(text);
    }
}

void NvkBuilder::line(const QString &text) {
    static const QRegularExpression ninja(R"(^\[(\d+)/(\d+)\] )"), curl(R"(^[#=O\- ]*(?:(\d+)\.\d%\s*)?$)");
    static const QHash<QString, Stage> stages{{"check", Stage::Check}, {"download", Stage::Download}, {"configure", Stage::Configure},
                                              {"compile", Stage::Compile}, {"install", Stage::Install}};
    if (text.startsWith("::step ")) { setStage(stages.value(text.mid(7), m_stage)); return; }
    if (requirement(text)) return;
    if (m_stage == Stage::Download)
        if (const auto m = curl.match(text); m.hasMatch()) { if (m.hasCaptured(1)) setStage(m_stage, m.captured(1).toInt()); return; }
    if (m_stage == Stage::Compile)
        if (const auto m = ninja.match(text); m.hasMatch()) setStage(m_stage, m.captured(1).toInt() * 100 / qMax(1, m.captured(2).toInt()));
    append(text);
}

void NvkBuilder::built(int exitCode) {
    if (!busy()) return; // cancelled
    output();
    if (!m_buf.trimmed().isEmpty()) line(QString::fromUtf8(m_buf));
    m_buf.clear();
    m_checked = true;
    if (exitCode == 3) return fail(tr("Some programs needed to compile Mesa are missing."));
    if (exitCode) return fail(m_stage == Stage::Download ? tr("Could not download Mesa. Check the connection and try again.")
                                                         : tr("The build stopped with an error. The log says where."));
    if (!startNetwork) useOwnNvk(true);
    emit driverChanged();
    startTest();
}

void NvkBuilder::test(const Test &test) {
    if (busy()) return;
    begin(true);
    m_test = test;
    startTest();
}

// The setup's picture through the network, on the driver Vulkan now has.
void NvkBuilder::startTest() {
    const int run = ++m_run;
    setStage(Stage::Test);
    struct Prep { NvkPatch patch = NvkPatch::Current; unsigned arch = 0; QString err; };
    auto go = [this](const Prep &p) {
        setPatch(p.patch);
        if (p.patch != NvkPatch::Current) return fail(tr("The driver was built, but Vulkan did not load it."));
        if (m_test.dll.isEmpty() && !startNetwork) { append(tr("No DLSS 5 network installed yet: the driver was not tested.")); return finish(); }
        if (!p.err.isEmpty()) return fail(p.err);
        append(tr("Testing the DLSS 5 network on this driver…"));
        m_frames = 0;
        m_picture = QImage(":/setup/charge.jpg").convertToFormat(QImage::Format_RGBA8888);
        m_worker = std::make_unique<WorkerClient>();
        connect(m_worker.get(), &WorkerClient::started, this, &NvkBuilder::feed);
        connect(m_worker.get(), &INetWorker::failed, this, [this, r = m_run](const QString &why) { if (r == m_run) fail(why); }, Qt::QueuedConnection); // it deletes the sender
        connect(m_worker.get(), &INetWorker::result, this, [this, r = m_run](const QImage &img, float ms) {
            m_stall.stop();
            m_ms = m_ms > 0 ? qMin<double>(m_ms, ms) : ms;
            setStage(Stage::Test, ++m_frames * 100 / kTestFrames);
            if (m_frames < kTestFrames) { feed(); return; }
            const double d = pictureDifference(m_picture, img);
            QMetaObject::invokeMethod(this, [this, r, d] { // not inside the worker's own signal
                if (r != m_run) return;
                append(tr("%1 frames, %2 ms per frame at best, mean change in the picture %3 of 255").arg(m_frames).arg(m_ms, 0, 'f', 1).arg(d, 0, 'f', 2));
                // a driver that computes nothing leaves the picture as it was, a wrong one ruins it; the network's own change is about 8
                if (d < 0.2 || d > 40) { m_ms = 0; fail(tr("The network ran, but the picture that came back is wrong.")); }
                else finish();
            }, Qt::QueuedConnection);
        });
        m_stall.start();
        QString why;
        if (startNetwork) why = startNetwork(*m_worker);
        else {
            const QString exe = m_test.wine.native() ? nativeWorkerPath() : workerExePath();
            if (exe.isEmpty() || !m_worker->start(m_test.wine, workerEnvironment(defaultPrefixPath(), p.arch), exe, m_test.dll, m_picture.size()))
                why = tr("Could not start the network process.");
        }
        if (!why.isEmpty()) fail(why);
    };
    if (startNetwork) { go({}); return; }
    auto *watch = new QFutureWatcher<Prep>(this);
    connect(watch, &QFutureWatcher<Prep>::finished, this, [this, watch, run, go] {
        watch->deleteLater();
        if (run == m_run && m_stage == Stage::Test) go(watch->result());
    });
    watch->setFuture(QtConcurrent::run([test = m_test] {
        Prep p;
        p.patch = detectNvkPatch();
        if (p.patch != NvkPatch::Current || test.dll.isEmpty()) return p;
        if (test.wine.wineBin.isEmpty()) { p.err = QCoreApplication::translate("LiveFlow", "No Wine/Proton found."); return p; }
        if (test.wine.native() || prepareWinePrefix(test.wine, defaultPrefixPath(), "/usr/lib/nvidia/wine", &p.err)) p.arch = detectGpuArch(&p.err);
        return p;
    }));
}

void NvkBuilder::feed() {
    if (!m_worker) return;
    const LfNetParams p{1.0f, 0.5f, 1.0f, -1.0f, 1, 1, 0, kTestPasses}; // the Natural look
    if (m_worker->submit(m_picture, {}, p, m_frames == 0)) m_stall.start();
}

void NvkBuilder::stopWorker() {
    ++m_run;
    m_stall.stop();
    if (m_worker) { disconnect(m_worker.get(), nullptr, this, nullptr); m_worker.release()->deleteLater(); }
}

void NvkBuilder::finish() {
    stopWorker();
    // tested, so the new driver works: earlier builds are not needed any more
    const QDir dir(root);
    if (m_ms > 0 && dir.exists(nvkBuildId()))
        for (const QString &old : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
            if (old != nvkBuildId()) QDir(dir.filePath(old)).removeRecursively();
    setStage(Stage::Done);
}

void NvkBuilder::fail(const QString &why) {
    stopWorker();
    m_error = why;
    append(why);
    m_stage = Stage::Failed; m_percent = -1;
    emit changed();
}

void NvkBuilder::cancel() {
    const bool was = busy();
    stopWorker();
    m_stage = Stage::Idle; m_percent = -1; // before the process ends: its end is not a failure then
    if (m_proc.state() != QProcess::NotRunning) {
        const pid_t group = pid_t(m_proc.processId());
        if (group > 0) ::kill(-group, SIGTERM);
        if (!m_proc.waitForFinished(3000)) { if (group > 0) ::kill(-group, SIGKILL); m_proc.waitForFinished(1000); }
    }
    if (was) { append(tr("Cancelled.")); emit changed(); }
}

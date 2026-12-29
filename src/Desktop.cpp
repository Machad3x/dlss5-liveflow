#include "Desktop.h"
#include "WineEnv.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>
#include <QSysInfo>
#include <QtConcurrent/QtConcurrentRun>

QString autostartFile() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/autostart/dlss5-liveflow.desktop";
}

bool autostartOn(const QString &file) { return QFileInfo::exists(file); }

bool setAutostart(bool on, const QString &file) {
    if (!on) return !QFileInfo::exists(file) || QFile::remove(file);
    QString exe = QCoreApplication::applicationFilePath();
    for (const char *c : {"\\", "\"", "`", "$"}) exe.replace(c, QString("\\") + c); // quoted for Exec=
    exe.replace("\\", "\\\\"); // and once more, as every string of the file
    exe.replace("%", "%%");
    QDir().mkpath(QFileInfo(file).absolutePath());
    QSaveFile f(file);
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(QString("[Desktop Entry]\nType=Application\nName=DLSS 5 Live Flow\nExec=\"%1\" --tray\nIcon=dlss5-liveflow\nTerminal=false\n").arg(exe).toUtf8());
    return f.commit();
}

QString logDir() { return QStandardPaths::writableLocation(QStandardPaths::CacheLocation); }

static QString firstLine(const QString &path, const QString &prefix = {}) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    for (const QString &l : QString::fromUtf8(f.readAll()).split('\n'))
        if (l.startsWith(prefix)) return l.mid(prefix.size()).simplified();
    return {};
}

QString systemReport(const QString &runner, const QString &dllVersion, const QString &srVersion) {
    QString gpu, driver;
    if (nvidiaModuleLoaded()) {
        const QString cards = "/proc/driver/nvidia/gpus/";
        for (const QString &d : QDir(cards).entryList(QDir::Dirs | QDir::NoDotAndDotDot)) if (gpu.isEmpty()) gpu = firstLine(cards + d + "/information", "Model:");
        driver = firstLine("/proc/driver/nvidia/version", "NVRM version:");
    } else if (const NvkDevice d = nvkDevice(); !d.name.isEmpty()) { gpu = d.name; driver = "Mesa NVK"; }
    auto known = [](const QString &s) { return s.isEmpty() ? QString("?") : s; };
    return QString("DLSS 5 Live Flow %1\nSystem: %2, Linux %3\nDesktop: %4 (%5)\nGPU: %6\nDriver: %7\nNetwork runs in: %8\nnvngx_dlssnr.dll: %9\n")
               .arg(LF_VERSION, QSysInfo::prettyProductName(), QSysInfo::kernelVersion(), known(qEnvironmentVariable("XDG_CURRENT_DESKTOP")),
                    known(qEnvironmentVariable("XDG_SESSION_TYPE")), known(gpu), known(driver), known(runner), known(dllVersion))
           + "DLSS Super Resolution: " + known(srVersion) + "\nQt: " + qVersion() + "\n";
}

bool discardPrefix(const QString &prefixDir) {
    if (!QFileInfo::exists(prefixDir)) return true;
    // renamed first: a wineserver still closing down writes its registry there, not into the next prefix
    const QString old = QString("%1.old-%2").arg(prefixDir).arg(QDateTime::currentMSecsSinceEpoch());
    if (!QDir().rename(prefixDir, old)) return false;
    (void)QtConcurrent::run([old] { QDir(old).removeRecursively(); }); // links (drive z: is /) are removed, not followed
    return true;
}

#include "AnrSdk.h"
#include "NgxDll.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtConcurrent/QtConcurrentRun>
#include <memory>

namespace {
bool hashIs(const QString &path, const char *sha256) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    QCryptographicHash h(QCryptographicHash::Sha256);
    return h.addData(&f) && h.result().toHex() == sha256;
}

// Next to where it goes, then renamed: a folder that is there is a whole one.
bool unpack(const QString &archive, const QString &root, QString *err) {
    if (!hashIs(archive, kAnrSha256)) { *err = QCoreApplication::translate("NgxDll", "Checksum mismatch: the download was rejected."); return false; }
    QDir().mkpath(root);
    QTemporaryDir tmp(root + "/unpack-XXXXXX");
    QProcess p;
    p.start("tar", {"-xzf", archive, "-C", tmp.path()});
    if (!tmp.isValid() || !p.waitForStarted(3000) || !p.waitForFinished(300000) || p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0) {
        *err = QCoreApplication::translate("Anr", "Could not unpack the ANR SDK.");
        return false;
    }
    const QString to = root + '/' + kAnrName;
    if (anrReady(root)) return true; // another download got there first
    QDir(to).removeRecursively();
    if (QDir().rename(tmp.filePath(kAnrName), to) && anrReady(root)) return true;
    *err = QCoreApplication::translate("Anr", "Could not unpack the ANR SDK.");
    return false;
}

void onMain(std::function<void()> f) { QMetaObject::invokeMethod(QCoreApplication::instance(), std::move(f), Qt::QueuedConnection); }
} // namespace

QString anrRoot() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/anr"; }
QString anrDir(const QString &root) { return root + '/' + kAnrName + "/bin"; }
bool anrReady(const QString &root) { return hashIs(anrDir(root) + "/libanr.so", kAnrLibSha256); }
QString anrLocalArchive() { return QStandardPaths::writableLocation(QStandardPaths::DownloadLocation) + '/' + kAnrName + ".tar.gz"; }

void installAnr(QNetworkAccessManager *net, const QString &root, const QString &local, const std::function<void(int percent)> &progress,
                const std::function<void(bool ok, const QString &err)> &done) {
    (void)QtConcurrent::run([net = QPointer<QNetworkAccessManager>(net), root, local, progress, done] { // hashing and unpacking block
        QString err;
        if (hashIs(local, kAnrSha256) && unpack(local, root, &err)) { onMain([net, done] { if (net) done(true, {}); }); return; }
        onMain([net, root, progress, done] {
            if (!net) return;
            auto tmp = std::make_shared<QTemporaryDir>();
            const QString file = tmp->filePath("anr.tar.gz");
            downloadTo(net, QUrl(kAnrUrl), file, progress, [net, tmp, file, root, done](bool ok, const QString &why) {
                if (!ok) { done(false, why); return; }
                (void)QtConcurrent::run([net, tmp, file, root, done] {
                    QString err;
                    const bool good = unpack(file, root, &err);
                    onMain([net, done, good, err] { if (net) done(good, err); });
                });
            });
        });
    });
}

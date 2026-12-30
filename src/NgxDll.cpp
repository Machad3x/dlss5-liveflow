#include "NgxDll.h"
#include <QStandardPaths>
#include <QCoreApplication>
#include <QDir>
extern "C" {
#include "arch_scan.h"
}
#include <QDirIterator>
#include <QFile>
#include <QCryptographicHash>
#include <QFileInfo>
#include <QDateTime>
#include <QHash>
#include <QMutex>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QtConcurrent>
#include <cstring>

namespace {
struct Pe {
    const uchar *d = nullptr; qint64 size = 0; quint32 secTable = 0, nSec = 0;
    template <class T> bool rd(qint64 off, T &out) const {
        if (off < 0 || off + qint64(sizeof(T)) > size) return false;
        std::memcpy(&out, d + off, sizeof(T)); return true;
    }
    qint64 rvaToOff(quint32 rva) const {
        for (quint32 i = 0; i < nSec; i++) {
            const qint64 s = secTable + i * 40;
            quint32 vsize, va, rsize, raw;
            if (!rd(s + 8, vsize) || !rd(s + 12, va) || !rd(s + 16, rsize) || !rd(s + 20, raw)) return -1;
            if (rva >= va && rva < va + qMax(vsize, rsize)) return qint64(raw) + (rva - va);
        }
        return -1;
    }
};
} // namespace

static NgxDllInfo readNgxDll(const QString &path) {
    NgxDllInfo info;
    QFile f(path);
    if (!f.exists()) { info.error = QCoreApplication::translate("NgxDll", "The file does not exist."); return info; }
    if (!f.open(QIODevice::ReadOnly)) { info.error = QCoreApplication::translate("NgxDll", "Could not open the file."); return info; }
    Pe pe; pe.size = f.size(); pe.d = f.map(0, pe.size);
    const QString notPe = QCoreApplication::translate("NgxDll", "The file is not a valid Windows DLL.");
    quint32 lfanew = 0, sig = 0; quint16 machine = 0, nSec = 0, optSize = 0, magic = 0;
    if (!pe.d || pe.size < 64 || std::memcmp(pe.d, "MZ", 2) != 0 || !pe.rd(0x3C, lfanew) ||
        !pe.rd(lfanew, sig) || sig != 0x4550 || !pe.rd(lfanew + 4, machine) || !pe.rd(lfanew + 6, nSec) ||
        !pe.rd(lfanew + 20, optSize) || !pe.rd(lfanew + 24, magic)) { info.error = notPe; return info; }
    if (machine != 0x8664 || magic != 0x20B) { info.error = QCoreApplication::translate("NgxDll", "The DLL is not 64-bit."); return info; }
    pe.secTable = lfanew + 24 + optSize; pe.nSec = nSec;

    quint32 expRva = 0, nNames = 0, namesRva = 0;
    bool found = false;
    if (pe.rd(lfanew + 24 + 112, expRva) && expRva) {
        const qint64 exp = pe.rvaToOff(expRva);
        if (exp >= 0 && pe.rd(exp + 24, nNames) && pe.rd(exp + 32, namesRva)) {
            const qint64 names = pe.rvaToOff(namesRva);
            for (quint32 i = 0; names >= 0 && i < nNames && !found; i++) {
                quint32 nameRva = 0; if (!pe.rd(names + 4 * i, nameRva)) break;
                const qint64 o = pe.rvaToOff(nameRva);
                static const char want[] = "NVSDK_NGX_VULKAN_Init_Ext";
                found = o >= 0 && o + qint64(sizeof want) <= pe.size && std::memcmp(pe.d + o, want, sizeof want) == 0;
            }
        }
    }
    if (!found) { info.error = QCoreApplication::translate("NgxDll", "The DLL has no NVSDK_NGX_VULKAN_Init_Ext (it is not the DLSS 5 network)."); return info; }

    for (quint32 i = 0; i < pe.nSec; i++) { // VS_FIXEDFILEINFO lives in .rsrc
        const qint64 s = pe.secTable + i * 40;
        if (s + 40 > pe.size || std::memcmp(pe.d + s, ".rsrc", 5) != 0) continue;
        quint32 rsize = 0, raw = 0; pe.rd(s + 16, rsize); pe.rd(s + 20, raw);
        if (qint64(raw) >= pe.size) continue; // a corrupt .rsrc header can point the search outside the mapping
        static const uchar magicSig[] = {0xBD, 0x04, 0xEF, 0xFE};
        const uchar *beg = pe.d + raw, *end = pe.d + qMin<qint64>(pe.size, qint64(raw) + rsize);
        const uchar *hit = std::search(beg, end, magicSig, magicSig + 4);
        quint32 ms = 0, ls = 0;
        if (hit != end && pe.rd(hit - pe.d + 8, ms) && pe.rd(hit - pe.d + 12, ls))
            info.version = QString("%1.%2.%3.%4").arg(ms >> 16).arg(ms & 0xFFFF).arg(ls >> 16).arg(ls & 0xFFFF);
    }
    // The worker patches the GPU-architecture switch it finds by its byte pattern (RIP-relative, so the
    // file bytes match the loaded image): a build without exactly one such switch cannot run here.
    size_t callOff = 0, afterOff = 0;
    if (find_arch_check(pe.d, size_t(pe.size), &callOff, &afterOff) != 1) {
        info.error = QString(QCoreApplication::translate("NgxDll", "This DLSS 5 network version (%1) is not supported: the app does not recognise its code.")).arg(info.version);
        return info;
    }
    info.ok = true;
    return info;
}

QString findNgxDllIn(const QString &dirOrFile) {
    const QFileInfo fi(dirOrFile);
    if (fi.isFile()) return fi.absoluteFilePath();
    if (!fi.isDir()) return {};
    for (const char *rel : {"dlss 5/new/nvngx_dlssnr.dll", "dlss 5/old/nvngx_dlssnr.dll"})
        if (QFileInfo::exists(fi.absoluteFilePath() + "/" + rel)) return fi.absoluteFilePath() + "/" + rel;
    QStringList hits; // e.g. the folder above "mod files"
    const int base = fi.absoluteFilePath().count('/');
    QDirIterator it(fi.absoluteFilePath(), {"nvngx_dlssnr.dll"}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) { const QString p = it.next(); if (p.count('/') - base <= 4) hits << p; }
    std::stable_sort(hits.begin(), hits.end(), [](const QString &a, const QString &b) { return a.contains("/new/") > b.contains("/new/"); });
    return hits.value(0);
}

NgxInstall installNgxDll(const QString &fileOrDir, const QString &ngxDir) {
    NgxInstall r;
    const QString found = findNgxDllIn(fileOrDir);
    if (found.isEmpty()) { r.message = QCoreApplication::translate("NgxDll", "No nvngx_dlssnr.dll there."); return r; }
    const NgxDllInfo info = validateNgxDll(found);
    if (!info.ok) { r.message = QCoreApplication::translate("NgxDll", "This file will not do: ") + info.error; return r; }
    const QString dest = ngxDir + "/nvngx_dlssnr.dll";
    if (QFileInfo(found).canonicalFilePath() != QFileInfo(dest).canonicalFilePath()) {
        QDir().mkpath(ngxDir);
        const QString part = dest + ".part";
        QFile::remove(part);
        if (!QFile::copy(found, part) || (QFile::exists(dest) && !QFile::remove(dest)) || !QFile::rename(part, dest)) {
            QFile::remove(part);
            r.message = QCoreApplication::translate("NgxDll", "Could not copy the DLL to ") + ngxDir + ".";
            return r;
        }
    }
    r.ok = true; r.path = dest;
    r.message = QString(QCoreApplication::translate("NgxDll", "DLSS 5 found (version %1).")).arg(info.version);
    return r;
}

bool isSrDll(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly) || f.read(2) != "MZ") return false;
    f.seek(0);
    return f.readAll().contains("NVSDK_NGX_VULKAN_CreateFeature");
}

QString dllFileVersion(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    const QByteArray d = f.readAll();
    // VS_FIXEDFILEINFO: its signature, then its struct version 1.0 (the signature alone also turns up in code)
    const QByteArray sig("\xBD\x04\xEF\xFE\x00\x00\x01\x00", 8);
    const int at = d.lastIndexOf(sig);
    if (at < 0 || at + 16 > d.size()) return {};
    quint32 ms, ls;
    std::memcpy(&ms, d.constData() + at + 8, 4); std::memcpy(&ls, d.constData() + at + 12, 4);
    return QString("%1.%2.%3.%4").arg(ms >> 16).arg(ms & 0xFFFF).arg(ls >> 16).arg(ls & 0xFFFF);
}

QString gitBlobSha1(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    QCryptographicHash h(QCryptographicHash::Sha1);
    h.addData(QByteArray("blob ") + QByteArray::number(f.size()) + QByteArray(1, '\0'));
    if (!h.addData(&f)) return {};
    return QString::fromLatin1(h.result().toHex());
}

QString dlssFgDir() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/dlssg"; }

bool versionNewer(const QString &have, const QString &want) {
    const auto parts = [](const QString &v) {
        QList<int> p;
        for (const QString &s : v.split('.')) p << s.toInt();
        return p;
    };
    const QList<int> a = parts(have), b = parts(want);
    for (int i = 0; i < b.size(); i++) {
        const int x = i < a.size() ? a[i] : 0;
        if (b[i] > x) return true;
        if (b[i] < x) return false;
    }
    return false;
}

void downloadTo(QNetworkAccessManager *net, const QUrl &url, const QString &path, const std::function<void(int percent)> &progress,
                const std::function<void(bool ok, const QString &err)> &done) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QNetworkRequest rq{url};
    rq.setTransferTimeout(QNetworkRequest::DefaultTransferTimeout); // idle timeout: a stalled connection aborts instead of wedging the caller forever
    QNetworkReply *r = net->get(rq);
    auto *file = new QSaveFile(path, r); // goes with the reply
    file->open(QIODevice::WriteOnly);
    QObject::connect(r, &QNetworkReply::readyRead, file, [r, file] { file->write(r->readAll()); });
    if (progress) QObject::connect(r, &QNetworkReply::downloadProgress, file, [progress](qint64 got, qint64 total) {
        if (total > 0) progress(int(got * 100 / total));
    });
    QObject::connect(r, &QNetworkReply::finished, file, [r, file, done] {
        r->deleteLater();
        file->write(r->readAll());
        const bool ok = r->error() == QNetworkReply::NoError && file->commit();
        if (!ok) file->cancelWriting();
        done(ok, r->errorString());
    });
}

void downloadSrFile(QNetworkAccessManager *net, const QString &dir, bool native, const std::function<void(int percent)> &progress,
                    const std::function<void(bool ok, const QString &err)> &done) {
    downloadTo(net, QUrl(native ? kSrLibUrl : kSrDllUrl), dir + '/' + (native ? kSrLibName : "nvngx_dlss.dll"), progress,
               [dir, native, done](bool ok, const QString &err) { done(ok && srReady(dir, native), err); });
}

// Reading hundreds of MB takes a good part of a second, on every start: a file that did not change is read once.
NgxDllInfo validateNgxDll(const QString &path) {
    static QMutex mx;
    static QHash<QString, NgxDllInfo> known;
    const QFileInfo f(path);
    const QString key = QString("%1|%2|%3").arg(f.canonicalFilePath()).arg(f.size()).arg(f.lastModified().toMSecsSinceEpoch());
    { QMutexLocker l(&mx); if (known.contains(key)) return known.value(key); }
    const NgxDllInfo info = readNgxDll(path);
    if (info.ok) { QMutexLocker l(&mx); known.insert(key, info); }
    return info;
}

NrRelease pickNrRelease(const QByteArray &releasesJson) {
    NrRelease best;
    for (const QJsonValue &item : QJsonDocument::fromJson(releasesJson).array()) {
        const QJsonObject o = item.toObject();
        const QString tag = o["tag_name"].toString();
        if (!tag.startsWith("dll-") || o["draft"].toBool() || o["prerelease"].toBool()) continue;
        NrRelease rel;
        rel.version = tag.mid(4);
        for (const QJsonValue &v : o["assets"].toArray()) {
            const QJsonObject a = v.toObject();
            const QString n = a["name"].toString();
            if (n.endsWith(".zip")) rel.zipUrl = a["browser_download_url"].toString();
            if (n == "SHA256SUMS") rel.sumsUrl = a["browser_download_url"].toString();
        }
        rel.ok = !rel.version.isEmpty() && !rel.zipUrl.isEmpty() && !rel.sumsUrl.isEmpty();
        if (rel.ok && (!best.ok || versionNewer(best.version, rel.version))) best = rel;
    }
    if (!best.ok) best.error = QCoreApplication::translate("NgxDll", "The latest release has no DLL or checksums.");
    return best;
}

void fetchNrRelease(const std::function<void(NrRelease)> &done) {
    auto *net = new QNetworkAccessManager; // deleted with the reply
    QNetworkRequest q{QUrl(kNrReleaseApi)};
    q.setRawHeader("Accept", "application/vnd.github+json");
    q.setHeader(QNetworkRequest::UserAgentHeader, "dlss5-liveflow");
    q.setTransferTimeout(QNetworkRequest::DefaultTransferTimeout); // idle timeout: never let a stalled API call wedge the download buttons
    QNetworkReply *r = net->get(q);
    QObject::connect(r, &QNetworkReply::finished, net, [net, r, done] {
        NrRelease rel;
        r->deleteLater(); net->deleteLater();
        if (r->error() != QNetworkReply::NoError) rel.error = r->errorString();
        else rel = pickNrRelease(r->readAll());
        done(rel);
    });
}

bool matchesSums(const QString &sumsText, const QString &path) {
    const QString base = QFileInfo(path).fileName();
    QString want;
    for (const QString &line : sumsText.split('\n')) {
        const QStringList t = line.simplified().split(' ', Qt::SkipEmptyParts);
        if (t.size() < 2) continue;
        QString name = t.last();
        if (name.startsWith('*')) name.remove(0, 1); // binary-mode marker
        if (name == base) { want = t.first(); break; }
    }
    if (want.isEmpty()) return false;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    QCryptographicHash h(QCryptographicHash::Sha256);
    if (!h.addData(&f)) return false;
    return QString::fromLatin1(h.result().toHex()).compare(want, Qt::CaseInsensitive) == 0;
}

bool fgLibValid(const QString &dir) {
    return matchesSums(QString("%1  %2").arg(kFgLibSha256, kFgLibName), dir + "/" + kFgLibName);
}

bool srLibValid(const QString &dir) {
    return matchesSums(QString("%1  %2").arg(kSrLibSha256, kSrLibName), dir + "/" + kSrLibName);
}

bool srReady(const QString &dir, bool native) { return native ? srLibValid(dir) : isSrDll(dir + "/nvngx_dlss.dll"); }

QString srFileVersion(const QString &dir, bool native) {
    if (!srReady(dir, native)) return {};
    return native ? QString(kSrLibVersion) : dllFileVersion(dir + "/nvngx_dlss.dll");
}

void installNrRelease(const NrRelease &rel, const QString &ngxDir,
                      const std::function<void(bool ok, const QString &msg)> &done, const std::function<void(int percent)> &progress) {
    auto *net = new QNetworkAccessManager;
    auto tmp = std::make_shared<QTemporaryDir>(); // removed when the last lambda below lets go
    if (!tmp->isValid()) { net->deleteLater(); done(false, QCoreApplication::translate("NgxDll", "No space for the temporary download.")); return; }
    const QString zip = tmp->filePath("release.zip"), sums = tmp->filePath("SHA256SUMS");
    downloadTo(net, rel.sumsUrl, sums, {}, [net, tmp, rel, zip, sums, ngxDir, done, progress](bool ok, const QString &err) {
        if (!ok) { net->deleteLater(); done(false, err); return; }
        downloadTo(net, rel.zipUrl, zip, progress, [net, tmp, zip, sums, ngxDir, done](bool ok2, const QString &err2) {
            if (!ok2) { net->deleteLater(); done(false, err2); return; }
            net->deleteLater(); // the downloads are done; the worker below only needs the files on disk
            // Unpacking (~500 MB), hashing and copying all block: keep them off the GUI thread.
            QtConcurrent::run([tmp, zip, sums, ngxDir, done] {
                bool ok = false;
                QString msg;
                // Unpack first: SHA256SUMS names the file inside the zip (nvngx_dlssnr.dll), not the zip itself.
                const QString out = tmp->filePath("out");
                QDir().mkpath(out);
                auto run = [](const QString &prog, const QStringList &args) {
                    QProcess p;
                    p.start(prog, args);
                    if (!p.waitForStarted(3000)) return false;
                    // a slow disk needs its time; exitCode() alone reads 0 while the process still runs
                    return p.waitForFinished(300000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
                };
                if (run("unzip", {"-oq", zip, "-d", out}) || run("bsdtar", {"-xf", zip, "-C", out})) {
                    // Verify exactly the bytes about to be installed, against the release's own contract.
                    QFile sf(sums);
                    const QString sumsText = sf.open(QIODevice::ReadOnly) ? QString::fromUtf8(sf.readAll()) : QString();
                    if (matchesSums(sumsText, findNgxDllIn(out))) {
                        const NgxInstall inst = installNgxDll(out, ngxDir);
                        ok = inst.ok;
                        msg = inst.message;
                    } else {
                        msg = QCoreApplication::translate("NgxDll", "Checksum mismatch: the download was rejected.");
                    }
                } else {
                    msg = QCoreApplication::translate("NgxDll", "Could not unpack the release (no unzip nor bsdtar?).");
                }
                if (auto *app = QCoreApplication::instance()) // done() touches the UI: deliver it on the main thread
                    QMetaObject::invokeMethod(app, [done, ok, msg] { done(ok, msg); }, Qt::QueuedConnection);
                else
                    done(ok, msg);
            });
        });
    });
}

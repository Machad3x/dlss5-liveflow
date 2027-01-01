#include "OptiScaler.h"
#include "NgxDll.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPointer>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QTemporaryDir>
#include <QThreadPool>
#include <algorithm>

namespace {
const QString kBackup = ".liveflow-bak";

const QString kRuntimes = "https://github.com/janblade/dlssnr-runtimes/releases/download/";
OptiFile runtimeZip(const char *name, const char *sha256, qint64 size) { return {name, kRuntimes + "310.9.16/" + name, sha256, size}; }

QNetworkReply *get(QNetworkAccessManager *net, const QString &url) {
    QNetworkRequest q{QUrl(url)};
    if (url.contains("api.github.com")) q.setRawHeader("Accept", "application/vnd.github+json");
    q.setHeader(QNetworkRequest::UserAgentHeader, "dlss5-liveflow");
    q.setTransferTimeout(QNetworkRequest::DefaultTransferTimeout);
    return net->get(q);
}

QList<OptiFile> releaseFiles(const QJsonObject &release) {
    QList<OptiFile> files;
    for (const QJsonValue &v : release["assets"].toArray()) {
        const QJsonObject a = v.toObject();
        const QString digest = a["digest"].toString();
        files << OptiFile{a["name"].toString(), a["browser_download_url"].toString(), digest.startsWith("sha256:") ? digest.mid(7) : QString(), a["size"].toInteger()};
    }
    return files;
}

bool sameSha256(const QString &path, const QString &want) {
    QFile f(path);
    QCryptographicHash h(QCryptographicHash::Sha256);
    return f.open(QIODevice::ReadOnly) && h.addData(&f) && QString::fromLatin1(h.result().toHex()).compare(want, Qt::CaseInsensitive) == 0;
}

QString appDll() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/ngx/nvngx_dlssnr.dll"; }
QString g_appDllSha256; // main thread

// A path of a zip or a manifest that stays inside the folder it is put in.
bool safePath(const QString &p) {
    if (p.isEmpty() || p.startsWith('/') || p.contains('\\') || p.contains(':') || p.contains(QChar(0))) return false;
    const QStringList parts = p.split('/');
    return std::none_of(parts.begin(), parts.end(), [](const QString &s) { return s.isEmpty() || s == "." || s == ".."; });
}

// Files of an unpacked zip -> where they are. Some zips made on Windows have '\' in their paths.
QHash<QString, QString> filesIn(const QString &dir) {
    QHash<QString, QString> files;
    QDirIterator it(dir, QDir::Files | QDir::Hidden | QDir::NoSymLinks, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QString rel = path.mid(dir.size() + 1).replace('\\', '/');
        if (safePath(rel)) files.insert(rel, path);
    }
    return files;
}

// Windows programs do not tell Dxgi.dll from dxgi.dll: the spelling already in the folder is the one to use.
QString asOnDisk(const QString &dir, const QString &rel) {
    QString out;
    for (const QString &part : rel.split('/')) {
        QString name = part;
        const QDir d(dir + '/' + out);
        if (!QFileInfo::exists(d.filePath(part)))
            for (const QString &e : d.entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot))
                if (e.compare(part, Qt::CaseInsensitive) == 0) { name = e; break; }
        out += (out.isEmpty() ? "" : "/") + name;
    }
    return out;
}

bool writeJson(const QString &path, const QJsonObject &o) {
    QSaveFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(QJsonDocument(o).toJson()) >= 0 && f.commit();
}

QJsonObject readJson(const QString &path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()).object() : QJsonObject();
}

QString installsFile() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/optiscaler.json"; }

bool noteInstall(const QString &gameDir, const QString &exeDir) { // exeDir "": gone
    QJsonObject o = readJson(installsFile());
    if (exeDir.isEmpty()) o.remove(gameDir); else o[gameDir] = exeDir;
    QDir().mkpath(QFileInfo(installsFile()).absolutePath());
    return writeJson(installsFile(), o);
}

void dropEmptyFolders(const QString &exeDir, const QJsonObject &files) {
    QSet<QString> dirs;
    for (const QString &rel : files.keys()) for (QString d = rel.section('/', 0, -2); !d.isEmpty(); d = d.section('/', 0, -2)) dirs << d;
    QStringList deepest(dirs.begin(), dirs.end());
    std::sort(deepest.begin(), deepest.end(), [](const QString &a, const QString &b) { return a.count('/') > b.count('/'); });
    for (const QString &d : deepest) QDir(exeDir).rmdir(d); // only when empty
}
} // namespace

QString appDllSha256() { return g_appDllSha256; }

void lookAtAppDll(const std::function<void()> &done) {
    QThreadPool::globalInstance()->start([done] {
        QFile f(appDll());
        QCryptographicHash h(QCryptographicHash::Sha256);
        const QString sha = f.open(QIODevice::ReadOnly) && h.addData(&f) ? QString::fromLatin1(h.result().toHex()) : QString();
        QMetaObject::invokeMethod(QCoreApplication::instance(), [done, sha] { g_appDllSha256 = sha; done(); }, Qt::QueuedConnection);
    });
}

const QList<OptiRuntime> &optiRuntimes() {
    // from https://github.com/janblade/dlssnr-runtimes, whose list OptiScaler F5's own setup uses
    static const QList<OptiRuntime> all = {
        {"310.9.16-nvidia", "310.9.16 NVIDIA", {50}, runtimeZip("nvngx_dlssnr_310.9.16-nvidia.zip", "e5a47df515eeb7bdc6540a610ab20635dce3481c321b134393f7a297febbba1b", 188430082), "2bc19bc09a7b89dd44f73e2ac0108fcc586e2154bdd0830f242f4f040e28789f"},
        {"310.9.16-shortfuse", "310.9.16 ShortFuse", {20, 30, 40}, runtimeZip("nvngx_dlssnr_310.9.16-shortfuse.zip", "4d0966c87676312b6468cc513ec7ee28618be068104fd97af9fe58ca663a8437", 198205592), "cdfa6c1ec784867182164c7836f324f087b5c9f374d0c9fe46f54999feabf3ed"},
        {"v7", "V7", {20, 30}, runtimeZip("nvngx_dlssnr_v7.zip", "d87e2d8b7dbb76acbab4faed74707ff773fbc7ddbc0792a5848aca033a08dd04", 252538542), "30b6b599dbc593e5f9a8a0ddb2edac6f2f15ad0eaa967cd6bb0ab6bb224825c3"},
        {"v7b", "V7b", {20, 30}, runtimeZip("nvngx_dlssnr_v7b.zip", "9f279844703a9253c8cf958fb4d1ccf63c97462405495f7a3228a502580b3740", 252523598), "8cb485975a3205945cfba3c267cb4b02ee1313352e2822cfdc536544e6810a08"},
        {"v7c", "V7c", {30}, runtimeZip("nvngx_dlssnr_v7c.zip", "1deda1964011e66bade5d02b92f84f2a490e0e747b1d0d17ddfd2873b4c0dc86", 252509271), "656519f3695fb64db16395d8e4d6745eba718ecc8e9d25e2c3c7f15a5aad9612", true},
        {"v8", "V8", {20, 30}, runtimeZip("nvngx_dlssnr_v8.zip", "b4047b8dd67476a5d40d336e0b0734e8957ef21109cd29efdc03236276029aae", 246127409), "b5046907fb80e90926c6aa275b48dc7ffb81cfa05d46380ddc66c72692d777ba"},
        {"v8b", "V8b", {20, 30}, runtimeZip("nvngx_dlssnr_v8b.zip", "610316ffa7e20f9c85da45f4d9b98bbad1dfefd56c696e6e13ec9ae642c7028e", 246087750), "e92cb312684e4c5f34d34dbbc7510aa83f57218c4ac101fe1b4d505e5d268f59"},
        {"v8c", "V8c", {30}, runtimeZip("nvngx_dlssnr_v8c.zip", "33a34811e1f117f7debc6942593ed0f48340362d4f5eb6c86178339336913f6a", 246023199), "7dab2c44b3ec923ee7ee664f7c05c97c76838f2d3dfd179fa192926384e24088", true}};
    return all;
}

const OptiFile &optiKernelBase() {
    static const OptiFile f{"wilsjo2-nvfp4-v0.10.3.3.zip", kRuntimes + "nvfp4-v0.10.3.3/wilsjo2-nvfp4-v0.10.3.3.zip", "4973914b11eac62bcde1557e1b732a20b1bcd52605409377a2cfaffd0ca96b1c", 988299059};
    return f;
}

QString optiLaunchOptions(const QString &proxy, bool dinput8) {
    // not PROTON_NVIDIA_NVCUDA=1: Crimson Desert does not start with it, even without OptiScaler
    return QString("WINEDLLOVERRIDES=\"%1%2=n,b\" PROTON_ENABLE_NVAPI=1 %command%").arg(proxy.section('.', 0, 0), dinput8 ? ",dinput8" : "");
}

QString optiReleaseApi(const QString &source, const QString &channel) {
    if (source == "unlocked") return "https://api.github.com/repos/ShyVortex/dlss-unlocked/releases/latest";
    return "https://api.github.com/repos/janblade/OptiScaler-F5-DLSSNR-Multipass/releases/" + QString(channel == "nightly" ? "tags/nightly" : "latest");
}

OptiRelease parseOptiRelease(const QByteArray &json, const QString &source, const QString &channel) {
    OptiRelease r; r.source = source; r.channel = channel;
    const QJsonObject o = QJsonDocument::fromJson(json).object();
    r.tag = o["tag_name"].toString();
    r.date = o["published_at"].toString();
    const QList<OptiFile> files = releaseFiles(o);
    for (const OptiFile &f : files) {
        const QString n = f.name.toLower();
        if (source == "unlocked") { if (n.startsWith("dlss-unlocked-standalone") && n.endsWith(".zip")) r.main = f; continue; }
        if (n == "optional-packs.json") r.packList = f;
        else if (n.endsWith(".zip") && n.contains("optiscaler") && !n.startsWith("optional")) r.main = f;
    }
    if (source == "unlocked") {
        r.packs << OptiPack{"repatch", OptiScaler::tr("REFramework patch, for Capcom's RE Engine games"), {}, {}}
                << OptiPack{"sr-rr", OptiScaler::tr("DLSS SR and RR acceleration"), {}, {20, 30}};
    } else {
        for (const OptiFile &f : files) {
            if (!f.ok()) continue;
            if (f.name == "Optional-Model-Weights.zip") r.packs << OptiPack{"weights", OptiScaler::tr("Model weights (other looks)"), f, {}};
            if (f.name == "Optional-INT8-Kernels.zip") // both cards' sets in one zip
                r.packs << OptiPack{"int8-rtx30", "INT8 (RTX 30+)", f, {30, 40, 50}, true, true} << OptiPack{"int8-rtx20", "INT8 (RTX 20)", f, {20}, true};
        }
        r.packs << OptiPack{"fp8-rtx30", "FP8 (RTX 30+)", {}, {30, 40, 50}, true, true} << OptiPack{"nvfp4", "NVFP4 (RTX 50)", {}, {50}, true, true};
    }
    r.ok = r.main.ok() && !r.tag.isEmpty();
    if (!r.ok) r.error = OptiScaler::tr("This release has no download the app knows.");
    return r;
}

void addListedPacks(OptiRelease &rel, const QByteArray &packsJson, const QByteArray &releaseJson) {
    const QList<OptiFile> files = releaseFiles(QJsonDocument::fromJson(releaseJson).object());
    const QJsonArray list = QJsonDocument::fromJson(packsJson).object()["packs"].toArray();
    for (const QJsonValue &v : list) {
        const QJsonObject o = v.toObject();
        OptiPack p; p.id = o["id"].toString(); p.name = o["name"].toString(); p.kernels = o["kind"].toString() != "weights";
        if (p.id.isEmpty() || !safePath(p.name) || p.name.contains('/')) continue;
        if (!p.kernels) p.name = OptiScaler::tr("Model weights (other looks)");
        for (const QJsonValue &s : o["series"].toArray()) p.series << s.toInt();
        p.base = !o["nvfp4"].toArray().isEmpty();
        if (const QString zip = o["zip"].toString(); !zip.isEmpty()) {
            for (const OptiFile &f : files) if (f.name == zip) p.file = f;
            if (!p.file.ok()) continue;
        }
        rel.packs.removeIf([&](const OptiPack &q) { return q.id == p.id; }); // the release's own word over ours
        rel.packs << p;
    }
}

void planMain(OptiPlan &plan, const QString &unpacked, const QString &source, const QString &proxy, const QStringList &packs) {
    const QHash<QString, QString> files = filesIn(unpacked);
    const QString dll = source == "unlocked" ? "dxgi.dll" : "OptiScaler.dll";
    for (auto it = files.begin(); it != files.end(); ++it) {
        const QString &p = it.key();
        QString to;
        if (p == dll) to = proxy;
        else if (p == "OptiScaler.ini" || p == "nvngx.dll_dlssnr.dll" || p == "nvngx_dlssnr.dll") to = p;
        else if (p.startsWith("OptiScaler/dlssg_sm86/dlssg_sm86/sr/") || p.startsWith("OptiScaler/dlssg_sm86/dlssg_sm86/rr/")) to = packs.contains("sr-rr") ? p : QString();
        else if (p.startsWith("OptiScaler/")) to = p;
        else if (p.startsWith("Licenses/")) to = "OptiScaler/" + p; // not mixed with a game's own
        else if (p == "LICENSE") to = "OptiScaler/Licenses/LICENSE";
        else if (p == "REPatch/dinput8.dll" && packs.contains("repatch")) to = "dinput8.dll";
        if (!to.isEmpty()) plan.files.insert(to, it.value()); // the rest: guides and setup scripts
    }
    if (!plan.files.contains(proxy) || !plan.files.contains("OptiScaler.ini")) plan.error = OptiScaler::tr("The download is not the OptiScaler the app knows.");
}

void planPack(OptiPlan &plan, const QString &unpacked, const OptiPack &pack) {
    const QHash<QString, QString> files = filesIn(unpacked);
    bool any = false;
    for (auto it = files.begin(); it != files.end(); ++it) {
        const QString &p = it.key();
        QString to;
        if (pack.kernels) { if (p.startsWith("OptiScaler/nr_kernels/" + pack.name + '/')) to = p; }
        else if (p.startsWith("nr_weights/")) to = "OptiScaler/" + p;
        else if (p.startsWith("OptiScaler/nr_weights/")) to = p;
        if (!to.isEmpty()) { plan.files.insert(to, it.value()); any = true; }
    }
    if (!any) plan.error = OptiScaler::tr("%1 is not in its download.").arg(pack.name);
}

QHash<QString, qint64> optiBaseFiles(const OptiPlan &plan, const OptiPack &pack) {
    QHash<QString, qint64> need;
    QFile f(plan.files.value("OptiScaler/nr_kernels/" + pack.name + "/set.txt"));
    if (!f.open(QIODevice::ReadOnly)) return need;
    static const QRegularExpression line("^file\\.\\d+=([A-Za-z0-9_./-]+)\\|(\\d+)\\|");
    while (!f.atEnd()) {
        const auto m = line.match(QString::fromUtf8(f.readLine()));
        if (m.hasMatch() && safePath(m.captured(1))) need.insert("OptiScaler/nvfp4/" + m.captured(1), m.captured(2).toLongLong());
    }
    return need;
}

QJsonObject optiInstalled(const QString &exeDir) { return readJson(exeDir + '/' + kOptiManifest); }

QString foreignOptiScaler(const QString &exeDir) {
    const QJsonObject ours = optiInstalled(exeDir)["files"].toObject();
    for (const char *p : kOptiProxies) {
        const QString rel = asOnDisk(exeDir, p);
        if (ours.contains(rel)) continue;
        QFile f(exeDir + '/' + rel);
        if (f.size() < (1 << 20) || !f.open(QIODevice::ReadOnly)) continue;
        if (f.readAll().contains("OptiScaler.ini") || (f.seek(0) && f.readAll().contains(QByteArray("O\0p\0t\0i\0S\0c\0a\0l\0e\0r\0", 20)))) return p;
    }
    return {};
}

bool applyOptiScaler(const QString &exeDir, const OptiPlan &plan, QJsonObject info, QString *err) {
    auto fail = [err](const QString &e) { if (err) *err = e; return false; };
    const QJsonObject before = optiInstalled(exeDir), had = before["files"].toObject();
    const bool first = before.isEmpty();
    qint64 need = 0;
    QHash<QString, QString> todo; // spelled as the game's folder has them
    for (auto it = plan.files.begin(); it != plan.files.end(); ++it) { todo.insert(asOnDisk(exeDir, it.key()), it.value()); need += QFileInfo(it.value()).size(); }
    const QStorageInfo to(exeDir);
    if (need > to.bytesAvailable() && (plan.files.isEmpty() || QStorageInfo(*plan.files.begin()).device() != to.device()))
        return fail(OptiScaler::tr("Not enough space in the game's disk."));
    const QString ini = asOnDisk(exeDir, "OptiScaler.ini");
    if (had.contains(ini) && before["source"] == info.value("source") && QFile::exists(exeDir + '/' + ini)) todo.remove(ini); // the user's settings
    else if (had.contains(ini)) { QFile::remove(exeDir + '/' + ini + ".previous"); QFile::rename(exeDir + '/' + ini, exeDir + '/' + ini + ".previous"); } // the other build's settings
    // Written before anything moves: whatever stops this half way, Remove knows what to undo.
    QJsonObject files = had;
    for (auto it = todo.begin(); it != todo.end(); ++it) {
        QJsonObject f = had[it.key()].toObject();
        f["size"] = QFileInfo(it.value()).size();
        if (!had.contains(it.key()) && QFile::exists(exeDir + '/' + it.key())) f["backup"] = true;
        files[it.key()] = f;
    }
    // an OptiScaler put there by hand under another name would load too
    const QString other = foreignOptiScaler(exeDir), otherRel = other.isEmpty() ? QString() : asOnDisk(exeDir, other);
    if (!otherRel.isEmpty() && !todo.contains(otherRel)) files[otherRel] = QJsonObject{{"backup", true}, {"size", -1}};
    info["files"] = files;
    if (!writeJson(exeDir + '/' + kOptiManifest, info)) return fail(OptiScaler::tr("Could not write to the game's folder."));

    QString broken;
    for (const QString &rel : files.keys()) {
        const QString path = exeDir + '/' + rel;
        if (files[rel].toObject()["backup"].toBool() && !had.contains(rel) && !QFile::exists(path + kBackup) && !QFile::rename(path, path + kBackup)) { broken = rel; break; }
    }
    if (broken.isEmpty()) for (auto it = todo.begin(); it != todo.end(); ++it) {
        const QString path = exeDir + '/' + it.key(), part = path + ".part";
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile::remove(part);
        QFile::setPermissions(it.value(), QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);
        if (!QFile::rename(it.value(), part) || (QFile::exists(path) && !QFile::remove(path)) || !QFile::rename(part, path)) { QFile::remove(part); broken = it.key(); break; }
    }
    if (!broken.isEmpty()) {
        if (first) removeOptiScaler(exeDir, nullptr);
        return fail(OptiScaler::tr("Could not write %1 in the game's folder. Is the game open?").arg(broken));
    }
    // what the version before had and this one has not
    QJsonObject gone;
    for (const QString &rel : had.keys()) if (!todo.contains(rel) && rel != ini) {
        const QJsonObject f = had[rel].toObject();
        if (f["size"].toInteger() < 0) continue; // the one kept aside
        QFile::remove(exeDir + '/' + rel);
        if (f["backup"].toBool()) QFile::rename(exeDir + '/' + rel + kBackup, exeDir + '/' + rel);
        gone[rel] = f; files.remove(rel);
    }
    dropEmptyFolders(exeDir, gone);
    info["files"] = files;
    if (!writeJson(exeDir + '/' + kOptiManifest, info)) return fail(OptiScaler::tr("Could not write to the game's folder."));
    return true;
}

bool removeOptiScaler(const QString &exeDir, QString *err) {
    const QJsonObject files = optiInstalled(exeDir)["files"].toObject();
    bool ok = true;
    for (const QString &rel : files.keys()) {
        if (!safePath(rel)) continue;
        const QJsonObject f = files[rel].toObject();
        const QString path = exeDir + '/' + rel;
        const QFileInfo now(path);
        // another size: an update of the game put its own file back. The .ini is the user's changes to ours.
        const bool backup = f["backup"].toBool() && QFile::exists(path + kBackup), untouched = f["backup"].toBool() && !backup;
        if (now.exists() && !untouched && (now.size() == f["size"].toInteger() || rel.endsWith(".ini", Qt::CaseInsensitive))) ok &= QFile::remove(path);
        if (backup && !QFile::exists(path)) ok &= QFile::rename(path + kBackup, path);
    }
    if (ok) {
        QFile::remove(exeDir + "/OptiScaler.log"); QFile::remove(exeDir + "/OptiScaler.ini.previous");
        dropEmptyFolders(exeDir, files);
        ok = QFile::remove(exeDir + '/' + kOptiManifest);
    }
    if (!ok && err) *err = OptiScaler::tr("Could not remove every file. Is the game open?");
    return ok;
}

void pickKernelSet(const QString &exeDir, const QStringList &added, const QStringList &dropped) {
    QFile f(exeDir + '/' + asOnDisk(exeDir, "OptiScaler.ini"));
    if (!f.open(QIODevice::ReadOnly)) return;
    QByteArray ini = f.readAll(); f.close();
    static const QRegularExpression line("^KernelSet[ \\t]*=[ \\t]*([^\\r\\n]*)", QRegularExpression::MultilineOption);
    const auto m = line.match(QString::fromLatin1(ini)); // one byte a character: the positions are the file's
    const QString now = m.captured(1).trimmed();
    if (!m.hasMatch() || (!now.isEmpty() && now != "auto" && !dropped.contains(now)) || (added.isEmpty() && !dropped.contains(now))) return;
    ini.replace(m.capturedStart(), m.capturedLength(), "KernelSet=" + added.value(0, "auto").toUtf8());
    QSaveFile out(f.fileName());
    if (out.open(QIODevice::WriteOnly) && out.write(ini) == ini.size()) out.commit();
}

// Some zips made on Windows give folders no permission to enter them: their files would be missed, and the folders never deleted.
static void openFolders(const QString &dir) {
    QFile::setPermissions(dir, QFile::permissions(dir) | QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    for (const QString &d : QDir(dir).entryList(QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot | QDir::NoSymLinks)) openFolders(dir + '/' + d);
}

bool unpackZip(const QString &zip, const QString &dir, const QStringList &members) {
    QDir().mkpath(dir);
    auto run = [](const QString &program, const QStringList &args, int fine) {
        QProcess p;
        p.setStandardOutputFile(QProcess::nullDevice()); p.setStandardErrorFile(QProcess::nullDevice());
        p.start(program, args);
        return p.waitForStarted(3000) && p.waitForFinished(-1) && p.exitStatus() == QProcess::NormalExit && p.exitCode() <= fine;
    };
    // unzip says 1 for a zip with '\' in its paths, which it unpacks all the same
    auto unpack = [&](const QString &program, const QStringList &args, int fine) { const bool ok = run(program, args, fine); openFolders(dir); return ok; };
    return unpack("unzip", QStringList{"-oq", zip} + members + QStringList{"-d", dir}, 1) || unpack("bsdtar", QStringList{"-xf", zip, "-C", dir} + members, 0);
}

QList<OptiFile> OptiRequest::downloads() const {
    QList<OptiFile> all{release.main};
    auto add = [&](const OptiFile &f) { if (f.ok() && std::none_of(all.begin(), all.end(), [&](const OptiFile &g) { return g.sha256 == f.sha256; })) all << f; };
    for (const OptiRuntime &r : optiRuntimes()) if (release.source != "unlocked" && runtime == r.id && appDllSha256() != r.dllSha256) add(r.zip);
    for (const OptiPack &p : packs) { add(p.file); if (p.base) add(optiKernelBase()); }
    return all;
}

OptiScaler *OptiScaler::instance() {
    static QPointer<OptiScaler> one;
    if (!one) one = new OptiScaler(QCoreApplication::instance());
    return one;
}

QString OptiScaler::downloadDir() { return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/optiscaler"; }
// the hash in the name: a new nightly has the old one's name for some of its files
static QString downloadPath(const OptiFile &f) { return OptiScaler::downloadDir() + '/' + f.sha256.left(16) + '-' + QFileInfo(f.name).fileName(); }
bool OptiScaler::downloaded(const OptiFile &f) { return QFileInfo(downloadPath(f)).size() == f.size; }

qint64 OptiScaler::downloadedBytes() {
    qint64 n = 0;
    for (const QFileInfo &f : QDir(downloadDir()).entryInfoList(QDir::Files)) n += f.size();
    return n;
}

void OptiScaler::clearDownloads() {
    if (busy()) return;
    QDir(downloadDir()).removeRecursively();
    emit changed();
}

QHash<QString, QString> OptiScaler::installs() {
    QHash<QString, QString> all;
    const QJsonObject o = readJson(installsFile());
    for (const QString &game : o.keys()) // the folder may be gone, or emptied by hand
        if (QFile::exists(o[game].toString() + '/' + kOptiManifest)) all.insert(game, o[game].toString());
    return all;
}

void OptiScaler::set(Stage s, int percent, const QString &error) {
    if (m_stage == s && m_percent == percent && m_error == error) return;
    m_stage = s; m_percent = percent; m_error = error;
    emit changed();
}

void OptiScaler::fetch(const QString &source, const QString &channel, bool again, const std::function<void(OptiRelease)> &done) {
    const QString key = source + '/' + channel;
    if (!again && m_releases.contains(key)) { done(m_releases[key]); return; }
    auto *net = new QNetworkAccessManager(this);
    QNetworkReply *r = get(net, optiReleaseApi(source, channel));
    connect(r, &QNetworkReply::finished, this, [this, net, r, source, channel, done] {
        const QByteArray body = r->readAll();
        OptiRelease rel;
        if (r->error() != QNetworkReply::NoError) {
            rel.source = source; rel.channel = channel;
            rel.error = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 403 ? tr("GitHub refused the request: too many in the last hour. Try again later.") : r->errorString();
        } else rel = parseOptiRelease(body, source, channel);
        auto finish = [this, net, done](const OptiRelease &rel) {
            net->deleteLater();
            if (rel.ok) remember(rel);
            done(rel);
        };
        if (!rel.ok || !rel.packList.ok()) { finish(rel); return; }
        QNetworkReply *p = get(net, rel.packList.url);
        connect(p, &QNetworkReply::finished, this, [p, rel, body, finish]() mutable {
            const QByteArray packs = p->readAll();
            if (QCryptographicHash::hash(packs, QCryptographicHash::Sha256).toHex() == rel.packList.sha256.toLatin1())
                addListedPacks(rel, packs, body);
            finish(rel);
        });
    });
}

void OptiScaler::install(const OptiRequest &r) {
    if (busy()) return;
    m_gameDir = r.gameDir;
    QDir().mkpath(downloadDir());
    for (const QFileInfo &d : QDir(downloadDir()).entryInfoList({"unpack-*"}, QDir::Dirs)) QDir(d.filePath()).removeRecursively(); // the app was closed half way
    QList<OptiFile> left;
    qint64 total = 0, size = 0;
    for (const OptiFile &f : r.downloads()) { size += f.size; if (!downloaded(f)) { left << f; total += f.size; } }
    // the downloads that are missing, and everything unpacked beside them (up to some 2.5 times as large)
    if (QStorageInfo(downloadDir()).bytesAvailable() < total + size * 5 / 2) {
        set(Stage::Failed, -1, tr("Not enough space for the download in %1.").arg(QDir::toNativeSeparators(downloadDir()))); return;
    }
    m_net = new QNetworkAccessManager(this);
    download(r, left, 0, total);
}

void OptiScaler::download(const OptiRequest &r, QList<OptiFile> left, qint64 got, qint64 total) {
    if (left.isEmpty()) { m_net->deleteLater(); m_net = nullptr; unpack(r); return; }
    const OptiFile f = left.takeFirst();
    set(Stage::Download, total ? int(got * 100 / total) : 0);
    downloadTo(m_net, QUrl(f.url), downloadPath(f), [this, f, got, total](int percent) { set(Stage::Download, int((got + f.size * percent / 100) * 100 / total)); },
               [this, r, left, got, total, f](bool ok, const QString &err) {
        if (!m_net) return; // cancelled
        if (ok && QFileInfo(downloadPath(f)).size() == f.size) { download(r, left, got + f.size, total); return; }
        if (ok) QFile::remove(downloadPath(f));
        m_net->deleteLater(); m_net = nullptr;
        set(Stage::Failed, -1, ok ? QCoreApplication::translate("NgxDll", "Checksum mismatch: the download was rejected.") : OptiScaler::tr("Could not download %1: %2").arg(f.name, err));
    });
}

void OptiScaler::cancel() {
    if (m_stage != Stage::Download) return;
    QNetworkAccessManager *net = m_net; m_net = nullptr;
    delete net;
    set(Stage::Idle);
}

void OptiScaler::unpack(const OptiRequest &r) {
    set(Stage::Unpack);
    QThreadPool::globalInstance()->start([this, r, files = r.downloads(), ours = appDllSha256()] {
        auto finish = [this](const QString &error) { QMetaObject::invokeMethod(this, [this, error] { set(error.isEmpty() ? Stage::Idle : Stage::Failed, -1, error); }, Qt::QueuedConnection); };
        for (const OptiFile &f : files) if (!sameSha256(downloadPath(f), f.sha256)) {
            QFile::remove(downloadPath(f)); // the next try gets it again
            finish(QCoreApplication::translate("NgxDll", "Checksum mismatch: the download was rejected.")); return;
        }
        QTemporaryDir tmp(downloadDir() + "/unpack-XXXXXX"); // not /tmp, often in memory: this can be 2 GB
        const QString noZip = tr("Could not unpack the download. Is there space on the disk, and unzip or bsdtar installed?");
        QHash<QString, QString> dirs; // a zip that serves two packs is unpacked once
        auto unpacked = [&](const OptiFile &f, const QStringList &members = {}) -> QString {
            if (dirs.contains(f.sha256)) return dirs[f.sha256];
            const QString dir = tmp.filePath(f.sha256.left(16));
            if (!tmp.isValid() || !unpackZip(downloadPath(f), dir, members)) return {};
            return dirs[f.sha256] = dir;
        };
        OptiPlan plan;
        QStringList ids; QHash<QString, qint64> base;
        for (const OptiPack &p : r.packs) ids << p.id;
        QString dir = unpacked(r.release.main);
        if (dir.isEmpty()) { finish(noZip); return; }
        planMain(plan, dir, r.release.source, r.proxy, ids);
        for (const OptiPack &p : r.packs) {
            if (!plan.error.isEmpty()) break;
            if (p.file.ok()) {
                if ((dir = unpacked(p.file)).isEmpty()) { finish(noZip); return; }
                planPack(plan, dir, p);
            }
            if (p.base) {
                const auto need = optiBaseFiles(plan, p);
                if (need.isEmpty()) plan.error = tr("%1 is not in its download.").arg(p.name);
                base.insert(need);
            }
        }
        if (plan.error.isEmpty() && !base.isEmpty()) {
            if ((dir = unpacked(optiKernelBase(), base.keys())).isEmpty()) { finish(noZip); return; }
            for (auto it = base.begin(); it != base.end(); ++it) {
                if (QFileInfo(dir + '/' + it.key()).size() != it.value()) { plan.error = tr("These kernels need files of another version, which the app does not know yet."); break; }
                plan.files.insert(it.key(), dir + '/' + it.key());
            }
        }
        for (const OptiRuntime &rt : optiRuntimes()) if (plan.error.isEmpty() && r.release.source != "unlocked" && r.runtime == rt.id) {
            const bool copy = ours == rt.dllSha256;
            dir = copy ? tmp.path() : unpacked(rt.zip);
            const QString dll = dir + "/nvngx_dlssnr.dll";
            if (dir.isEmpty() || (copy && !QFile::copy(appDll(), dll))) { finish(noZip); return; }
            if (!sameSha256(dll, rt.dllSha256)) plan.error = QCoreApplication::translate("NgxDll", "Checksum mismatch: the download was rejected.");
            plan.files.insert("nvngx_dlssnr.dll", dll);
        }
        if (!plan.error.isEmpty()) { finish(plan.error); return; }
        QMetaObject::invokeMethod(this, [this] { set(Stage::Install); }, Qt::QueuedConnection);
        QString err;
        const QJsonObject info{{"app", "dlss5-liveflow"}, {"source", r.release.source}, {"channel", r.release.channel}, {"tag", r.release.tag}, {"name", r.release.main.name}, {"sha256", r.release.main.sha256},
                               {"proxy", r.proxy}, {"packs", QJsonArray::fromStringList(ids)}, {"runtime", r.release.source == "unlocked" ? QString() : r.runtime}};
        const QJsonObject before = optiInstalled(r.exeDir);
        const QJsonArray had = before["source"] == r.release.source ? before["packs"].toArray() : QJsonArray();
        if (applyOptiScaler(r.exeDir, plan, info, &err)) {
            QStringList added, dropped;
            for (const OptiPack &p : r.release.packs) if (p.kernels && ids.contains(p.id) != had.contains(p.id)) (had.contains(p.id) ? dropped : added) << p.name;
            pickKernelSet(r.exeDir, added, dropped);
            noteInstall(r.gameDir, r.exeDir);
        }
        finish(err);
    });
}

bool OptiScaler::remove(const QString &gameDir, const QString &exeDir) {
    if (busy()) return false;
    QString err;
    m_gameDir = gameDir;
    const bool ok = removeOptiScaler(exeDir, &err);
    if (ok) noteInstall(gameDir, {});
    m_stage = ok ? Stage::Idle : Stage::Failed; m_percent = -1; m_error = err;
    emit changed();
    return ok;
}

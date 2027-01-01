#include "SteamLibrary.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSet>
#include <QtEndian>
#include <algorithm>

namespace {
struct Vdf {
    const QString &s; qsizetype i = 0;
    // '"' a string (in out), '{', '}' or 0 at the end
    char16_t next(QString &out) {
        for (; i < s.size(); i++) {
            const QChar c = s[i];
            if (c.isSpace()) continue;
            if (c == '/' && s.mid(i, 2) == "//") { while (i < s.size() && s[i] != '\n') i++; continue; }
            if (c == '{' || c == '}') { i++; return c.unicode(); }
            out.clear();
            if (c != '"') { while (i < s.size() && !s[i].isSpace() && s[i] != '{' && s[i] != '}') out += s[i++]; return '"'; }
            for (i++; i < s.size() && s[i] != '"'; i++) {
                if (s[i] == '\\' && i + 1 < s.size()) { i++; out += s[i] == 'n' ? QChar('\n') : s[i] == 't' ? QChar('\t') : s[i]; }
                else out += s[i];
            }
            i++;
            return '"';
        }
        return 0;
    }
    QJsonObject object(int depth) {
        QJsonObject o; QString key, value;
        while (next(key) == '"') {
            const char16_t t = next(value);
            if (t == '"') o[key.toLower()] = value;
            else if (t == '{' && depth < 32) o[key.toLower()] = object(depth + 1);
            else break;
        }
        return o;
    }
};

QJsonObject readVdf(const QString &path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? parseVdf(QString::fromUtf8(f.readAll())) : QJsonObject();
}

bool is64BitExe(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    const QByteArray dos = f.read(64);
    if (dos.size() < 64 || !dos.startsWith("MZ") || !f.seek(qFromLittleEndian<quint32>(dos.constData() + 0x3C))) return false;
    const QByteArray pe = f.read(6);
    return pe.size() == 6 && pe.startsWith(QByteArray("PE\0\0", 4)) && qFromLittleEndian<quint16>(pe.constData() + 4) == 0x8664;
}

bool containsAny(const QString &s, std::initializer_list<const char *> words) {
    return std::any_of(words.begin(), words.end(), [&](const char *w) { return s.contains(QLatin1String(w)); });
}
} // namespace

QJsonObject parseVdf(const QString &text) { Vdf v{text}; return v.object(0); }

QStringList defaultSteamRoots() {
    const QString h = QDir::homePath();
    return {h + "/.local/share/Steam", h + "/.steam/steam", h + "/.steam/root",
            h + "/.var/app/com.valvesoftware.Steam/.local/share/Steam", h + "/snap/steam/common/.local/share/Steam"};
}

QString steamBanner(const QString &root, const QString &appId) {
    const QString cache = root + "/appcache/librarycache/";
    // today's Steam: a folder per game, some files one folder further down; before it, all in one folder
    QHash<QString, QString> found;
    QDirIterator it(cache + appId, {"*.jpg", "*.png"}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) { const QString p = it.next(); found.insert(it.fileName().section('.', 0, 0), p); }
    for (const char *name : {"header", "library_header", "library_hero", "library_600x900", "library_capsule"}) {
        if (const QString p = found.value(name); !p.isEmpty()) return p;
        if (const QString p = cache + appId + '_' + name + ".jpg"; QFile::exists(p)) return p;
    }
    return {};
}

QList<SteamGame> findSteamGames(const QStringList &roots) {
    QList<SteamGame> games;
    QSet<QString> seenRoots, seenLibraries, seenGames;
    for (const QString &r : roots) {
        const QString root = QFileInfo(r).canonicalFilePath(); // ~/.steam/root is a link to the same Steam
        if (root.isEmpty() || seenRoots.contains(root)) continue;
        seenRoots << root;
        QStringList libraries{root};
        for (const char *list : {"/steamapps/libraryfolders.vdf", "/config/libraryfolders.vdf"}) {
            const QJsonObject folders = readVdf(root + list)["libraryfolders"].toObject();
            for (const QJsonValue &v : folders) // a path, or in an old file the path itself
                libraries << (v.isObject() ? v.toObject()["path"].toString() : v.toString());
        }
        for (const QString &l : libraries) {
            const QString library = l.startsWith('/') ? QFileInfo(l).canonicalFilePath() : QString();
            if (library.isEmpty() || seenLibraries.contains(library)) continue;
            seenLibraries << library;
            const QDir apps(library + "/steamapps");
            for (const QString &file : apps.entryList({"appmanifest_*.acf"}, QDir::Files)) {
                const QJsonObject m = readVdf(apps.filePath(file))["appstate"].toObject();
                SteamGame g;
                g.appId = m["appid"].toString(); g.name = m["name"].toString();
                const QString folder = m["installdir"].toString();
                g.dir = apps.filePath("common/" + folder);
                if (g.appId.isEmpty() || g.name.isEmpty() || folder.isEmpty() || !QFileInfo(g.dir).isDir() || seenGames.contains(g.appId)) continue;
                if (g.appId == "228980" || QFile::exists(g.dir + "/toolmanifest.vdf")) continue; // Steamworks' redistributables; a Proton or runtime
                seenGames << g.appId;
                if (const QImage full(steamBanner(root, g.appId)); !full.isNull()) {
                    const QSize size(460, 215); // the shape of Steam's own; a taller picture keeps its middle
                    const QImage s = full.scaled(size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
                    g.banner = s.copy((s.width() - size.width()) / 2, (s.height() - size.height()) / 2, size.width(), size.height());
                }
                games << g;
            }
        }
    }
    std::sort(games.begin(), games.end(), [](const SteamGame &a, const SteamGame &b) { return a.name.localeAwareCompare(b.name) < 0; });
    return games;
}

GameFolder inspectGame(const QString &gameDir) {
    GameFolder out;
    struct Found { GameExe exe; double score; };
    QList<Found> found;
    const QString top = QDir(gameDir).absolutePath();
    QList<std::pair<QString, int>> todo{{top, 0}};
    while (!todo.isEmpty()) {
        const auto [dir, depth] = todo.takeFirst();
        const QDir d(dir);
        if (depth < 6) for (const QString &sub : d.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks)) {
            const QString s = sub.toLower();
            if (containsAny(s, {"easyanticheat", "battleye"})) out.antiCheat = true;
            if (containsAny(s, {"redist", "easyanticheat", "battleye", "directx", "dotnet"}) || s == "optiscaler") continue;
            todo << std::pair{dir + '/' + sub, depth + 1};
        }
        const QStringList files = d.entryList(QDir::Files);
        bool upscaler = false;
        for (const QString &f : files) upscaler |= containsAny(f.toLower(), {"nvngx_dlss.dll", "sl.interposer.dll", "libxess.dll", "amd_fidelityfx"});
        Found best{{}, -1e9};
        for (const QString &f : files) {
            const QString n = f.toLower();
            if (!n.endsWith(".exe")) continue;
            if (containsAny(n, {"start_protected_game", "easyanticheat", "battleye", "beservice", "belauncher"})) { out.antiCheat = true; continue; }
            if (containsAny(n, {"unins", "crash", "setup", "redist", "install", "prereq", "cleanup", "touchup", "helper", "cefprocess", "subprocess", "report"}) ||
                !is64BitExe(dir + '/' + f)) continue;
            const QString where = dir.mid(top.size()).toLower() + '/';
            double score = qMin(30.0, double(QFileInfo(dir + '/' + f).size()) / 5e6) - depth;
            if (n.contains("-shipping")) score += 100;
            if (containsAny(where, {"/win64/", "/x64/", "/bin64/", "/win_x64/"})) score += 40;
            if (upscaler) score += 30;
            if (n.contains("launcher")) score -= 60;
            if (where.startsWith("/engine/") || containsAny(where, {"/tools/", "/editor/"})) score -= 60;
            if (score > best.score) best = {{dir, f}, score};
        }
        if (!best.exe.exe.isEmpty()) found << best;
    }
    std::stable_sort(found.begin(), found.end(), [](const Found &a, const Found &b) { return a.score > b.score; });
    for (const Found &f : found) out.exes << f.exe;
    return out;
}

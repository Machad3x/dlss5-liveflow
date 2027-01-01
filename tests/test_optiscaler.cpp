#include <QtTest>
#include "OptiPanel.h"
#include "OptiScaler.h"
#include "SteamLibrary.h"
#include "Style.h"
#include <QComboBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>

static void put(const QString &path, const QByteArray &data) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(data);
}
static QByteArray get(const QString &path) { QFile f(path); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("(none)"); }
static QByteArray exe(bool x64 = true, int size = 4096) {
    QByteArray b(size, 0); b.replace(0, 2, "MZ"); b[0x3C] = 0x40; b.replace(0x40, 4, QByteArray("PE\0\0", 4));
    b[0x44] = char(x64 ? 0x64 : 0x4C); b[0x45] = char(x64 ? 0x86 : 0x01);
    return b;
}
static QJsonObject asset(const QString &name) {
    return {{"name", name}, {"size", 1000}, {"browser_download_url", "https://example.invalid/" + name}, {"digest", "sha256:" + QString(64, 'a')}};
}
static QByteArray release(const QStringList &files) {
    QJsonArray a; for (const QString &f : files) a << asset(f);
    return QJsonDocument(QJsonObject{{"tag_name", "v1"}, {"published_at", "2026-12-20T10:00:00Z"}, {"assets", a}}).toJson();
}
// every file under dir with its content
static QMap<QString, QByteArray> tree(const QString &dir) {
    QMap<QString, QByteArray> m;
    QDirIterator it(dir, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) { const QString p = it.next(); m[p.mid(dir.size() + 1)] = get(p); }
    return m;
}

class TestOptiScaler : public QObject {
    Q_OBJECT
    // a plan from an unpacked F5 release made up in a new folder
    OptiPlan f5(const QTemporaryDir &d, const QByteArray &version, const QString &proxy = "dxgi.dll", bool extra = false) {
        const QString u = d.filePath("unpacked"); QDir(u).removeRecursively();
        put(u + "/OptiScaler.dll", "dll " + version); put(u + "/OptiScaler.ini", "ini " + version); put(u + "/nvngx.dll_dlssnr.dll", "fwd");
        put(u + "/OptiScaler\\plugins\\f5low.dll", "plugin " + version); // as the nightly's zip comes out of bsdtar
        if (extra) put(u + "/OptiScaler/old/gone.dll", "x");
        put(u + "/LICENSE", "gpl"); put(u + "/docs/a.md", "doc"); put(u + "/setup_linux.sh", "sh");
        OptiPlan p; planMain(p, u, "f5", proxy, {});
        return p;
    }
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); QFile::remove(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/optiscaler.json"); }
    void vdf() {
        const QJsonObject o = parseVdf("// c\n\"AppState\"\n{\n\t\"appid\"\t\t\"10\"\n\t\"Name\" \"A \\\"B\\\" \\\\ C\"\n\t\"x\" { \"y\" \"1\" }\n}\n");
        QCOMPARE(o["appstate"]["appid"].toString(), QString("10"));
        QCOMPARE(o["appstate"]["name"].toString(), QString("A \"B\" \\ C"));
        QCOMPARE(o["appstate"]["x"]["y"].toString(), QString("1"));
        parseVdf("\"a\" {{{ \""); // broken: no crash
    }
    void steamLibrary() {
        QTemporaryDir d; const QString root = d.filePath("Steam"), second = d.filePath("disk two");
        put(root + "/steamapps/libraryfolders.vdf", "\"libraryfolders\" { \"0\" { \"path\" \"" + root.toUtf8() + "\" } \"1\" { \"path\" \"" + second.toUtf8() + "\" } }");
        auto game = [](const QString &lib, const QByteArray &id, const QByteArray &name, const QByteArray &folder, bool there = true) {
            put(lib + "/steamapps/appmanifest_" + id + ".acf", "\"AppState\" { \"appid\" \"" + id + "\" \"name\" \"" + name + "\" \"installdir\" \"" + folder + "\" }");
            if (there) QDir().mkpath(lib + "/steamapps/common/" + folder);
        };
        game(root, "20", "Zeta", "Zeta"); game(second, "10", "Alpha", "Alpha"); game(root, "30", "Not there", "gone", false);
        game(root, "228980", "Steamworks Common Redistributables", "Steamworks Shared");
        game(root, "40", "Proton 10", "Proton 10"); put(root + "/steamapps/common/Proton 10/toolmanifest.vdf", "");
        QImage img(920, 430, QImage::Format_RGB32); img.fill(Qt::red);
        const QString cache = root + "/appcache/librarycache/";
        QDir().mkpath(cache + "10/abc"); QVERIFY(img.save(cache + "10/abc/header.jpg")); // today's layout
        QVERIFY(img.save(cache + "20_header.jpg"));                                       // the older one
        QFile::link(root, d.filePath("link"));
        const QList<SteamGame> g = findSteamGames({root, d.filePath("link"), d.filePath("none")});
        QCOMPARE(g.size(), 2);
        QCOMPARE(g[0].name, QString("Alpha")); QCOMPARE(g[0].dir, second + "/steamapps/common/Alpha"); QCOMPARE(g[0].banner.size(), QSize(460, 215));
        QCOMPARE(g[1].appId, QString("20")); QVERIFY(!g[1].banner.isNull());
    }
    void gameProgram() {
        QTemporaryDir d; const QString g = d.path();
        put(g + "/Game.exe", exe()); put(g + "/Game/Binaries/Win64/Game-Win64-Shipping.exe", exe()); put(g + "/Engine/Binaries/Win64/CrashReportClient.exe", exe());
        put(g + "/Old/old32.exe", exe(false)); put(g + "/_CommonRedist/vc.exe", exe()); put(g + "/unins000.exe", exe());
        GameFolder f = inspectGame(g);
        QCOMPARE(f.exes.size(), 2); QVERIFY(!f.antiCheat);
        QCOMPARE(f.exes[0].dir, g + "/Game/Binaries/Win64"); QCOMPARE(f.exes[1].exe, QString("Game.exe"));
        put(g + "/EasyAntiCheat/EasyAntiCheat_Setup.exe", exe());
        QVERIFY(inspectGame(g).antiCheat);
        QTemporaryDir native; put(native.filePath("game.x86_64"), "ELF");
        QVERIFY(inspectGame(native.path()).exes.isEmpty());
    }
    void releases() {
        OptiRelease s = parseOptiRelease(release({"Optional-INT8-Kernels.zip", "Optional-Model-Weights.zip", "Optional-Vendor-Neutral-DLSS5-Forwarder.zip", "OptiScaler-F5-Setup.exe", "v0.1.43-Optiscaler-F5.zip"}), "f5", "stable");
        QVERIFY(s.ok); QCOMPARE(s.main.name, QString("v0.1.43-Optiscaler-F5.zip"));
        QStringList ids; for (const OptiPack &p : s.packs) if (p.fits(30)) ids << p.id;
        QCOMPARE(ids, QStringList("weights")); // no kernel set: Proton cannot run them
        const QByteArray nightly = release({"Optional-Kernels-INT8-RTX30.zip", "Optional-Packs.json", "OptiScaler-DLSSNR-F5-v0.1.43-nightly-20261231-with-dlss-fg.zip"});
        OptiRelease n = parseOptiRelease(nightly, "f5", "nightly");
        QVERIFY(n.ok && n.packList.ok());
        addListedPacks(n, R"j({"packs":[{"id":"int8-rtx30","kind":"kernels","name":"INT8 (RTX 30+)","series":[30,40,50],"zip":"Optional-Kernels-INT8-RTX30.zip","nvfp4":[["a",1,"0"]]},
            {"id":"int8-rtx20","kind":"kernels","name":"INT8 (RTX 20)","series":[20],"zip":"not-there.zip","nvfp4":[]},{"id":"bad","kind":"kernels","name":"../x","series":[],"zip":null,"nvfp4":[]}]})j", nightly);
        ids.clear(); for (const OptiPack &p : n.packs) ids << p.id;
        QCOMPARE(ids, QStringList({"fp8-rtx30", "nvfp4", "int8-rtx30"}));
        QVERIFY(n.packs.last().base && n.packs.last().file.ok());
        OptiRelease u = parseOptiRelease(release({"dlss-unlocked-core-NR-v0.10.19.zip", "dlss-unlocked-setup-NR-v0.10.19.exe", "dlss-unlocked-standalone-NR-v0.10.19.zip"}), "unlocked", "stable");
        QVERIFY(u.ok); QCOMPARE(u.main.name, QString("dlss-unlocked-standalone-NR-v0.10.19.zip"));
        QVERIFY(!parseOptiRelease("{\"message\":\"no\"}", "f5", "stable").ok);
        QVERIFY(!parseOptiRelease(release({}), "f5", "stable").ok);
        for (const OptiRuntime &rt : optiRuntimes()) { QVERIFY(rt.zip.ok()); QCOMPARE(QByteArray(rt.dllSha256).size(), 64); }
        QVERIFY(optiKernelBase().ok());
    }
    void unlockedPlan() {
        QTemporaryDir d; const QString u = d.path(), sm = "OptiScaler/dlssg_sm86/dlssg_sm86/";
        for (const QString &f : {QString("dxgi.dll"), QString("OptiScaler.ini"), QString("nvngx_dlssnr.dll"), QString("install.sh"), sm + "sr/a.dll", sm + "backend/b.dll", QString("REPatch/dinput8.dll"), QString("Licenses/x.txt")}) put(u + '/' + f, "x");
        OptiPlan p; planMain(p, u, "unlocked", "winmm.dll", {});
        QCOMPARE(QSet<QString>(p.files.keyBegin(), p.files.keyEnd()), QSet<QString>({"winmm.dll", "OptiScaler.ini", "nvngx_dlssnr.dll", sm + "backend/b.dll", "OptiScaler/Licenses/x.txt"}));
        OptiPlan all; planMain(all, u, "unlocked", "dxgi.dll", {"repatch", "sr-rr"});
        QVERIFY(all.files.contains("dinput8.dll") && all.files.contains(sm + "sr/a.dll"));
        OptiPlan wrong; planMain(wrong, u, "f5", "dxgi.dll", {});
        QVERIFY(!wrong.error.isEmpty());
        QCOMPARE(optiLaunchOptions("winmm.dll", true), QString("WINEDLLOVERRIDES=\"winmm,dinput8=n,b\" PROTON_ENABLE_NVAPI=1 %command%"));
    }
    void kernelSet() {
        QTemporaryDir d; const QString set = "/OptiScaler/nr_kernels/INT8 (RTX 30+)/";
        put(d.path() + set + "set.txt", "format=2\nfile.1=int8/a.cubin|12|AA\nfile.2=int8/b.bin|34|BB|w=1\nfile.3=../../evil|1|CC\nfileb.1=modelB/c|5|DD\n");
        put(d.path() + "/OptiScaler/nr_kernels/INT8 (RTX 20)/set.txt", "x");
        const OptiPack p{"int8-rtx30", "INT8 (RTX 30+)", {}, {30}, true, true};
        OptiPlan plan; planPack(plan, d.path(), p);
        QCOMPARE(plan.files.size(), 1); // the other card's set stays out
        const auto need = optiBaseFiles(plan, p);
        QCOMPARE(need.size(), 2); QCOMPARE(need["OptiScaler/nvfp4/int8/b.bin"], 34);
    }
    void installUpdateRemove() {
        QTemporaryDir d; const QString g = d.filePath("game"); QString err;
        put(g + "/Game.exe", exe()); put(g + "/DXGI.dll", "the game's own"); put(g + "/OptiScaler/mine.txt", "keep");
        const auto original = tree(g);
        const QJsonObject info{{"source", "f5"}, {"proxy", "dxgi.dll"}};
        QVERIFY2(applyOptiScaler(g, f5(d, "1", "dxgi.dll", true), info, &err), qPrintable(err));
        QCOMPARE(get(g + "/DXGI.dll"), QByteArray("dll 1")); QVERIFY(!QFile::exists(g + "/dxgi.dll")); // one of them, as Windows sees it
        QCOMPARE(get(g + "/OptiScaler/plugins/f5low.dll"), QByteArray("plugin 1"));
        QVERIFY(QFile::exists(g + "/OptiScaler/Licenses/LICENSE")); QVERIFY(!QFile::exists(g + "/docs")); QVERIFY(!QFile::exists(g + "/setup_linux.sh"));
        // an update keeps the settings and drops what the new one has not
        put(g + "/OptiScaler.ini", "changed by the user");
        QVERIFY(applyOptiScaler(g, f5(d, "2"), info, &err));
        QCOMPARE(get(g + "/OptiScaler.ini"), QByteArray("changed by the user")); QCOMPARE(get(g + "/DXGI.dll"), QByteArray("dll 2"));
        QVERIFY(!QFile::exists(g + "/OptiScaler/old"));
        // another name: the game's own file is back at once
        QVERIFY(applyOptiScaler(g, f5(d, "2", "winmm.dll"), info, &err));
        QCOMPARE(get(g + "/DXGI.dll"), QByteArray("the game's own")); QCOMPARE(get(g + "/winmm.dll"), QByteArray("dll 2"));
        // the other build brings its own settings; the ones before stay beside it
        QVERIFY(applyOptiScaler(g, f5(d, "3"), {{"source", "unlocked"}, {"proxy", "dxgi.dll"}}, &err));
        QCOMPARE(get(g + "/OptiScaler.ini"), QByteArray("ini 3")); QCOMPARE(get(g + "/OptiScaler.ini.previous"), QByteArray("changed by the user"));
        QVERIFY2(removeOptiScaler(g, &err), qPrintable(err));
        QCOMPARE(tree(g), original);
    }
    void kernelSetPicked() {
        QTemporaryDir d; const QString g = d.path(), ini = g + "/OptiScaler.ini";
        put(ini, "[DlssNr]\r\n; KernelSet: a folder\r\nKernelSet=auto\r\nOther=1\r\n");
        auto now = [&] { return get(ini).split('\n')[2].trimmed(); };
        pickKernelSet(g, {}, {}); QCOMPARE(now(), QByteArray("KernelSet=auto"));
        pickKernelSet(g, {"INT8 (RTX 30+)"}, {});
        QCOMPARE(get(ini), QByteArray("[DlssNr]\r\n; KernelSet: a folder\r\nKernelSet=INT8 (RTX 30+)\r\nOther=1\r\n"));
        pickKernelSet(g, {"FP8 (RTX 30+)"}, {}); QCOMPARE(now(), QByteArray("KernelSet=INT8 (RTX 30+)")); // the user's pick
        pickKernelSet(g, {}, {"INT8 (RTX 30+)"}); QCOMPARE(now(), QByteArray("KernelSet=auto"));
    }
    void gameUpdateAndByHand() {
        QTemporaryDir d; const QString g = d.filePath("game"); QString err;
        put(g + "/version.dll", QByteArray(2 << 20, 'x') + "OptiScaler.ini"); put(g + "/OptiScaler.ini", "by hand");
        QCOMPARE(foreignOptiScaler(g), QString("version.dll"));
        const auto original = tree(g);
        QVERIFY(applyOptiScaler(g, f5(d, "1"), {{"source", "f5"}}, &err));
        QVERIFY(!QFile::exists(g + "/version.dll")); QCOMPARE(foreignOptiScaler(g), QString()); // two at once would both load
        QCOMPARE(get(g + "/OptiScaler.ini"), QByteArray("ini 1"));
        QVERIFY(removeOptiScaler(g, &err)); QCOMPARE(tree(g), original);
        // Steam put the game's file over ours
        QVERIFY(applyOptiScaler(g, f5(d, "1"), {{"source", "f5"}}, &err));
        put(g + "/dxgi.dll", "a new one of the game's");
        QVERIFY(removeOptiScaler(g, &err)); QCOMPARE(get(g + "/dxgi.dll"), QByteArray("a new one of the game's"));
    }
    void failureGoesBack() {
        QTemporaryDir d; const QString g = d.filePath("game"); QString err;
        put(g + "/dxgi.dll", "the game's own"); put(g + "/OptiScaler", "a file where the folder should be");
        const auto original = tree(g);
        QVERIFY(!applyOptiScaler(g, f5(d, "1"), {{"source", "f5"}}, &err)); QVERIFY(!err.isEmpty());
        QCOMPARE(tree(g), original);
        put(g + "/" + kOptiManifest, R"({"files":{"../../victim":{"size":1}}})"); put(d.filePath("victim"), "v"); // a manifest is not trusted
        removeOptiScaler(g, &err); QVERIFY(QFile::exists(d.filePath("victim")));
    }
    void zipWithClosedFolders() { // the F5 nightly has folders without the permission to enter them (drw-r--r--)
        QTemporaryDir d; put(d.filePath("z.zip"), QByteArray::fromBase64("UEsDBBQAAAAAAAAAIQAAAAAAAAAAAAAAAAACAAAAYS9QSwMEFAAAAAAAAAAhAAAAAAAAAAAAAAAAAAQAAABhL2IvUEsDBBQAAAAAAAAAIQDxZ1daBwAAAAcAAAALAAAAYS9iL3NldC50eHRrZXJuZWxzUEsBAhQDFAAAAAAAAAAhAAAAAAAAAAAAAAAAAAIAAAAAAAAAAAAQAKRBAAAAAGEvUEsBAhQDFAAAAAAAAAAhAAAAAAAAAAAAAAAAAAQAAAAAAAAAAAAQAKRBIAAAAGEvYi9QSwECFAMUAAAAAAAAACEA8WdXWgcAAAAHAAAACwAAAAAAAAAAAAAApIFCAAAAYS9iL3NldC50eHRQSwUGAAAAAAMAAwCbAAAAcgAAAAAA"));
        QVERIFY(unpackZip(d.filePath("z.zip"), d.filePath("out")));
        for (const char *f : {"out/a", "out/a/b"}) QVERIFY(QFile::permissions(d.filePath(f)).testFlags(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner)); // not isReadable(): CI is root
        QCOMPARE(get(d.filePath("out/a/b/set.txt")), QByteArray("kernels"));
    }
    void panel() {
        QTemporaryDir d; const QString g = d.filePath("Big Game"); put(g + "/bin/x64/Game.exe", exe());
        OptiScaler::instance()->remember(parseOptiRelease(release({"Optional-Model-Weights.zip", "v1-Optiscaler-F5.zip"}), "f5", "stable"));
        OptiScaler::instance()->remember(parseOptiRelease(release({"dlss-unlocked-standalone-v1.zip"}), "unlocked", "stable"));
        OptiPanel p; p.setStyleSheet(appStyleSheet()); // its font too: the width below depends on it
        p.setGames({{"10", "Alpha", d.filePath("none"), {}}, {"20", "Big Game", g, {}}}); p.resize(900, 900); p.show();
        auto cards = [&] { QList<GameCard *> c; for (auto *b : p.findChildren<QAbstractButton *>()) if (auto *k = dynamic_cast<GameCard *>(b); k && k->isVisible()) c << k; return c; };
        QCOMPARE(cards().size(), 2);
        p.findChild<QLineEdit *>("optiSearch")->setText("big");
        QCOMPARE(cards().size(), 1);
        cards()[0]->click();
        auto *dir = p.findChild<QComboBox *>("optiExeDir");
        QTRY_COMPARE(dir->count(), 1);
        QCOMPARE(dir->currentData().toString(), g + "/bin/x64");
        QVERIFY(p.findChild<QComboBox *>("optiRuntime")->isVisible());
        QCOMPARE(p.findChild<QLabel *>("optiState")->text(), QString("Without OptiScaler")); QVERIFY(!p.findChild<QPushButton *>("optiRemove")->isVisible());
        QVERIFY(p.findChild<QPushButton *>("optiInstall")->isEnabled()); QVERIFY(p.findChild<QWidget *>("optiPack_weights"));
        QVERIFY2(p.minimumSizeHint().width() <= 820 - 320 - 96, qPrintable(QString::number(p.minimumSizeHint().width()))); // the narrowest window, without its sidebar and margins
        p.setCard(50); // no kernel set is offered, whatever the card: Proton cannot run them
        auto pack = [&](const char *id) { for (auto *b : p.findChildren<QAbstractButton *>(QString("optiPack_") + id)) if (b->isVisible()) return b; return static_cast<QAbstractButton *>(nullptr); };
        QTRY_VERIFY(pack("weights")); QVERIFY(!pack("nvfp4") && !pack("fp8-rtx30"));
        QVERIFY2(p.minimumSizeHint().width() <= 820 - 320 - 96, qPrintable(QString::number(p.minimumSizeHint().width())));
        p.findChild<QAbstractButton *>("optiUnlocked")->click();
        QVERIFY(!p.findChild<QComboBox *>("optiRuntime")->isVisible()); // it brings the DLL
        p.findChild<QPushButton *>("optiBack")->click();
        QCOMPARE(cards().size(), 1);
    }
};
QTEST_MAIN(TestOptiScaler)
#include "test_optiscaler.moc"

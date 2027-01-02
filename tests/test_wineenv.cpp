#include <QtTest>
#include "WineEnv.h"
#include "LiveFlow.h"

class TestWineEnv : public QObject {
    Q_OBJECT
    static void exe(const QString &p) {
        QDir().mkpath(QFileInfo(p).absolutePath());
        QFile f(p); QVERIFY(f.open(QIODevice::WriteOnly)); f.close();
        f.setPermissions(QFileDevice::ReadOwner | QFileDevice::ExeOwner);
    }
private slots:
    void crashDialogSetting() {
        QTemporaryDir d;
        QVERIFY(!crashDialogOff(d.path()));
        QFile f(d.filePath("user.reg")); QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("[Software\\\\Wine\\\\WineDbg] 1796832629\n#time=1dd87f7cf3b4416\n\"ShowCrashDialog\"=dword:00000000\n"); f.close();
        QVERIFY(crashDialogOff(d.path()));
    }
    void workerInBuildTree() {
        QCOMPARE(workerExePath(), QFileInfo(QCoreApplication::applicationDirPath() + "/worker/nvngx.dll.exe").canonicalFilePath());
        QVERIFY(!workerExePath().isEmpty());
    }
    void srRuntimeFromProton() {
        QTemporaryDir d;
        const QString files = d.filePath("Proton/files");
        exe(files + "/bin/wine");
        for (const char *f : {"nvapi/x86_64-windows/nvapi64.dll", "dxvk/x86_64-windows/d3d11.dll", "dxvk/x86_64-windows/dxgi.dll",
                              "vkd3d-proton/x86_64-windows/d3d12.dll", "vkd3d-proton/x86_64-windows/d3d12core.dll"})
            exe(files + "/lib/wine/" + f);
        const QString prefix = d.filePath("prefix"); QDir().mkpath(prefix + "/drive_c/windows/system32");
        QString err;
        QVERIFY2(prepareSrRuntime({files + "/bin/wine", "Proton"}, prefix, &err), qPrintable(err));
        for (const char *f : {"nvapi64", "d3d11", "dxgi", "d3d12", "d3d12core"})
            QVERIFY(QFile::exists(prefix + "/drive_c/windows/system32/" + f + ".dll"));
        QVERIFY(!prepareSrRuntime({"/usr/bin/wine", "wine"}, prefix, &err)); // the system wine has no DXVK-NVAPI
        QVERIFY(!err.isEmpty());
    }
    void runtimeFollowsTheDriver() { // same size, other content: still another version
        QTemporaryDir d;
        auto put = [&](const QString &p, const QByteArray &b) { QDir().mkpath(QFileInfo(d.filePath(p)).absolutePath()); QFile f(d.filePath(p)); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(b); };
        auto get = [&](const QString &p) { QFile f(d.filePath(p)); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray(); };
        const QString sys = "prefix/drive_c/windows/system32/";
        put("nv/nvngx.dll", "driver 2"); put("nv/_nvngx.dll", "core 2"); put(sys + "nvngx.dll", "driver 1"); // _nvngx.dll missing
        QString err;
        QVERIFY2(refreshNgxRuntime(d.filePath("prefix"), d.filePath("nv"), &err), qPrintable(err));
        QCOMPARE(get(sys + "nvngx.dll"), QByteArray("driver 2")); QCOMPARE(get(sys + "_nvngx.dll"), QByteArray("core 2"));
        QVERIFY(!refreshNgxRuntime(d.filePath("prefix"), d.filePath("gone"), &err)); // no driver files: what is there stays
        QCOMPARE(get(sys + "nvngx.dll"), QByteArray("driver 2"));
    }
    void nvidiaFilesPerDistribution() {
        QTemporaryDir d;
        const QString lib = d.filePath("lib/nvidia/wine"), lib64 = d.filePath("lib64/nvidia/wine");
        QCOMPARE(nvidiaWineDir({lib, lib64}), lib); // none installed (NVK): the first, which prepareWinePrefix() skips
        exe(lib64 + "/_nvngx.dll");
        QCOMPARE(nvidiaWineDir({lib, lib64}), lib64); // Fedora
        exe(lib + "/_nvngx.dll");
        QCOMPARE(nvidiaWineDir({lib, lib64}), lib);
    }
    void sameNameInTwoPlaces() {
        QTemporaryDir d;
        exe(d.filePath("a/Proton 10/files/bin/wine")); exe(d.filePath("b/Proton 10/files/bin/wine"));
        QVERIFY(QFile::link(d.filePath("a"), d.filePath("link"))); // the same Steam by another path
        QList<WineInfo> w = findWines({d.filePath("a"), d.filePath("link"), d.filePath("b")});
        w.removeIf([&](const WineInfo &i) { return !i.wineBin.startsWith(d.path()); }); // not the system's
        QCOMPARE(w.size(), 2);
        QCOMPARE(w[0].label, QString("Proton 10")); QVERIFY(w[1].label.startsWith("Proton 10 (")); QVERIFY(w[1].wineBin.contains("/b/"));
    }
    void runners() {
        const QList<WineInfo> wines{{"/a/wine", "A"}, {"/b/wine", "B"}}, all = findRunners(wines, true);
        QCOMPARE(findRunners(wines, false).size(), 2);
        QCOMPARE(all.size(), 3);
        QVERIFY(all[2].native() && !all[0].native());
        QCOMPARE(chooseRunner(all, "", false).wineBin, QString("/a/wine")); // never the experimental one unasked
        QCOMPARE(chooseRunner(all, "/b/wine", true).wineBin, QString("/b/wine"));
        QVERIFY(chooseRunner(all, kNativeRunner, false).native());
        QCOMPARE(chooseRunner(all, kNativeRunner, true).wineBin, QString("/a/wine")); // asked for a Wine
        QVERIFY(chooseRunner(findRunners({}, true), "", false).native()); // no Wine at all
        QVERIFY(chooseRunner(findRunners({}, true), "", true).wineBin.isEmpty());
    }
    void orderWines() {
        QTemporaryDir d;
        exe(d.filePath("compat/GE-Proton10/files/bin/wine"));
        exe(d.filePath("compat/Proton-CachyOS Latest/files/bin/wine"));
        const QList<WineInfo> w = findWines({d.filePath("compat")});
        QVERIFY(w.size() >= 2);
        QVERIFY(w[0].wineBin.contains("Proton-CachyOS"));
        QVERIFY(w[1].wineBin.contains("GE-Proton10"));
    }
    void archMap() {
        QCOMPARE(archFromComputeCap("8.6"), 0x170u);
        QCOMPARE(archFromComputeCap("8.9"), 0x190u);
        QCOMPARE(archFromComputeCap("12.0"), 0x1B0u);
        QCOMPARE(archFromComputeCap("7.5"), 0x160u);
        QCOMPARE(archFromComputeCap("6.1"), 0u);
    }
    void archFromNvk() {
        QCOMPARE(archFromNvkName("NVIDIA GeForce RTX 3080 Ti (NVK GA102)"), 0x170u);
        QCOMPARE(archFromNvkName("NVIDIA GeForce RTX 2070 (NVK TU106)"), 0x160u);
        QCOMPARE(archFromNvkName("NVIDIA GeForce RTX 4090 (NVK AD102)"), 0x190u);
        QCOMPARE(archFromNvkName("NVK GB203"), 0x1B0u);
        QCOMPARE(archFromNvkName("NVIDIA GeForce GTX 1080 (NVK GP104)"), 0u);
        QCOMPARE(archFromNvkName("NVIDIA GeForce RTX 3080 Ti"), 0u); // the proprietary driver's name
    }
    void gpuAutoSuggestions() {
        int m, r, p;
        m = r = p = -1; suggestGpuPipeline(0x160, m, r, p); // RTX 20: fast, Balanced, K
        QCOMPARE(m, 0); QCOMPARE(r, 58); QCOMPARE(p, 11);
        m = r = p = -1; suggestGpuPipeline(0x170, m, r, p); // RTX 30: fast, Quality, K
        QCOMPARE(m, 0); QCOMPARE(r, 67); QCOMPARE(p, 11);
        m = r = p = -1; suggestGpuPipeline(0x190, m, r, p); // RTX 40: quality, Quality, M
        QCOMPARE(m, 1); QCOMPARE(r, 67); QCOMPARE(p, 13);
        m = r = p = -1; suggestGpuPipeline(0x1B0, m, r, p); // RTX 50: quality, Quality, M
        QCOMPARE(m, 1); QCOMPARE(r, 67); QCOMPARE(p, 13);
        m = r = p = -1; suggestGpuPipeline(0, m, r, p);     // unknown: leaves the choices as-is
        QCOMPARE(m, -1); QCOMPARE(r, -1); QCOMPARE(p, -1);
    }
    void nvkDlssFlag() {
        qunsetenv("NVK_EXPERIMENTAL");
        QCOMPARE(workerEnvironment("/p", 0x170).value("NVK_EXPERIMENTAL"), QString("dlss"));
        QCOMPARE(workerEnvironment("/p", 0x190).value("NVK_EXPERIMENTAL"), QString("dlss,dlss_backwards_compat"));
        qputenv("NVK_EXPERIMENTAL", "video,dlss"); // the user's own flags stay
        QCOMPARE(workerEnvironment("/p", 0x170).value("NVK_EXPERIMENTAL"), QString("video,dlss"));
        qunsetenv("NVK_EXPERIMENTAL");
    }
    void environment() {
        const QProcessEnvironment e = workerEnvironment("/p", 0x170);
        QCOMPARE(e.value("WINEPREFIX"), QString("/p"));
        QCOMPARE(e.value("LF_GPU_ARCH"), QString("0x170"));
        QCOMPARE(e.value("WINEDEBUG"), QString("-all"));
    }
};
QTEST_GUILESS_MAIN(TestWineEnv)
#include "test_wineenv.moc"

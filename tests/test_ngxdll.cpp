#include <QtTest>
#include <QDir>
#include <QCryptographicHash>
#include "NgxDll.h"

class TestNgxDll : public QObject {
    Q_OBJECT
    static void touch(const QString &p, const QByteArray &data = "x") {
        QDir().mkpath(QFileInfo(p).absolutePath());
        QFile f(p); QVERIFY(f.open(QIODevice::WriteOnly)); f.write(data);
    }
private slots:
    void missingFile() {
        const NgxDllInfo i = validateNgxDll("/nonexistent/nvngx_dlssnr.dll");
        QVERIFY(!i.ok); QVERIFY(i.error.contains("does not exist"));
    }
    void notPe() {
        QTemporaryDir d; touch(d.filePath("a.dll"), "hello, not a dll");
        const NgxDllInfo i = validateNgxDll(d.filePath("a.dll"));
        QVERIFY(!i.ok); QVERIFY(i.error.contains("not a valid Windows DLL"));
    }
    void wrongExports() {
        const QString exe = QStringLiteral(LF_BUILD_DIR) + "/worker/nvngx.dll.exe";
        if (!QFile::exists(exe)) QSKIP("worker not built");
        const NgxDllInfo i = validateNgxDll(exe);
        QVERIFY(!i.ok); QVERIFY(i.error.contains("NVSDK_NGX_VULKAN_Init_Ext"));
    }
    void realDll() {
        const QString p = QDir::homePath() + "/Downloads/nvngx_dlssnr.dll";
        if (!QFile::exists(p)) QSKIP("no real DLL");
        const NgxDllInfo i = validateNgxDll(p);
        QVERIFY2(i.ok, qPrintable(i.error)); QCOMPARE(i.version, QString("310.9.16.0"));
    }
    void installKeepsOldOnBadFile() {
        QTemporaryDir dir; const QString ngx = dir.filePath("ngx");
        QDir().mkpath(ngx); touch(ngx + "/nvngx_dlssnr.dll", "previous");
        touch(dir.filePath("nvngx_dlssnr.dll"), "not a dll");
        const NgxInstall r = installNgxDll(dir.filePath("nvngx_dlssnr.dll"), ngx);
        QVERIFY(!r.ok); QVERIFY(!r.message.isEmpty());
        QFile f(ngx + "/nvngx_dlssnr.dll"); QVERIFY(f.open(QIODevice::ReadOnly)); QCOMPARE(f.readAll(), QByteArray("previous"));
    }
    void installRealDll() {
        const QString real = QDir::homePath() + "/Downloads/nvngx_dlssnr.dll";
        if (!QFile::exists(real)) QSKIP("no real DLL");
        QTemporaryDir dir; const QString ngx = dir.filePath("ngx");
        const NgxInstall r = installNgxDll(real, ngx);
        QVERIFY2(r.ok, qPrintable(r.message));
        QCOMPARE(r.path, ngx + "/nvngx_dlssnr.dll");
        QVERIFY(r.message.contains("310.9.16.0"));
        QCOMPARE(QFileInfo(r.path).size(), QFileInfo(real).size());
    }
    void srDllCheck() {
        QTemporaryDir dir;
        QVERIFY(!isSrDll(dir.filePath("none.dll")));
        touch(dir.filePath("x.dll"), "MZ not dlss");
        QVERIFY(!isSrDll(dir.filePath("x.dll")));
        touch(dir.filePath("y.dll"), "MZ....NVSDK_NGX_VULKAN_CreateFeature....");
        QVERIFY(isSrDll(dir.filePath("y.dll")));
    }
    void srFilePerRunner() { // each way of running the network has its own DLSS SR file
        QTemporaryDir dir;
        touch(dir.filePath("nvngx_dlss.dll"), "MZ....NVSDK_NGX_VULKAN_CreateFeature....");
        QVERIFY(srReady(dir.path(), false) && !srReady(dir.path(), true));
        touch(dir.filePath(kSrLibName), "not NVIDIA's");
        QVERIFY(!srReady(dir.path(), true)); // pinned by its SHA256
        QVERIFY(srFileVersion(dir.path(), true).isEmpty());
    }
    void noArchPattern() {
        // the real DLL with its architecture check altered: a newer build the worker could not patch
        const QString real = QDir::homePath() + "/Downloads/nvngx_dlssnr.dll";
        if (!QFile::exists(real)) QSKIP("no real DLL");
        QFile f(real); QVERIFY(f.open(QIODevice::ReadOnly));
        QByteArray bytes = f.readAll();
        const QByteArray pattern = QByteArray::fromHex("8D88C0FEFFFF83F970");
        const qsizetype at = bytes.indexOf(pattern);
        QVERIFY(at > 0);
        bytes[at + 2] = char(0xC1); // lea ecx,[rax-0x13F]: no longer the known switch
        QTemporaryDir dir; const QString p = dir.filePath("nvngx_dlssnr.dll");
        touch(p, bytes);
        const NgxDllInfo info = validateNgxDll(p);
        QVERIFY(!info.ok);
        QVERIFY2(info.error.contains("not supported"), qPrintable(info.error));
    }
    void versionCompare() {
        QVERIFY(versionNewer("310.9.15", "310.9.16"));
        QVERIFY(!versionNewer("310.9.16", "310.9.16"));
        QVERIFY(!versionNewer("310.9.16.1", "310.9.16"));
        QVERIFY(!versionNewer("310.10.0", "310.9.17"));
        QVERIFY(versionNewer("310.9.16", "310.9.16.1")); // a missing part counts as 0
        QVERIFY(versionNewer("", "310.9.16"));           // no version of our own: always newer
    }
    void appReleaseIsNotTheDll() {
        auto rel = [](const char *tag, const char *zip, const char *more = "") {
            return QString("{'tag_name':'%1'%3,'assets':[{'name':'%2','browser_download_url':'https://x/%1/%2'},{'name':'SHA256SUMS','browser_download_url':'https://x/%1/SHA256SUMS'}]}")
                .replace('\'', '"').arg(tag, zip, more);
        };
        const QString list = '[' + QStringList{rel("v0.2.0", "app.zip"), rel("dll-310.9.17", "d.zip", ",\"draft\":true"), rel("dll-310.9.9", "c.zip"),
                                               rel("dll-310.9.16", "b.zip")}.join(',') + ']';
        const NrRelease r = pickNrRelease(list.toUtf8());
        QVERIFY(r.ok); QCOMPARE(r.version, QString("310.9.16")); QCOMPARE(r.zipUrl, QString("https://x/dll-310.9.16/b.zip"));
        QVERIFY(!pickNrRelease("[]").ok); QVERIFY(!pickNrRelease("[]").error.isEmpty());
    }
    void sumsVerification() {
        QTemporaryDir d;
        const QString dll = d.filePath("nvngx_dlssnr.dll");
        touch(dll, "payload");
        QCryptographicHash h(QCryptographicHash::Sha256); h.addData(QByteArray("payload"));
        const QString hash = QString::fromLatin1(h.result().toHex());
        // The release's SHA256SUMS names the file inside the zip, not the zip itself.
        const QString sums = hash + "  nvngx_dlssnr.dll\n";
        QVERIFY(matchesSums(sums, dll));                                       // the unpacked file matches
        QVERIFY(!matchesSums(sums, d.filePath("release.zip")));               // the old bug: the zip name is not in the sums
        QVERIFY(matchesSums(hash.toUpper() + " *nvngx_dlssnr.dll\n", dll));   // uppercase hash + binary-mode marker
        QVERIFY(!matchesSums("0000000000000000000000000000000000000000000000000000000000000000  nvngx_dlssnr.dll\n", dll)); // wrong hash
        QVERIFY(!matchesSums(sums, d.filePath("other.dll")));                 // no entry for this file
        QVERIFY(!matchesSums(QString(), dll));                                // empty sums
    }
    void fgLibPinned() {
        QTemporaryDir d;
        QVERIFY(!fgLibValid(d.path())); // missing
        QFile f(d.filePath(kFgLibName)); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("not NVIDIA's"); f.close();
        QVERIFY(!fgLibValid(d.path())); // the right name is not enough
        QVERIFY(QString(kFgLibUrl).endsWith(kFgLibName)); QVERIFY(!QString(kFgLibUrl).contains("/main/"));
    }
    void findInModFiles() {
        QTemporaryDir d;
        touch(d.filePath("mod files/dlss 5/new/nvngx_dlssnr.dll"));
        touch(d.filePath("mod files/dlss 5/old/nvngx_dlssnr.dll"));
        QCOMPARE(findNgxDllIn(d.filePath("mod files")), d.filePath("mod files/dlss 5/new/nvngx_dlssnr.dll"));
        QCOMPARE(findNgxDllIn(d.filePath("mod files/dlss 5/old/nvngx_dlssnr.dll")), d.filePath("mod files/dlss 5/old/nvngx_dlssnr.dll"));
        QCOMPARE(findNgxDllIn(d.filePath("nowhere")), QString());
    }
};
QTEST_APPLESS_MAIN(TestNgxDll)
#include "test_ngxdll.moc"

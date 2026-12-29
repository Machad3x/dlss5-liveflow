#include <QtTest>
#include "MainWindow.h"
#include "NvkDriver.h"
#include "NvkPanel.h"
#include "SetupWizard.h"
#include "WorkerClient.h"
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>

using Stage = NvkBuilder::Stage;

class TestNvkDriver : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QString write(const QString &path, const QByteArray &text) {
        const QString p = dir.filePath(path);
        QDir().mkpath(QFileInfo(p).absolutePath());
        QFile f(p);
        if (!f.open(QIODevice::WriteOnly)) return {};
        f.write(text);
        return p;
    }
    static std::function<QString(WorkerClient &)> network(const QStringList &args) {
        return [args](WorkerClient &w) { return w.startProgram(LF_FAKE_WORKER, args, QProcessEnvironment::systemEnvironment(), {1280, 720}) ? QString() : QString("no"); };
    }
private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); QDir(nvkRoot()).removeRecursively(); }
    void cleanupTestCase() { QDir(nvkRoot()).removeRecursively(); }
    void buildId() { QVERIFY2(QRegularExpression("^\\d+\\.\\d+\\.\\d+-[0-9a-f]{8}$").match(nvkBuildId()).hasMatch(), qPrintable(nvkBuildId())); }
    void patchOfALibrary() {
        const QByteArray zstd = "Failed to decompress bytecode in fatbin\n", constants = ".nv.constant2.%s\nDefined function with no size!\n"; // every text a version of the patch brought
        QCOMPARE(nvkPatchOf(dir.filePath("none")), NvkPatch::Missing);
        QCOMPARE(nvkPatchOf(write("a.so", "Mesa")), NvkPatch::Missing);
        QCOMPARE(nvkPatchOf(write("b.so", zstd)), NvkPatch::Outdated); // the patch's first version
        QCOMPARE(nvkPatchOf(write("c.so", zstd + constants)), NvkPatch::Current);
        // in the app's own folder only today's build counts
        for (const QString &id : {QString("1.0-old"), nvkBuildId()}) {
            const QString lib = nvkRoot() + '/' + id + "/lib/libvulkan_nouveau.so";
            QDir().mkpath(QFileInfo(lib).absolutePath());
            QVERIFY(QFile::copy(dir.filePath("c.so"), lib));
            QCOMPARE(nvkPatchOf(lib), id == nvkBuildId() ? NvkPatch::Current : NvkPatch::Outdated);
        }
    }
    void ownDriverMustLoad() { // a driver a system update broke would leave Vulkan without any card
        write("own/x/share/vulkan/icd.d/nouveau_icd.x86_64.json", "{}");
        write("own/x/lib/libvulkan_nouveau.so", "not a library");
        QCOMPARE(ownNvkIcd(dir.filePath("own")), QString());
    }
    void difference() {
        QImage a(4, 4, QImage::Format_RGBA8888), b = a;
        a.fill(QColor(10, 10, 10)); b.fill(QColor(16, 10, 10));
        QCOMPARE(pictureDifference(a, a), 0.0); QCOMPARE(pictureDifference(a, b), 2.0);
        QCOMPARE(pictureDifference(a, QImage()), -1.0);
    }
    void buildsAndTests() {
        NvkBuilder b;
        b.root = dir.filePath("root");
        write("root/1.0-old/x", "");
        b.script = write("ok.sh", "echo '::step check'; echo '::step download'; printf '#=#=#  \\r###  12.5%%\\r'; echo '::step compile'; echo '[1/2] Compiling a.c'; echo '[2/2] Linking'; echo '::step install'; mkdir -p \"$3\"");
        b.startNetwork = network({"--subtle"});
        QList<Stage> stages; QList<int> download, compile;
        connect(&b, &NvkBuilder::changed, this, [&] {
            if (stages.isEmpty() || stages.last() != b.stage()) stages << b.stage();
            if (b.percent() >= 0 && b.stage() == Stage::Download) download << b.percent();
            if (b.percent() >= 0 && b.stage() == Stage::Compile) compile << b.percent();
        });
        QSignalSpy driver(&b, &NvkBuilder::driverChanged);
        b.build({});
        QVERIFY(b.busy());
        QTRY_COMPARE(b.stage(), Stage::Done);
        QCOMPARE(stages, QList<Stage>({Stage::Check, Stage::Download, Stage::Compile, Stage::Install, Stage::Test, Stage::Done}));
        QCOMPARE(download, QList<int>{12}); QCOMPARE(compile, QList<int>({50, 100}));
        QCOMPARE(driver.size(), 1); QCOMPARE(b.patch(), NvkPatch::Current);
        QVERIFY(b.testMs() > 0);
        QVERIFY(b.log().contains("[1/2] Compiling a.c")); QVERIFY(b.log().filter("#").isEmpty());
        QCOMPARE(QDir(b.root).entryList(QDir::Dirs | QDir::NoDotAndDotDot), QStringList{nvkBuildId()}); // the old one is gone
        QFile log(NvkBuilder::logPath()); QVERIFY(log.open(QIODevice::ReadOnly)); QVERIFY(log.readAll().contains("Linking"));
    }
    void wrongPictureFails() { // the fake network inverts the picture
        NvkBuilder b; b.root = dir.filePath("root2"); b.startNetwork = network({});
        write("root2/1.0-old/x", "");
        b.test({});
        QTRY_COMPARE(b.stage(), Stage::Failed);
        QCOMPARE(b.testMs(), 0.0); QVERIFY(b.error().contains("picture"));
        QVERIFY(QFileInfo::exists(b.root + "/1.0-old")); // nothing better to replace it
    }
    void failures() {
        NvkBuilder b; b.root = dir.filePath("root3");
        NvkPanel panel(&b, {}, "title"); panel.show();
        b.script = write("missing.sh", "echo '::step check'; echo 'Missing to build Mesa:'; echo '::needs meson'; echo '::missing sudo pacman -S --needed meson'; exit 3");
        b.build({});
        QTRY_COMPARE(b.stage(), Stage::Failed);
        QCOMPARE(b.installCommand(), QString("sudo pacman -S --needed meson"));
        QVERIFY(panel.findChild<QLabel *>("nvkCommand")->isVisible());
        b.script = write("bad.sh", "echo '::step compile'; echo 'error: x' >&2; exit 1");
        b.build({});
        QTRY_COMPARE(b.stage(), Stage::Failed);
        QVERIFY(b.installCommand().isEmpty()); QVERIFY(!panel.findChild<QLabel *>("nvkCommand")->isVisible());
        QVERIFY(panel.findChild<QPlainTextEdit *>("nvkLog")->toPlainText().contains("error: x"));
        b.startNetwork = network({"--crash-after", "3"});
        b.test({});
        QTRY_COMPARE(b.stage(), Stage::Failed);
        QFile log(NvkBuilder::logPath()); QVERIFY(log.open(QIODevice::ReadOnly)); QVERIFY(log.readAll().contains("error: x")); // the build's log stays
    }
    void needsShownBeforeBuilding() {
        NvkBuilder b; b.root = dir.filePath("root5");
        const QString ready = dir.filePath("ready");
        b.script = write("check.sh", "[ \"$1\" = --check ] || exit 1; [ -e '" + ready.toUtf8() + "' ] && exit 0; echo '::needs meson, python3 mako'; echo '::missing sudo pacman -S --needed meson python-mako'; exit 3");
        NvkPanel panel(&b, {}, "title"); panel.show();
        QTRY_VERIFY(b.checked());
        QCOMPARE(b.stage(), Stage::Idle); // nothing was started
        auto *needs = panel.findChild<QLabel *>("nvkNeeds"); auto *build = panel.findChild<QPushButton *>("nvkBuild");
        QVERIFY(needs->isVisible()); QVERIFY(needs->text().contains("meson, python3 mako"));
        QCOMPARE(panel.findChild<QLabel *>("nvkCommand")->text(), QString("sudo pacman -S --needed meson python-mako"));
        QVERIFY(!build->isEnabled());
        auto *untested = panel.findChild<QLabel *>("nvkUntested");
        QVERIFY(!untested->isVisible()); // pacman's command was tried; the others say they were not
        for (const QByteArray command : {"sudo apt build-dep mesa", "sudo dnf builddep mesa", ""}) {
            b.script = write("other.sh", "echo '::needs meson'; echo '::missing " + command + "'; exit 3");
            panel.findChild<QPushButton *>("nvkRecheck")->click();
            QTRY_COMPARE(b.installCommand(), QString(command));
            QTRY_VERIFY(untested->isVisible());
            QCOMPARE(untested->text().contains("deb-src"), command.contains(" apt "));
        }
        b.script = write("check2.sh", "exit 0");
        panel.findChild<QPushButton *>("nvkRecheck")->click();
        QTRY_VERIFY(build->isEnabled());
        QVERIFY(!needs->isVisible());
    }
    void cancelStopsTheChildren() {
        NvkBuilder b; b.root = dir.filePath("root4");
        const QString pid = dir.filePath("pid");
        b.script = write("long.sh", "echo '::step compile'; sleep 60 & echo $! > '" + pid.toUtf8() + "'; wait");
        b.build({});
        QTRY_VERIFY(QFileInfo(pid).size() > 1);
        QFile f(pid); QVERIFY(f.open(QIODevice::ReadOnly));
        const QString proc = "/proc/" + QString::fromLatin1(f.readAll().trimmed()) + "/stat";
        b.cancel();
        QCOMPARE(b.stage(), Stage::Idle);
        auto alive = [&] { QFile s(proc); return s.open(QIODevice::ReadOnly) && !s.readAll().contains(") Z "); }; // no init may reap it here
        QTRY_VERIFY(!alive());
    }
    void shownOnlyOnNvk() {
        auto *nvk = NvkBuilder::instance();
        LiveFlow lf; MainWindow w(&lf, dir.filePath("s.json")); w.show();
        auto *notice = w.findChild<QWidget *>("nvkNotice"), *bar = w.findChild<QWidget *>(QString("bar%1").arg(int(MainWindow::Driver)));
        QTest::qWait(300); // the detection of this machine's driver
        nvk->setPatch(NvkPatch::NotNvk);
        QVERIFY(!notice->isVisible()); QVERIFY(!bar->isVisible());
        for (NvkPatch p : {NvkPatch::Missing, NvkPatch::Outdated}) {
            nvk->setPatch(p);
            QVERIFY(notice->isVisible()); QVERIFY(bar->isVisible());
        }
        w.findChild<QPushButton *>("nvkFix")->click();
        QCOMPARE(w.page(), int(MainWindow::Driver)); QVERIFY(!notice->isVisible());
        QVERIFY(w.findChild<QPushButton *>("nvkBuild")->isVisible());
        w.showPage(MainWindow::Home);
        nvk->setPatch(NvkPatch::Current);
        QVERIFY(!notice->isVisible()); QVERIFY(bar->isVisible());
        w.showPage(MainWindow::Preferences); // its row leads to the driver's page too
        auto *open = w.findChild<QPushButton *>("openDriver"); QVERIFY(open->isVisible());
        open->click();
        QCOMPARE(w.page(), int(MainWindow::Driver)); QVERIFY(!w.findChild<QWidget *>("bar0")->property("checked").toBool());
        w.showPage(MainWindow::Preferences); nvk->setPatch(NvkPatch::NotNvk);
        QVERIFY(!open->isVisible());
    }
    void setupStepOnlyOnNvk() {
        auto *nvk = NvkBuilder::instance();
        SetupWizard s(dir.filePath("ngx")); s.show();
        QTest::qWait(300);
        nvk->setPatch(NvkPatch::NotNvk);
        QVERIFY(!s.findChild<QWidget *>("step3")->isVisible());
        s.startNetwork = network({});
        s.go(SetupWizard::SuperRes); s.next();
        QCOMPARE(s.step(), int(SetupWizard::Test));
        nvk->setPatch(NvkPatch::Missing);
        s.go(SetupWizard::SuperRes); s.next();
        QCOMPARE(s.step(), int(SetupWizard::Driver)); QVERIFY(s.findChild<QWidget *>("step3")->isVisible());
        nvk->setPatch(NvkPatch::Current);
        QVERIFY(s.findChild<QWidget *>("step3")->isVisible()); // stays, as a finished step
        s.next(); QCOMPARE(s.step(), int(SetupWizard::Test));
        nvk->setPatch(NvkPatch::NotNvk);
    }
};
QTEST_MAIN(TestNvkDriver)
#include "test_nvkdriver.moc"

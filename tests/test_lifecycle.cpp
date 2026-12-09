// Real start()/stop() on this machine (Wine + the DLL in LF_TEST_DLL); skipped without them.
#include <QtTest>
#include "LiveFlow.h"
#include "NgxDll.h"
#include <QDir>
#include <QProcess>

static bool workerAlive() {
    QProcess p; p.start("pgrep", {"-f", "^[^ ]*nvngx\\.dll\\.exe --serve"}); p.waitForFinished(); // the exe itself, not shells quoting it
    return !p.readAll().trimmed().isEmpty();
}
static int shmFiles() {
    return QDir("/dev/shm").entryList({QString("dlss5-lf-%1-*").arg(QCoreApplication::applicationPid())}, QDir::Files).size();
}

class TestLifecycle : public QObject {
    Q_OBJECT
    Settings s;
private slots:
    void initTestCase() {
        s.dllPath = qEnvironmentVariable("LF_TEST_DLL", QDir::homePath() + "/Downloads/nvngx_dlssnr.dll");
        if (!validateNgxDll(s.dllPath).ok) QSKIP("no DLSS 5 DLL");
        if (workerAlive()) QSKIP("another worker is running");
    }
    void stopWhileStarting() {
        {
            LiveFlow lf;
            lf.start(s);
            QCOMPARE(lf.state(), LiveFlow::State::Starting);
            lf.stop();
            QCOMPARE(lf.state(), LiveFlow::State::Off);
            QTest::qWait(15000); // longer than the worker's HELLO: nothing may come back to life
            QCOMPARE(lf.state(), LiveFlow::State::Off);
            QVERIFY(!workerAlive());
            QCOMPARE(shmFiles(), 0);
        } // destruction after a GPU session must not crash
    }
};
QTEST_MAIN(TestLifecycle)
#include "test_lifecycle.moc"

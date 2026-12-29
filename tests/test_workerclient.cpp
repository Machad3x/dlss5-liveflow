#include <QtTest>
#include "WorkerClient.h"

class TestWorkerClient : public QObject {
    Q_OBJECT
    static QString fake() { return QStringLiteral(LF_FAKE_WORKER); }
    static QImage red() { QImage i(64, 32, QImage::Format_RGBA8888); i.fill(QColor(255, 0, 0)); return i; }
    static LfNetParams params() { return {1, 0.5f, 1, -1, 1, 1, 0}; }
    static bool startFake(WorkerClient &w, QStringList extra = {}) {
        QSignalSpy started(&w, &WorkerClient::started);
        if (!w.startProgram(fake(), extra, QProcessEnvironment::systemEnvironment(), QSize(128, 64))) return false;
        return started.wait(5000);
    }
private slots:
    void removesStaleShm() {
        // a pid that cannot be running (above pid_max) and our own
        const QString dead = "/dev/shm/dlss5-lf-999999999-1", mine = QString("/dev/shm/dlss5-lf-%1-77").arg(QCoreApplication::applicationPid());
        for (const QString &p : {dead, mine}) { QFile f(p); QVERIFY(f.open(QIODevice::WriteOnly)); }
        WorkerClient::removeStaleShm();
        QVERIFY(!QFile::exists(dead));
        QVERIFY(QFile::exists(mine));
        QFile::remove(mine);
    }
    void roundTrip() {
        WorkerClient w; QVERIFY(startFake(w));
        QSignalSpy res(&w, &WorkerClient::result);
        QVERIFY(w.submit(red(), {}, params(), true));
        QVERIFY(res.wait(2000));
        const QImage out = res[0][0].value<QImage>();
        QCOMPARE(out.size(), QSize(64, 32));
        QCOMPARE(out.pixelColor(10, 10), QColor(0, 255, 255));
        QCOMPARE(res[0][1].toFloat(), 1.5f);
    }
    void upscaledResult() {
        WorkerClient w; QVERIFY(startFake(w));
        QSignalSpy res(&w, &INetWorker::result);
        QVERIFY(w.submit(red(), {}, params(), true, QSize(64, 32)));
        QVERIFY(res.wait(5000));
        QCOMPARE(res[0][0].value<QImage>().size(), QSize(64, 32));
        QVERIFY(!w.submit(red(), {}, params(), false, QSize(512, 512))); // past the shared memory
    }
    void busyDrops() {
        WorkerClient w; QVERIFY(startFake(w));
        QVERIFY(w.submit(red(), {}, params(), true));
        QVERIFY(w.busy());
        QVERIFY(!w.submit(red(), {}, params(), false));
    }
    void tooBigRejected() {
        WorkerClient w; QVERIFY(startFake(w));
        QVERIFY(!w.submit(QImage(256, 256, QImage::Format_RGBA8888), {}, params(), true));
    }
    void crashEmitsFailed() {
        WorkerClient w; QVERIFY(startFake(w, {"--crash-after", "1"}));
        QSignalSpy res(&w, &WorkerClient::result), failed(&w, &WorkerClient::failed);
        QVERIFY(w.submit(red(), {}, params(), true));
        QVERIFY(res.wait(2000));
        QVERIFY(!failed.isEmpty() || failed.wait(2000)); // it may have come along with the result
    }
    void nativeWithSr() { // --sr goes before the shared memory's path, as worker/main.c reads it
        QTemporaryDir d;
        const QString sh = d.filePath("worker"), args = d.filePath("args");
        QFile f(sh); QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("#!/bin/sh\necho \"$1 $2 $3 $4\" > " + args.toLocal8Bit() + "\n"); f.close();
        f.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        WorkerClient w; QSignalSpy failed(&w, &WorkerClient::failed);
        QVERIFY(w.start({kNativeRunner, {}}, QProcessEnvironment::systemEnvironment(), sh, "net.dll", QSize(64, 64), true));
        QVERIFY(!failed.isEmpty() || failed.wait(5000));
        QFile a(args); QVERIFY(a.open(QIODevice::ReadOnly));
        QVERIFY(a.readAll().startsWith("--serve net.dll --sr /dev/shm/"));
    }
    void shmCleaned() {
        QString path;
        { WorkerClient w; QVERIFY(startFake(w)); path = w.shmPath(); QVERIFY(QFile::exists(path)); w.stop(); QVERIFY(!QFile::exists(path)); }
        { WorkerClient w; QVERIFY(startFake(w)); path = w.shmPath(); }
        QVERIFY(!QFile::exists(path)); // destructor too
    }
};
QTEST_MAIN(TestWorkerClient)
#include "test_workerclient.moc"

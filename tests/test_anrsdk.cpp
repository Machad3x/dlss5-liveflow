#include <QtTest>
#include <QNetworkAccessManager>
#include <QTemporaryDir>
#include "AnrSdk.h"

class TestAnrSdk : public QObject {
    Q_OBJECT
private slots:
    void missingOrWrongLibrary() {
        QTemporaryDir d; QVERIFY(!anrReady(d.path()));
        QVERIFY(QDir().mkpath(anrDir(d.path())));
        QFile f(anrDir(d.path()) + "/libanr.so"); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("x"); f.close();
        QVERIFY(!anrReady(d.path()));
    }
    void pinned() { // the version is in the name, the folder and the address
        QVERIFY(QString(kAnrUrl).endsWith(QString(kAnrName) + ".tar.gz")); QVERIFY(QString(kAnrName).endsWith(kAnrVersion));
        QCOMPARE(int(strlen(kAnrSha256)), 64);
    }
    void installsTheLocalArchive() { // LF_ANR_ARCHIVE: a copy of the release's archive
        const QString archive = qEnvironmentVariable("LF_ANR_ARCHIVE");
        if (archive.isEmpty()) QSKIP("LF_ANR_ARCHIVE not set");
        QTemporaryDir d; QNetworkAccessManager net; int result = -1;
        installAnr(&net, d.path(), archive, [](int) { QFAIL("downloaded"); }, [&](bool ok, const QString &e) { result = ok; if (!ok) qWarning() << e; });
        QTRY_VERIFY_WITH_TIMEOUT(result >= 0, 60000);
        QCOMPARE(result, 1); QVERIFY(anrReady(d.path()));
        QCOMPARE(QDir(d.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot), QStringList{kAnrName}); // nothing left behind
    }
};
QTEST_MAIN(TestAnrSdk)
#include "test_anrsdk.moc"

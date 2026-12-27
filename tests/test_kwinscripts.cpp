#include <QtTest>
#include "KWinScripts.h"

class TestKWinScripts : public QObject {
    Q_OBJECT
private slots:
    void follow() {
        const QString s = followScript("Gwenview", QSize(1600, 900));
        QVERIFY(s.contains("\"Gwenview\""));
        QVERIFY(s.contains("1600")); QVERIFY(s.contains("900"));
        QVERIFY(s.contains("frameGeometryChanged"));
        QVERIFY(s.contains("minimizedChanged"));
        QVERIFY(s.contains("callDBus(\"org.dlss5.LiveFlow\""));
        QVERIFY(s.contains("targetClass")); // the captured window's class, for the per-game presets
        QVERIFY(s.contains("windowActivated.connect(report)")); // Alt+Tab away hides the overlay
        QVERIFY(s.contains("workspace.activeWindow === target"));
        QVERIFY(!s.contains("pid"));                             // our own surfaces never count as focus: the overlay is one
    }
    void scaledScreens() { // Plasma streams device pixels, scripts see logical ones
        const QString s = followScript({}, QSize(1920, 1080));
        QVERIFY(s.contains("w.output.devicePixelRatio"));
        QVERIFY(s.contains("\"targetMissing\"")); // and no match is reported, not silent
    }
    void popups() {
        const QString s = followScript({}, QSize(100, 100));
        QVERIFY(s.contains("!popupOutside()"));
        QVERIFY(s.contains("workspace.windowAdded.connect")); QVERIFY(s.contains("workspace.windowRemoved.connect(report)"));
    }
    void escaping() {
        QVERIFY(followScript("a\"b\\c\nd", QSize(1, 1)).contains(QStringLiteral("\"a\\\"b\\\\c\\nd\"")));
    }
    void exclude() {
        const QString s = excludeScript(4242);
        QVERIFY(s.contains("excludeFromCapture = true"));
        QVERIFY(s.contains("w.pid == 4242"));
        QVERIFY(s.contains("!w.moveable && w.skipSwitcher"));
    }
};
QTEST_APPLESS_MAIN(TestKWinScripts)
#include "test_kwinscripts.moc"

// The patched NVK outside the app's flow: manual_nvk [build|test [folder for pictures]]. Prints which driver Vulkan has; with
// "build", compiles the patched one as the app does (into XDG_DATA_HOME: point it at a scratch folder to try it) and
// prints it again; "test" only runs the
// network on the driver in use. Without a DLSS 5 network the last test is left out. LF_LANG=pt_BR: pictures in that language.
#include "Language.h"
#include "LiveFlow.h"
#include "MainWindow.h"
#include "NvkDriver.h"
#include "NgxDll.h"
#include <QApplication>
#include <QTemporaryDir>
#include <cstdio>
static void report(const char *when) {
    const NvkDevice d = nvkDevice();
    static const char *const names[] = {"not NVK", "without the patch", "outdated patch", "patched"};
    std::printf("%s: %s, %s, %s\n", when, qPrintable(d.name), qPrintable(d.driverLib), names[int(detectNvkPatch())]); std::fflush(stdout);
}
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("dlss5-liveflow");
    applyLanguage(qEnvironmentVariable("LF_LANG", "en"));
    useOwnNvk();
    report("now");
    if (argc < 2) return 0;
    const QString pictures = argc > 2 ? argv[2] : "";
    QTemporaryDir d;
    LiveFlow lf; MainWindow w(&lf, d.filePath("s.json")); w.resize(1280, 860); w.show();
    auto shot = [&](const char *name) { if (!pictures.isEmpty()) { app.processEvents(); w.grab().save(pictures + '/' + name + ".png"); } };
    auto *b = NvkBuilder::instance();
    using S = NvkBuilder::Stage;
    S last = S::Idle; bool half = false;
    QObject::connect(b, &NvkBuilder::changed, &w, [&] {
        if (b->stage() != last) { std::printf("stage %d\n", int(last = b->stage())); std::fflush(stdout); }
        if (b->stage() == S::Compile && b->percent() == 50 && !half) { half = true; QTimer::singleShot(0, &w, [&] { shot("compiling"); }); }
        if (b->stage() == S::Done || b->stage() == S::Failed) QTimer::singleShot(300, &w, [&] { shot("end"); app.quit(); });
    });
    QTimer::singleShot(1500, &w, [&] {
        shot("notice");
        w.showPage(MainWindow::Driver); shot("page");
        const Settings s = Settings::load(settingsPath());
        const NvkBuilder::Test t{chooseRunner(findRunners(), s.winePath, false), validateNgxDll(s.dllPath).ok ? s.dllPath : QString()};
        std::printf("network: %s, %s\n", qPrintable(t.wine.label), qPrintable(t.dll)); std::fflush(stdout);
        if (qstrcmp(argv[1], "test") == 0) b->test(t); else b->build(t);
    });
    app.exec();
    if (b->testMs() > 0) std::printf("%s\n", qPrintable(b->log().last()));
    std::printf("%s%s\n", b->stage() == S::Done ? "done" : "failed: ", qPrintable(b->error()));
    report("after");
    return b->stage() == S::Done ? 0 : 1;
}

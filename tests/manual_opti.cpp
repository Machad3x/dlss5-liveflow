// Installs a real OptiScaler release into a folder, with the app's own code:
//   manual_opti <game folder> <f5|unlocked> <stable|nightly> [packs, comma-separated] [runtime] [release.json [packs.json]]
//   manual_opti <game folder> remove
// release.json: GitHub's answer saved in a file, for a machine that cannot ask it.
#include "OptiScaler.h"
#include "SteamLibrary.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonObject>
#include <QNetworkProxyFactory>
#include <cstdio>
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    app.setApplicationName("dlss5-liveflow");
    QNetworkProxyFactory::setUseSystemConfiguration(true);
    const QStringList a = app.arguments();
    if (a.size() < 3) return 2;
    const GameFolder found = inspectGame(a[1]);
    for (const GameExe &e : found.exes) printf("exe %s/%s\n", qPrintable(e.dir), qPrintable(e.exe));
    if (found.exes.isEmpty()) return 1;
    auto *o = OptiScaler::instance();
    if (a[2] == "remove") { const bool ok = o->remove(a[1], found.exes[0].dir); printf("removed %d %s\n", ok, qPrintable(o->error())); return !ok; }
    auto go = [&](OptiRelease rel) {
        printf("release %s %s %s\n", qPrintable(rel.tag), qPrintable(rel.main.name), qPrintable(rel.error));
        for (const OptiPack &p : rel.packs) printf("  pack %s: %s%s\n", qPrintable(p.id), qPrintable(p.name), p.base ? ", with the base" : "");
        if (!rel.ok) { app.exit(1); return; }
        OptiRequest r{a[1], found.exes[0].dir, "dxgi.dll", rel, {}, a.value(5)};
        for (const OptiPack &p : rel.packs) if (a.value(4).split(',').contains(p.id)) r.packs << p;
        auto *t = new QElapsedTimer; t->start();
        QObject::connect(o, &OptiScaler::changed, &app, [o, &app, t, last = -1]() mutable {
            if (int(o->stage()) == last && o->percent() % 20) return;
            last = int(o->stage());
            printf("%5.1fs stage %d %d%% %s\n", t->elapsed() / 1e3, int(o->stage()), o->percent(), qPrintable(o->error())); fflush(stdout);
            if (!o->busy()) app.exit(o->stage() == OptiScaler::Stage::Failed);
        });
        o->install(r);
    };
    bool looked = false;
    lookAtAppDll([&] { looked = true; });
    while (!looked) app.processEvents(QEventLoop::WaitForMoreEvents);
    printf("the app's own DLL: %s\n", qPrintable(appDllSha256()));
    if (a.size() > 6) {
        QFile f(a[6]); if (!f.open(QIODevice::ReadOnly)) return 2;
        const QByteArray json = f.readAll();
        QMetaObject::invokeMethod(&app, [&, json] {
            OptiRelease rel = parseOptiRelease(json, a[2], a[3]);
            if (QFile p(a.value(7)); p.open(QIODevice::ReadOnly)) addListedPacks(rel, p.readAll(), json);
            go(rel);
        }, Qt::QueuedConnection);
    } else o->fetch(a[2], a[3], false, go);
    return app.exec();
}

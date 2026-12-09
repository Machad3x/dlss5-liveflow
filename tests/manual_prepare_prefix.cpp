// Manual check: builds a fresh Wine prefix with prepareWinePrefix() and runs the worker selftest in it.
// Usage: manual_prepare_prefix <prefix-dir> <worker.exe> <nvngx_dlssnr.dll> <in.ppm> <out.ppm>
#include "WineEnv.h"
#include <QCoreApplication>
#include <QProcess>
#include <cstdio>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (argc != 6) { std::fprintf(stderr, "usage: %s <prefix> <worker.exe> <dll> <in.ppm> <out.ppm>\n", argv[0]); return 1; }
    const QList<WineInfo> wines = findWines();
    if (wines.isEmpty()) { std::puts("no wine"); return 2; }
    QString err;
    if (!prepareWinePrefix(wines[0], argv[1], "/usr/lib/nvidia/wine", &err)) { std::printf("prepare failed: %s\n", qPrintable(err)); return 3; }
    const unsigned arch = detectGpuArch(&err);
    std::printf("wine=%s arch=0x%x\n", qPrintable(wines[0].label), arch);
    QProcess p; p.setProcessEnvironment(workerEnvironment(argv[1], arch));
    p.start(wines[0].wineBin, {argv[2], "--selftest", argv[3], argv[4], argv[5]});
    p.waitForFinished(300000);
    std::fputs(p.readAllStandardOutput().constData(), stdout);
    return p.exitCode();
}

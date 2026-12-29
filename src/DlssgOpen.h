#pragma once
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>

// dlssg-open (third_party/dlssg-open): DLSS Frame Generation on RTX 20/30 cards. Its NVML shim must be found
// before the driver's library when the process starts, so on such a card the app restarts itself once at start
// with the shim's folder first in LD_LIBRARY_PATH and the Vulkan layer on, only while DLSS FG is the chosen
// generator. The shim only changes NGX's answer (DLSS SR and everything else see the real GPU); the layer only
// touches NGX's kernels.

// This card needs dlssg-open for DLSS FG, this build has it, and this process runs without it.
bool dlssgOpenNeeded();
// Execs the app again with dlssg-open on (argv as given to main). Returns only if that failed.
void dlssgOpenRelaunch(const QStringList &args);
// True when this process runs with dlssg-open on.
bool dlssgOpenActive();
// The folder with the shim and the layer, or empty when this build or install has none.
QString dlssgOpenDir();
// Mesa's NVK: NGX finds the card through NVML, which cannot start there. Puts the shim, answering with the real card,
// in the environment of a Linux program that uses NGX (the network process with DLSS SR). Other drivers: nothing.
void addNvmlShim(QProcessEnvironment &env);
// Takes dlssg-open out of an environment handed to another program (the Wine worker).
void stripDlssgOpen(QProcessEnvironment &env);

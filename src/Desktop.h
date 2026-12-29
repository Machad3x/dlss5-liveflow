#pragma once
#include <QString>

// What the settings page asks of the user's desktop.

// The .desktop file that starts the app with the session, in the tray (--tray). Another path is for the tests.
QString autostartFile();
bool autostartOn(const QString &file = autostartFile());
bool setAutostart(bool on, const QString &file = autostartFile()); // false: could not write or remove it

QString logDir(); // liveflow.log and worker.log
QString systemReport(const QString &runner, const QString &dllVersion, const QString &srVersion); // for a bug report; no names or paths of the user's

// Puts a Wine prefix out of the way at once and deletes it in the background; the next start makes a new one.
bool discardPrefix(const QString &prefixDir);

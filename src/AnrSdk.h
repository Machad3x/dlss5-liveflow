#pragma once
#include <QString>
#include <functional>

class QNetworkAccessManager;

// Apex Neural Rendering's Linux SDK (Super Resolution and Frame Generation). It has no published licence, so the app
// ships nothing of it: the user's copy comes from the project's own release. It is loaded into this process, so it is
// pinned, version and SHA256. A new version: change all of these together, and check AnrApi.h against its headers.
inline constexpr const char *kAnrVersion = "0.2.1";
inline constexpr const char *kAnrName = "anr-sdk-linux-x64-0.2.1"; // the folder in the archive
inline constexpr const char *kAnrUrl = "https://github.com/apex-compute/ANR/releases/download/v0.2.1/anr-sdk-linux-x64-0.2.1.tar.gz";
inline constexpr const char *kAnrSha256 = "172c19e4ca50c02a588783c381ad7aacb7828696e019aa63e429d75bcfc4dc89";
inline constexpr const char *kAnrLibSha256 = "0b74460cc98e29e84721970e5da0e8bf8e2348c57e615cf2976f1c798d7e62c1"; // bin/libanr.so

QString anrRoot(); // the app data folder the SDK is unpacked in
QString anrDir(const QString &root = anrRoot()); // its bin folder
bool anrReady(const QString &root = anrRoot());

// Puts the SDK under root: from `local` when that is exactly the pinned archive (nothing is downloaded then), else from
// the release. done comes on the main thread.
QString anrLocalArchive(); // where a browser would have saved it
void installAnr(QNetworkAccessManager *net, const QString &root, const QString &local, const std::function<void(int percent)> &progress,
                const std::function<void(bool ok, const QString &err)> &done);

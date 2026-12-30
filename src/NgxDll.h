#pragma once
#include <QString>
#include <functional>

class QNetworkAccessManager; class QUrl;

struct NgxDllInfo { bool ok = false; QString error; QString version; };

// Checks that `path` is NVIDIA's DLSS 5 network DLL: a 64-bit PE exporting NVSDK_NGX_VULKAN_Init_Ext.
NgxDllInfo validateNgxDll(const QString &path);
// Accepts the DLL itself or a folder (e.g. the original pack's "mod files"); "" when none found.
QString findNgxDllIn(const QString &dirOrFile);

// nvngx_dlss.dll (DLSS Super Resolution): a PE that exports NGX's Vulkan entry points.
bool isSrDll(const QString &path);
// A DLL's file version (a.b.c.d from its VS_FIXEDFILEINFO); "" when it has none or is missing.
QString dllFileVersion(const QString &path);
// NVIDIA's public DLSS SDK release of it (the one Streamline ships), ~60 MB.
// GitHub's description of that file; its "sha" is the git blob hash, compared with gitBlobSha1() of ours.
inline constexpr const char *kSrDllApi = "https://api.github.com/repos/NVIDIA/DLSS/contents/lib/Windows_x86_64/rel/nvngx_dlss.dll?ref=main";
QString gitBlobSha1(const QString &path); // sha1("blob <size>\0" + bytes), "" when unreadable
// DLSS Frame Generation's native Linux runtime, from NVIDIA's DLSS SDK (DLSS FG option). It is loaded into this
// process, so it is pinned: a fixed commit (cmake/nvidia_ngx.cmake's) and the file's SHA256. On main the name changes
// with each SDK version. A new version: change the three together.
inline constexpr const char *kFgLibName = "libnvidia-ngx-dlssg.so.310.9.16";
inline constexpr const char *kFgLibUrl = "https://raw.githubusercontent.com/NVIDIA/DLSS/9981c6350dc58c0ce21f024fd65e31e851c31689/lib/Linux_x86_64/rel/libnvidia-ngx-dlssg.so.310.9.16";
inline constexpr const char *kFgLibSha256 = "574839cae01c835de4d5845c36ca9cf75361f8160bd52397142c36a24e29e6f7";
// DLSS Super Resolution's, for the network process that runs without Wine: pinned the same way, from the same commit.
inline constexpr const char *kSrLibName = "libnvidia-ngx-dlss.so.310.9.16";
inline constexpr const char *kSrLibVersion = "310.9.16.0";
inline constexpr const char *kSrLibUrl = "https://raw.githubusercontent.com/NVIDIA/DLSS/9981c6350dc58c0ce21f024fd65e31e851c31689/lib/Linux_x86_64/rel/libnvidia-ngx-dlss.so.310.9.16";
inline constexpr const char *kSrLibSha256 = "30982c937afed85c96b8d313323de9a650a2eec6de1bb0f714b21750f4ce98f6";
bool srLibValid(const QString &dir); // dir holds exactly that file
// The DLSS SR file a runner needs: the Linux library without Wine, nvngx_dlss.dll in one.
bool srReady(const QString &dir, bool native);
QString srFileVersion(const QString &dir, bool native); // "" when it is not there
// Where the app keeps DLSS FG's library (and NGX its own files for it).
QString dlssFgDir();
bool fgLibValid(const QString &dir); // dir holds exactly that file
inline constexpr const char *kSrDllUrl = "https://raw.githubusercontent.com/NVIDIA/DLSS/main/lib/Windows_x86_64/rel/nvngx_dlss.dll";

// Finds, validates and copies the DLL into ngxDir/nvngx_dlssnr.dll; a failed copy keeps the DLL already there.
struct NgxInstall { bool ok = false; QString path, message; }; // message: pt-BR, for the user either way
NgxInstall installNgxDll(const QString &fileOrDir, const QString &ngxDir);

// The app's own releases: where nvngx_dlssnr.dll ships, with SHA256SUMS to verify it.
inline constexpr const char *kNrReleaseApi = "https://api.github.com/repos/Machad3x/dlss5-liveflow/releases?per_page=100";
// True when `want` is strictly newer than `have` (dot-separated numbers; missing parts count as 0).
bool versionNewer(const QString &have, const QString &want);
struct NrRelease { bool ok = false; QString error, version, zipUrl, sumsUrl; }; // the latest published DLL
// True when path's SHA256 matches the SHA256SUMS entry naming it (format "<hash>  <file>"; a leading "*" is allowed).
bool matchesSums(const QString &sumsText, const QString &path);
// The newest DLL among GitHub's list of releases; the app's own releases (no "dll-" tag) and drafts are passed over.
NrRelease pickNrRelease(const QByteArray &releasesJson);
// Asks GitHub which nvngx_dlssnr.dll is the latest published one (tag "dll-x.y.z.w").
void fetchNrRelease(const std::function<void(NrRelease)> &done);
// Downloads that release, unpacks it, verifies the unpacked DLL against SHA256SUMS and installs it into ngxDir.
void installNrRelease(const NrRelease &rel, const QString &ngxDir,
                      const std::function<void(bool ok, const QString &msg)> &done,
                      const std::function<void(int percent)> &progress = {}); // of the download; unpacking and checking follow

// url into path; a failed download keeps the file already there. Nothing is called after net is gone.
void downloadTo(QNetworkAccessManager *net, const QUrl &url, const QString &path, const std::function<void(int percent)> &progress,
                const std::function<void(bool ok, const QString &err)> &done);
// That DLSS SR file, from NVIDIA's public SDK into dir, checked.
void downloadSrFile(QNetworkAccessManager *net, const QString &dir, bool native, const std::function<void(int percent)> &progress,
                   const std::function<void(bool ok, const QString &err)> &done);

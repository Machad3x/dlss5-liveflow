#pragma once
#include <QString>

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
// DLSS Frame Generation's native Linux runtime, from NVIDIA's DLSS SDK (DLSS FG option).
inline constexpr const char *kFgLibName = "libnvidia-ngx-dlssg.so.310.9.16";
inline constexpr const char *kFgLibUrl = "https://raw.githubusercontent.com/NVIDIA/DLSS/main/lib/Linux_x86_64/rel/libnvidia-ngx-dlssg.so.310.9.16";
// Where the app keeps it (and NGX its own files for it).
QString dlssFgDir();
inline constexpr const char *kSrDllUrl = "https://raw.githubusercontent.com/NVIDIA/DLSS/main/lib/Windows_x86_64/rel/nvngx_dlss.dll";

// Finds, validates and copies the DLL into ngxDir/nvngx_dlssnr.dll; a failed copy keeps the DLL already there.
struct NgxInstall { bool ok = false; QString path, message; }; // message: pt-BR, for the user either way
NgxInstall installNgxDll(const QString &fileOrDir, const QString &ngxDir);

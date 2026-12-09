#include <windows.h>
#include "shm.h"
#include <stdio.h>

void *shm_map(const char *unix_path, size_t size) {
    char dos[1024];
    snprintf(dos, sizeof dos, "Z:%s", unix_path);
    for (char *p = dos; *p; p++) if (*p == '/') *p = '\\';
    wchar_t w[1024]; MultiByteToWideChar(CP_UTF8, 0, dos, -1, w, 1024);
    HANDLE f = CreateFileW(w, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return NULL;
    HANDLE m = CreateFileMappingW(f, NULL, PAGE_READWRITE, (DWORD)((unsigned long long)size >> 32), (DWORD)size, NULL);
    CloseHandle(f);
    if (!m) return NULL;
    void *v = MapViewOfFile(m, FILE_MAP_ALL_ACCESS, 0, 0, size);
    CloseHandle(m);
    return v;
}

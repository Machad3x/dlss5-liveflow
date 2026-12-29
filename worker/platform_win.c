#include "platform.h"
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>

void *dll_open(const char *path) { return LoadLibraryA(path); }
void *dll_sym(void *dll, const char *name) { return (void *)GetProcAddress((HMODULE)dll, name); }
void ngx_data_dir(NgxWchar *out, size_t cap) { GetTempPathW((DWORD)cap, out); }
double now_ms(void) {
    LARGE_INTEGER f, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t);
    return 1000.0 * (double)t.QuadPart / (double)f.QuadPart;
}
void binary_stdio(void) { _setmode(_fileno(stdin), _O_BINARY); _setmode(_fileno(stdout), _O_BINARY); }

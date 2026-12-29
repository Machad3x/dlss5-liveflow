#pragma once
// What differs between the two builds of this process: nvngx.dll.exe (mingw, runs under Wine) and
// dlss5-net (Linux, no Wine: pe_loader.c maps the network's DLL and answers its Windows imports).
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#define NGXAPI            // the compiler's own calling convention is the DLL's
typedef wchar_t NgxWchar;
#else
#define NGXAPI __attribute__((ms_abi))
typedef uint16_t NgxWchar; // Windows' 16-bit wchar_t
#endif

void *dll_open(const char *path); // NULL when it cannot be loaded
void *dll_sym(void *dll, const char *name);
void ngx_data_dir(NgxWchar *out, size_t cap); // a folder NGX may write to
double now_ms(void);
void binary_stdio(void); // the protocol's 64-byte messages must not go through text mode

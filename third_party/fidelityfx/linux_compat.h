#pragma once
#ifdef __cplusplus
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cstdlib>
#include <cmath>
#include <locale>
#include <codecvt>
#include <string>
inline int wcscpy_s(wchar_t *d, size_t n, const wchar_t *s) { wcsncpy(d, s, n); if (n) d[n-1] = 0; return 0; }
template <size_t N> inline int wcscpy_s(wchar_t (&d)[N], const wchar_t *s) { return wcscpy_s(d, N, s); }
#else
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#endif
#ifndef _countof
#define _countof(a) (sizeof(a) / sizeof((a)[0]))
#endif
#define sprintf_s snprintf
#define swprintf_s swprintf
#define _stricmp strcasecmp
#define wcsncpy_s(d, n, s, c) wcsncpy((d), (s), ((c) < (n) ? (c) : (n)))
#define strcpy_s(d, n, s) strncpy((d), (s), (n))
#define strncpy_s(d, n, s, c) strncpy((d), (s), ((c) < (n) ? (c) : (n)))
#define OutputDebugStringW(s) fwprintf(stderr, L"%ls", (s))
#define OutputDebugStringA(s) fprintf(stderr, "%s", (s))
#define OutputDebugString OutputDebugStringW

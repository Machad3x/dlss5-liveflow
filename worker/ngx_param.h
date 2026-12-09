#pragma once
#include <stdbool.h>

// NVSDK_NGX_Parameter implemented by hand: a C struct whose first member is a vtable laid out
// the way MSVC lays out the SDK's class (overloads grouped, in reverse declaration order).
typedef enum { K_ULL, K_F, K_D, K_UI, K_I, K_P } NgxKind;
typedef struct { char name[96]; int kind; unsigned long long u; double d; void *p; } NgxEntry;
typedef struct NgxParam { void **vtbl; NgxEntry e[256]; int n; } NgxParam;

void ngx_param_init(NgxParam *p);
void ngx_param_clear(NgxParam *p);
void ngx_set_ui(NgxParam *p, const char *n, unsigned v);
void ngx_set_f(NgxParam *p, const char *n, float v);
void ngx_set_ptr(NgxParam *p, const char *n, void *v);
extern bool g_ngx_trace; // LF_TRACE=1: log every parameter access to stderr

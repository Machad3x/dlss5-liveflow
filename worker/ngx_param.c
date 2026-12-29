#include "ngx_param.h"
#include "platform.h"
#include <stdio.h>
#include <string.h>

typedef int NgxResult;
bool g_ngx_trace;

static NgxEntry *find(NgxParam *p, const char *name) {
    for (int i = 0; i < p->n; i++) if (!strcmp(p->e[i].name, name)) return &p->e[i];
    return NULL;
}
static NgxEntry *put(NgxParam *p, const char *name) {
    NgxEntry *e = find(p, name);
    if (!e && p->n < 256) { e = &p->e[p->n++]; memset(e, 0, sizeof *e); strncpy(e->name, name, 95); }
    return e;
}
#define TRACE(...) do { if (g_ngx_trace) { fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)
static void setU(NgxParam *p, const char *n, unsigned long long v, int k) { NgxEntry *e = put(p, n); if (!e) return; e->kind = k; e->u = v; e->d = (double)v; TRACE("[param] set %s = %llu", n, v); }
static void setD(NgxParam *p, const char *n, double v, int k) { NgxEntry *e = put(p, n); if (!e) return; e->kind = k; e->d = v; e->u = (unsigned long long)v; TRACE("[param] set %s = %g", n, v); }
static void setP(NgxParam *p, const char *n, void *v) { NgxEntry *e = put(p, n); if (!e) return; e->kind = K_P; e->p = v; TRACE("[param] set %s = %p", n, v); }
#define GETHDR NgxEntry *e = find(p, n); TRACE("[param] get %s -> %s", n, e ? "found" : "missing"); if (!e) return (NgxResult)0xBAD00000;
static NGXAPI void S_ull(NgxParam *p, const char *n, unsigned long long v) { setU(p, n, v, K_ULL); }
static NGXAPI void S_f(NgxParam *p, const char *n, float v) { setD(p, n, v, K_F); }
static NGXAPI void S_d(NgxParam *p, const char *n, double v) { setD(p, n, v, K_D); }
static NGXAPI void S_ui(NgxParam *p, const char *n, unsigned v) { setU(p, n, v, K_UI); }
static NGXAPI void S_i(NgxParam *p, const char *n, int v) { setU(p, n, (unsigned long long)(long long)v, K_I); }
static NGXAPI void S_ptr(NgxParam *p, const char *n, void *v) { setP(p, n, v); }
static NGXAPI NgxResult G_ull(NgxParam *p, const char *n, unsigned long long *o) { GETHDR *o = e->kind == K_P ? (unsigned long long)e->p : e->u; return 1; }
static NGXAPI NgxResult G_f(NgxParam *p, const char *n, float *o) { GETHDR *o = (float)e->d; return 1; }
static NGXAPI NgxResult G_d(NgxParam *p, const char *n, double *o) { GETHDR *o = e->d; return 1; }
static NGXAPI NgxResult G_ui(NgxParam *p, const char *n, unsigned *o) { GETHDR *o = (unsigned)e->u; return 1; }
static NGXAPI NgxResult G_i(NgxParam *p, const char *n, int *o) { GETHDR *o = (int)e->u; return 1; }
static NGXAPI NgxResult G_ptr(NgxParam *p, const char *n, void **o) { GETHDR *o = e->p; return 1; }
static NGXAPI void Reset(NgxParam *p) { p->n = 0; }

// Order verified in the spike: Set(void*, d3d12*, d3d11*, int, uint, double, float, ull), Get(same), Reset.
static void *g_vtbl[] = {
    (void *)S_ptr, (void *)S_ptr, (void *)S_ptr, (void *)S_i, (void *)S_ui, (void *)S_d, (void *)S_f, (void *)S_ull,
    (void *)G_ptr, (void *)G_ptr, (void *)G_ptr, (void *)G_i, (void *)G_ui, (void *)G_d, (void *)G_f, (void *)G_ull,
    (void *)Reset,
};

void ngx_param_init(NgxParam *p) { memset(p, 0, sizeof *p); p->vtbl = g_vtbl; }
void ngx_param_clear(NgxParam *p) { p->n = 0; }
void ngx_set_ui(NgxParam *p, const char *n, unsigned v) { S_ui(p, n, v); }
void ngx_set_f(NgxParam *p, const char *n, float v) { S_f(p, n, v); }
void ngx_set_ptr(NgxParam *p, const char *n, void *v) { S_ptr(p, n, v); }

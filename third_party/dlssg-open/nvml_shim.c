// dlssg-open native: libnvidia-ml.so.1 shim.
// NVIDIA's NGX core (libnvidia-ngx.so) and the DLSS runtimes dlopen("libnvidia-ml.so.1") and ask it for the GPU
// architecture. With this file's folder first in LD_LIBRARY_PATH they get this shim. It depends on the real library by
// absolute path, so every other NVML symbol resolves there unchanged. Only nvmlDeviceGetArchitecture is answered here.
//
// DLSSG_OPEN_GPU_ARCH=AD100 (or GB200, or an NVML architecture number) is the architecture reported for a GPU older
// than it. Unset: the real answer.
// DLSSG_OPEN_GPU_ARCH_CALLERS restricts the override to callers whose file name starts with one of these; every
// other caller sees the real architecture. Default "libnvidia-ngx.so,libnvidia-ngx-dlssg.so": NGX's core and the
// frame generation runtime. DLSS Super Resolution's runtime then keeps the kernels built for the real GPU.
// "all" applies it to every caller.
//
// (not in upstream) Under Mesa's NVK there is no NVIDIA kernel module, so the real NVML cannot start. With
// DLSSG_OPEN_NVK_ARCH=<the GPU's NVML architecture number> and DLSSG_OPEN_NVK_UUID=<Vulkan's deviceUUID, as NVML prints
// it> the few functions NGX calls are answered here for one GPU, and the real library is not called.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#ifndef REAL_NVML
#define REAL_NVML "/usr/lib/libnvidia-ml.so.1"
#endif

typedef struct nvmlDevice_st* nvmlDevice_t;
typedef int nvmlReturn_t;
typedef unsigned int nvmlDeviceArchitecture_t;
#define NVML_ERROR_FUNCTION_NOT_FOUND 13
#define NVML_ARCH_ADA 8
#define NVML_ARCH_BLACKWELL 10

static void logf_(const char* fmt, ...) {
    static FILE* f;
    static int tried;
    if (!tried) {
        tried = 1;
        const char* p = getenv("DLSSG_OPEN_LOG_PATH");
        if (p && *p) f = fopen(p, "a");
        else if (getenv("DLSSG_OPEN_LOG")) f = stderr;
    }
    if (!f) return;
    va_list ap;
    va_start(ap, fmt);
    fputs("dlssg-open nvml: ", f), vfprintf(f, fmt, ap), fputc('\n', f), fflush(f);
    va_end(ap);
}

static unsigned arch_override(void) {
    static int parsed;
    static unsigned arch;
    if (!parsed) {
        parsed = 1;
        const char* v = getenv("DLSSG_OPEN_GPU_ARCH");
        if (v && *v) {
            if (!strcasecmp(v, "AD100") || !strcasecmp(v, "ADA")) arch = NVML_ARCH_ADA;
            else if (!strcasecmp(v, "GB200") || !strcasecmp(v, "BLACKWELL")) arch = NVML_ARCH_BLACKWELL;
            else arch = (unsigned)atoi(v);
        }
    }
    return arch;
}

// file name (no folder) of the mapped object that holds addr, from /proc/self/maps: NGX loads its runtimes through
// /proc/self/fd paths, so dladdr's name is not the file's
static void caller_name(void* addr, char* out, size_t n) {
    out[0] = 0;
    FILE* f = fopen("/proc/self/maps", "r");
    if (!f) return;
    char line[4352];
    while (fgets(line, sizeof line, f)) {
        unsigned long lo, hi;
        int off = 0;
        if (sscanf(line, "%lx-%lx %*s %*s %*s %*s %n", &lo, &hi, &off) < 2 || !off) continue;
        if ((unsigned long)addr < lo || (unsigned long)addr >= hi) continue;
        char* path = line + off;
        path[strcspn(path, "\n")] = 0;
        const char* base = strrchr(path, '/');
        snprintf(out, n, "%s", base ? base + 1 : path);
        break;
    }
    fclose(f);
}

static int applies_to(void* ret) {
    const char* callers = getenv("DLSSG_OPEN_GPU_ARCH_CALLERS");
    char name[256];
    caller_name(ret, name, sizeof name);
    if (!callers || !*callers) callers = "libnvidia-ngx.so,libnvidia-ngx-dlssg.so";
    if (!strcmp(callers, "all")) {
        logf_("nvmlDeviceGetArchitecture caller: %s (override applies to all callers)", name[0] ? name : "(unknown)");
        return 1;
    }
    int match = 0;
    char list[1024];
    snprintf(list, sizeof list, "%s", callers);
    for (char* save = NULL, *t = strtok_r(list, ",", &save); t && !match; t = strtok_r(NULL, ",", &save))
        match = name[0] && !strncmp(name, t, strlen(t));
    logf_("nvmlDeviceGetArchitecture caller: %s%s", name[0] ? name : "(unknown)", match ? " -> spoofed" : " -> real architecture");
    return match;
}

// ---- Mesa's NVK: the calls NGX makes, answered without the real library ----
#define EXPORT __attribute__((visibility("default")))
#define NVML_ERROR_INVALID_ARGUMENT 2

static unsigned nvk_arch(void) {
    const char* v = getenv("DLSSG_OPEN_NVK_ARCH");
    return v && *v ? (unsigned)atoi(v) : 0;
}

static void* real_fn(const char* name) {
    void* h = dlopen(REAL_NVML, RTLD_LAZY | RTLD_LOCAL);
    return h ? dlsym(h, name) : NULL;
}
#define FORWARD(name, types, ...)                                                     \
    do {                                                                              \
        nvmlReturn_t (*real) types = (nvmlReturn_t(*) types)real_fn(name);            \
        return real ? real(__VA_ARGS__) : NVML_ERROR_FUNCTION_NOT_FOUND;              \
    } while (0)

static int nvk_device;   // (its address is the only device handle given out)

static nvmlReturn_t copy_text(const char* s, char* out, unsigned n) {
    if (!s || !out || strlen(s) + 1 > n) return NVML_ERROR_INVALID_ARGUMENT;
    memcpy(out, s, strlen(s) + 1);
    return 0;
}

EXPORT nvmlReturn_t nvmlInit(void) { if (nvk_arch()) return 0; FORWARD("nvmlInit", (void)); }
EXPORT nvmlReturn_t nvmlInit_v2(void) { if (nvk_arch()) return 0; FORWARD("nvmlInit_v2", (void)); }
EXPORT nvmlReturn_t nvmlInitWithFlags(unsigned flags) { if (nvk_arch()) return 0; FORWARD("nvmlInitWithFlags", (unsigned), flags); }
EXPORT nvmlReturn_t nvmlShutdown(void) { if (nvk_arch()) return 0; FORWARD("nvmlShutdown", (void)); }

static nvmlReturn_t count(unsigned* n, const char* name) {
    if (nvk_arch()) return n ? (*n = 1, 0) : NVML_ERROR_INVALID_ARGUMENT;
    FORWARD(name, (unsigned*), n);
}
EXPORT nvmlReturn_t nvmlDeviceGetCount(unsigned* n) { return count(n, "nvmlDeviceGetCount"); }
EXPORT nvmlReturn_t nvmlDeviceGetCount_v2(unsigned* n) { return count(n, "nvmlDeviceGetCount_v2"); }

static nvmlReturn_t handle(unsigned i, nvmlDevice_t* d, const char* name) {
    if (nvk_arch()) return d && i == 0 ? (*d = (nvmlDevice_t)&nvk_device, 0) : NVML_ERROR_INVALID_ARGUMENT;
    FORWARD(name, (unsigned, nvmlDevice_t*), i, d);
}
EXPORT nvmlReturn_t nvmlDeviceGetHandleByIndex(unsigned i, nvmlDevice_t* d) { return handle(i, d, "nvmlDeviceGetHandleByIndex"); }
EXPORT nvmlReturn_t nvmlDeviceGetHandleByIndex_v2(unsigned i, nvmlDevice_t* d) { return handle(i, d, "nvmlDeviceGetHandleByIndex_v2"); }

EXPORT nvmlReturn_t nvmlDeviceGetUUID(nvmlDevice_t d, char* out, unsigned n) {
    if (nvk_arch()) return copy_text(getenv("DLSSG_OPEN_NVK_UUID"), out, n);
    FORWARD("nvmlDeviceGetUUID", (nvmlDevice_t, char*, unsigned), d, out, n);
}
EXPORT nvmlReturn_t nvmlSystemGetDriverVersion(char* out, unsigned n) {
    const char* v = getenv("DLSSG_OPEN_NVK_DRIVER");
    if (nvk_arch()) return copy_text(v && *v ? v : "595.00", out, n);
    FORWARD("nvmlSystemGetDriverVersion", (char*, unsigned), out, n);
}

// NGX's core also reads one number per GPU through NVML's private table (slot 257 in 595.112), only to tell the
// Blackwell chips apart. 0 is the desktop family. The slot can move between releases, so every slot answers the same.
static nvmlReturn_t nvk_chip(nvmlDevice_t d, unsigned* out) {
    (void)d;
    if (out) *out = 0;
    return 0;
}
EXPORT nvmlReturn_t nvmlInternalGetExportTable(const void** table, const void* id) {
    static void* slots[1024];
    if (!nvk_arch()) FORWARD("nvmlInternalGetExportTable", (const void**, const void*), table, id);
    slots[0] = (void*)sizeof slots;
    for (unsigned i = 1; i < sizeof slots / sizeof *slots; i++) slots[i] = (void*)nvk_chip;
    *table = slots;
    return 0;
}

__attribute__((visibility("default"))) nvmlReturn_t nvmlDeviceGetArchitecture(nvmlDevice_t device, nvmlDeviceArchitecture_t* arch) {
    static nvmlReturn_t (*real)(nvmlDevice_t, nvmlDeviceArchitecture_t*);
    const unsigned nvk = nvk_arch();
    if (nvk && !arch) return NVML_ERROR_INVALID_ARGUMENT;
    if (!nvk && !real) {
        void* h = dlopen(REAL_NVML, RTLD_LAZY | RTLD_LOCAL);
        if (h) *(void**)&real = dlsym(h, "nvmlDeviceGetArchitecture");   /* (POSIX's own form for a function from dlsym) */
        if (!real) return logf_("no nvmlDeviceGetArchitecture in %s", REAL_NVML), NVML_ERROR_FUNCTION_NOT_FOUND;
    }
    nvmlReturn_t r = nvk ? (*arch = nvk, 0) : real(device, arch);
    unsigned want = arch_override();
    if (r == 0 && arch && want && *arch < want && applies_to(__builtin_return_address(0))) {
        logf_("architecture %u reported as %u", *arch, want);
        *arch = want;
    }
    return r;
}

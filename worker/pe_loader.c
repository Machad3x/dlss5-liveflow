#define _GNU_SOURCE
#include "pe_loader.h"
#include <asm/prctl.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
#include <vulkan/vulkan.h>

#define MS __attribute__((ms_abi))
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

static uint8_t *g_img; static size_t g_size; static u32 g_rsrc, g_rsrc_size;
static void *const kProcess = (void *)0x400000;  // stands for the .exe
static void *const kSystemDll = (void *)0x10000; // stands for kernel32 and friends
static void *const kVulkanDll = (void *)0x20000;
enum { ERR_FILE_NOT_FOUND = 2, ERR_MOD_NOT_FOUND = 126, ERR_PROC_NOT_FOUND = 127 };
static u32 g_error;

#define AT(T, p) (*(T *)(p))
static u32 rd32(const void *p) { u32 v; memcpy(&v, p, 4); return v; }
static u16 rd16(const void *p) { u16 v; memcpy(&v, p, 2); return v; }
static bool is_name(const void *p) { return (uintptr_t)p > 0xFFFF; } // else an ordinal / integer id

// ---- small generated stubs: "mov rcx|r11, value; mov rax, target; jmp rax" ----

static void *make_stub(bool r11, const void *value, void *target) {
    static uint8_t *page; static size_t used = 4096;
    if (used + 32 > 4096) {
        page = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (page == MAP_FAILED) { perror("pe_loader: mmap"); _exit(6); }
        used = 0;
    } else mprotect(page, 4096, PROT_READ | PROT_WRITE);
    uint8_t *s = page + used, *p = s; used += 32;
    *p++ = r11 ? 0x49 : 0x48; *p++ = r11 ? 0xBB : 0xB9; memcpy(p, &value, 8); p += 8;
    *p++ = 0x48; *p++ = 0xB8; memcpy(p, &target, 8); p += 8;
    *p++ = 0xFF; *p++ = 0xE0;
    mprotect(page, 4096, PROT_READ | PROT_EXEC);
    return s;
}

// ---- Vulkan: the driver speaks the System V convention, the DLL calls with Microsoft's ----

// r11 = the driver's function, up to 12 integer/pointer arguments (no function the DLL uses takes floats).
void lf_ms_to_sysv(void);
__asm__(
    ".text\n.globl lf_ms_to_sysv\n.hidden lf_ms_to_sysv\n.type lf_ms_to_sysv,@function\nlf_ms_to_sysv:\n"
    "push %rbp\n mov %rsp,%rbp\n push %rdi\n push %rsi\n sub $0xa0,%rsp\n"
    "movaps %xmm6,0x00(%rsp)\n movaps %xmm7,0x10(%rsp)\n movaps %xmm8,0x20(%rsp)\n movaps %xmm9,0x30(%rsp)\n movaps %xmm10,0x40(%rsp)\n"
    "movaps %xmm11,0x50(%rsp)\n movaps %xmm12,0x60(%rsp)\n movaps %xmm13,0x70(%rsp)\n movaps %xmm14,0x80(%rsp)\n movaps %xmm15,0x90(%rsp)\n"
    "push 0x68(%rbp)\n push 0x60(%rbp)\n push 0x58(%rbp)\n push 0x50(%rbp)\n push 0x48(%rbp)\n push 0x40(%rbp)\n"
    "mov %rcx,%rdi\n mov %rdx,%rsi\n mov %r8,%rdx\n mov %r9,%rcx\n mov 0x30(%rbp),%r8\n mov 0x38(%rbp),%r9\n"
    "xor %eax,%eax\n call *%r11\n add $0x30,%rsp\n"
    "movaps 0x00(%rsp),%xmm6\n movaps 0x10(%rsp),%xmm7\n movaps 0x20(%rsp),%xmm8\n movaps 0x30(%rsp),%xmm9\n movaps 0x40(%rsp),%xmm10\n"
    "movaps 0x50(%rsp),%xmm11\n movaps 0x60(%rsp),%xmm12\n movaps 0x70(%rsp),%xmm13\n movaps 0x80(%rsp),%xmm14\n movaps 0x90(%rsp),%xmm15\n"
    "add $0xa0,%rsp\n pop %rsi\n pop %rdi\n pop %rbp\n ret\n.size lf_ms_to_sysv,.-lf_ms_to_sysv\n");

// Linux drivers report no LUID; the DLL refuses a device without one and only compares it with itself.
static MS void vk_properties2(VkPhysicalDevice pd, VkPhysicalDeviceProperties2 *p) {
    vkGetPhysicalDeviceProperties2(pd, p);
    for (VkBaseOutStructure *b = p->pNext; b; b = b->pNext) {
        if (b->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES) {
            VkPhysicalDeviceIDProperties *id = (void *)b;
            if (!id->deviceLUIDValid) { memcpy(id->deviceLUID, id->deviceUUID, VK_LUID_SIZE); id->deviceLUIDValid = VK_TRUE; id->deviceNodeMask = 1; }
        } else if (b->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_PROPERTIES) {
            VkPhysicalDeviceVulkan11Properties *v = (void *)b;
            if (!v->deviceLUIDValid) { memcpy(v->deviceLUID, v->deviceUUID, VK_LUID_SIZE); v->deviceLUIDValid = VK_TRUE; v->deviceNodeMask = 1; }
        }
    }
}

static MS void *vk_instance_proc(VkInstance i, const char *name);
static MS void *vk_device_proc(VkDevice d, const char *name);
static void *vk_ours(const char *name) {
    if (!strcmp(name, "vkGetInstanceProcAddr")) return (void *)vk_instance_proc;
    if (!strcmp(name, "vkGetDeviceProcAddr")) return (void *)vk_device_proc;
    if (!strcmp(name, "vkGetPhysicalDeviceProperties2") || !strcmp(name, "vkGetPhysicalDeviceProperties2KHR")) return (void *)vk_properties2;
    return NULL;
}
static void *vk_wrap(void *fn) {
    static struct { void *fn, *stub; } seen[512]; static int n;
    if (!fn) return NULL;
    for (int i = 0; i < n; i++) if (seen[i].fn == fn) return seen[i].stub;
    void *stub = make_stub(true, fn, (void *)lf_ms_to_sysv);
    if (n < 512) { seen[n].fn = fn; seen[n++].stub = stub; }
    return stub;
}
static MS void *vk_instance_proc(VkInstance i, const char *name) { void *o = vk_ours(name); return o ? o : vk_wrap((void *)vkGetInstanceProcAddr(i, name)); }
static MS void *vk_device_proc(VkDevice d, const char *name) { void *o = vk_ours(name); return o ? o : vk_wrap((void *)vkGetDeviceProcAddr(d, name)); }

// ---- KERNEL32 and friends ----
// The DLL runs on one thread, so its locks and events have nothing to do. An import missing from the
// table below answers 0 and says so in worker.log: the first thing to look at with a new DLL version.

static MS u64 not_implemented(const char *name) { fprintf(stderr, "pe_loader: %s is not implemented\n", name); return 0; }
static MS u64 ret0(void) { return 0; }
static MS u64 ret1(void) { return 1; }
static MS void *same(void *p) { return p; }

static MS u32 k_GetLastError(void) { return g_error; }
static MS void k_SetLastError(u32 e) { g_error = e; }
static MS void *k_HeapAlloc(void *h, u32 flags, size_t n) { (void)h; return flags & 8 ? calloc(1, n ? n : 1) : malloc(n ? n : 1); } // 8: zeroed
static MS int k_HeapFree(void *h, u32 f, void *p) { (void)h; (void)f; free(p); return 1; }
static MS void *k_HeapReAlloc(void *h, u32 f, void *p, size_t n) {
    (void)h;
    const size_t old = malloc_usable_size(p);
    uint8_t *q = realloc(p, n ? n : 1);
    if (q && (f & 8) && n > old) memset(q + old, 0, n - old);
    return q;
}
static MS size_t k_HeapSize(void *h, u32 f, void *p) { (void)h; (void)f; return malloc_usable_size(p); }
static MS void *k_LocalAlloc(u32 f, size_t n) { return f & 0x40 ? calloc(1, n ? n : 1) : malloc(n ? n : 1); }
static MS void *k_LocalFree(void *p) { free(p); return NULL; }

static void *g_slot[1088]; static u32 g_slots; // TLS and FLS indexes share it
static MS u32 k_TlsAlloc(void) { return g_slots < 1088 ? g_slots++ : ~0u; }
static MS void *k_TlsGetValue(u32 i) { g_error = 0; return i < 1088 ? g_slot[i] : NULL; }
static MS int k_TlsSetValue(u32 i, void *v) { if (i >= 1088) return 0; g_slot[i] = v; return 1; }

static MS int k_QueryPerformanceCounter(int64_t *o) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); *o = t.tv_sec * 10000000ll + t.tv_nsec / 100; return 1; }
static MS int k_QueryPerformanceFrequency(int64_t *o) { *o = 10000000; return 1; }
static MS void k_GetSystemTimeAsFileTime(u64 *o) { struct timespec t; clock_gettime(CLOCK_REALTIME, &t); u64 v = (u64)t.tv_sec * 10000000ull + (u64)t.tv_nsec / 100 + 116444736000000000ull; memcpy(o, &v, 8); }
static MS void k_Sleep(u32 ms) { usleep(ms * 1000u); }
static MS u32 k_GetCurrentProcessId(void) { return (u32)getpid(); }
static MS u32 k_GetCurrentThreadId(void) { return (u32)syscall(SYS_gettid); }
static MS void *k_GetCurrentProcess(void) { return (void *)-1; }
static MS void k_ExitProcess(u32 code) { fprintf(stderr, "pe_loader: the DLL ended the process (%u)\n", code); _exit(6); }
static MS int k_TerminateProcess(void *p, u32 code) { (void)p; k_ExitProcess(code); return 0; }
static MS void k_RaiseException(u32 code) { fprintf(stderr, "pe_loader: exception 0x%x inside the DLL\n", code); _exit(6); }
static MS void k_GetStartupInfoW(void *s) { memset(s, 0, 104); u32 n = 104; memcpy(s, &n, 4); }
static MS int k_IsProcessorFeaturePresent(u32 f) { return f != 23; } // 23: fast fail, off so that a failure reaches TerminateProcess

static u16 g_cmd[] = {'n', 'v', 'n', 'g', 'x', '.', 'd', 'l', 'l', '.', 'e', 'x', 'e', 0}, g_env[] = {0, 0};
static MS const char *k_GetCommandLineA(void) { return "nvngx.dll.exe"; }
static MS u16 *k_GetCommandLineW(void) { return g_cmd; }
static MS u16 *k_GetEnvironmentStringsW(void) { return g_env; }

// stdout is the protocol: whatever the DLL prints goes to stderr (worker.log)
static MS void *k_GetStdHandle(u32 n) { return (void *)(intptr_t)(int)n; }
static MS u32 k_GetFileType(void *h) { (void)h; return 2; } // a console
static MS int k_WriteFile(void *h, const void *b, u32 n, u32 *done, void *o) { (void)h; (void)o; fwrite(b, 1, n, stderr); if (done) *done = n; return 1; }
static MS int k_WriteConsoleA(void *h, const void *b, u32 n, u32 *done, void *o) { return k_WriteFile(h, b, n, done, o); }
static MS void k_OutputDebugStringA(const char *s) { fputs(s, stderr); }
static MS void *k_CreateFileW(void) { g_error = ERR_FILE_NOT_FOUND; return (void *)-1; }
static MS u32 k_GetFileAttributesW(void) { g_error = ERR_FILE_NOT_FOUND; return ~0u; }
static MS void *k_FindFirstFileExW(void) { g_error = ERR_FILE_NOT_FOUND; return (void *)-1; }
static MS u32 k_RegOpenKeyExW(void) { return ERR_FILE_NOT_FOUND; }

// Text: the DLL's own names, messages and paths are ASCII; code page 1252 stands for all of them.
static MS u32 k_GetACP(void) { return 1252; }
static MS int k_GetCPInfo(u32 cp, uint8_t *o) { (void)cp; memset(o, 0, 20); o[0] = 1; o[4] = '?'; return 1; }
static MS int k_MultiByteToWideChar(u32 cp, u32 f, const uint8_t *s, int n, u16 *d, int cap) {
    (void)cp; (void)f;
    if (n < 0) n = (int)strlen((const char *)s) + 1;
    if (!cap) return n;
    if (n > cap) { g_error = 122; return 0; }
    for (int i = 0; i < n; i++) d[i] = s[i];
    return n;
}
static MS int k_WideCharToMultiByte(u32 cp, u32 f, const u16 *s, int n, uint8_t *d, int cap, const char *def, int *used) {
    (void)cp; (void)f; (void)def;
    if (used) *used = 0;
    if (n < 0) { n = 0; while (s[n]) n++; n++; }
    if (!cap) return n;
    if (n > cap) { g_error = 122; return 0; }
    for (int i = 0; i < n; i++) d[i] = s[i] < 256 ? (uint8_t)s[i] : '?';
    return n;
}
static MS int k_GetStringTypeW(u32 t, const u16 *s, int n, u16 *o) {
    if (n < 0) { n = 0; while (s[n]) n++; n++; }
    for (int i = 0; i < n; i++) {
        const u16 c = s[i]; u16 v = 0;
        if (t == 1) { // CT_CTYPE1
            if (c >= 'A' && c <= 'Z') v = 0x101; else if (c >= 'a' && c <= 'z') v = 0x102; else if (c >= '0' && c <= '9') v = 0x4;
            else if (c == ' ') v = 0x48; else if (c >= 9 && c <= 13) v = 0x28; else if (c < 32 || c == 127) v = 0x20; else if (c < 127) v = 0x10;
            if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f')) v |= 0x80;
        }
        o[i] = v;
    }
    return 1;
}
static int map_string(u32 flags, const u16 *s, int n, u16 *d, int cap) {
    if (n < 0) { n = 0; while (s[n]) n++; n++; }
    if (!cap) return n;
    if (n > cap) { g_error = 122; return 0; }
    for (int i = 0; i < n; i++) {
        u16 c = s[i];
        if ((flags & 0x100) && c >= 'A' && c <= 'Z') c += 32; // LCMAP_LOWERCASE
        if ((flags & 0x200) && c >= 'a' && c <= 'z') c -= 32; // LCMAP_UPPERCASE
        d[i] = c;
    }
    return n;
}
static MS int k_LCMapStringEx(const u16 *l, u32 f, const u16 *s, int n, u16 *d, int cap) { (void)l; return map_string(f, s, n, d, cap); }
static MS int k_LCMapStringW(u32 l, u32 f, const u16 *s, int n, u16 *d, int cap) { (void)l; return map_string(f, s, n, d, cap); }

// Modules. The network refuses a caller whose file name does not contain "nvngx.dll".
static const char *module_path(void *m) { return m == g_img ? "C:\\nvngx_dlssnr.dll" : "C:\\nvngx.dll.exe"; }
static MS u32 k_GetModuleFileNameA(void *m, char *o, u32 cap) { snprintf(o, cap, "%s", module_path(m)); return (u32)strlen(o); }
static MS u32 k_GetModuleFileNameW(void *m, u16 *o, u32 cap) {
    const char *s = module_path(m); u32 i = 0;
    if (!cap) return 0;
    for (; s[i] && i + 1 < cap; i++) o[i] = (uint8_t)s[i];
    o[i] = 0; return i;
}
static MS void *k_GetModuleHandle(const void *name) { return name ? kSystemDll : kProcess; }
static MS int k_GetModuleHandleEx(u32 flags, const void *who, void **o) { // 4: by an address inside it
    const uint8_t *p = who;
    *o = (flags & 4) && p >= g_img && p < g_img + g_size ? (void *)g_img : who && !(flags & 4) ? kSystemDll : kProcess;
    return 1;
}
static MS void *k_LoadLibraryW(const u16 *w) {
    char n[260]; int i = 0;
    for (; w[i] && i < 259; i++) n[i] = (char)w[i];
    n[i] = 0;
    if (strcasestr(n, "vulkan-1")) return kVulkanDll;
    g_error = ERR_MOD_NOT_FOUND; // nvapi64, dxgi, the signature check's DLLs...: absent, as under a plain Wine
    return NULL;
}
static MS void *k_GetProcAddress(void *m, const char *name) {
    void *f = NULL;
    if (m == kVulkanDll && is_name(name) && !(f = vk_ours(name))) f = vk_wrap(dlsym(RTLD_DEFAULT, name));
    if (!f) g_error = ERR_PROC_NOT_FOUND;
    return f;
}

// Resources: the network's weights live there. An "HRSRC" is the address of its data entry.
static u32 res_find(u32 dir, const char *id) { // id NULL: the first entry (any language)
    const uint8_t *r = g_img + g_rsrc;
    if (dir + 16 > g_rsrc_size) return 0;
    const u32 n = rd16(r + dir + 12) + rd16(r + dir + 14);
    if (dir + 16 + n * 8 > g_rsrc_size) return 0;
    for (u32 i = 0; i < n; i++) {
        const uint8_t *e = r + dir + 16 + i * 8; const u32 key = rd32(e);
        bool hit = !id;
        if (id && is_name(id) && (key >> 31) && (key & 0x7FFFFFFF) + 2 <= g_rsrc_size) {
            const uint8_t *s = r + (key & 0x7FFFFFFF); const u32 len = rd16(s);
            hit = strlen(id) == len;
            for (u32 k = 0; hit && k < len; k++) hit = rd16(s + 2 + 2 * k) == (uint8_t)id[k];
        } else if (id && !is_name(id)) hit = key == (u32)(uintptr_t)id;
        if (hit) return rd32(e + 4);
    }
    return 0;
}
static MS void *k_FindResourceA(void *m, const char *name, const char *type) {
    (void)m;
    u32 e = g_rsrc ? res_find(0, type) : 0;
    if (e >> 31) e = res_find(e & 0x7FFFFFFF, name); else e = 0;
    if (e >> 31) e = res_find(e & 0x7FFFFFFF, NULL);
    if (!e || (e >> 31) || e + 16 > g_rsrc_size) { g_error = 1814; return NULL; }
    return g_img + g_rsrc + e;
}
static MS void *k_LoadResource(void *m, const uint8_t *e) { (void)m; return e ? g_img + rd32(e) : NULL; }
static MS u32 k_SizeofResource(void *m, const uint8_t *e) { (void)m; return e ? rd32(e + 4) : 0; }

static const struct { const char *name; void *fn; } kImports[] = {
#define K(n) {#n, (void *)k_##n}
#define R(n, f) {#n, (void *)(f)}
    K(GetLastError), K(SetLastError), K(HeapAlloc), K(HeapFree), K(HeapReAlloc), K(HeapSize), R(GetProcessHeap, ret1), K(LocalAlloc), K(LocalFree),
    K(TlsAlloc), K(TlsGetValue), K(TlsSetValue), R(TlsFree, ret1), R(FlsAlloc, k_TlsAlloc), R(FlsGetValue, k_TlsGetValue), R(FlsSetValue, k_TlsSetValue), R(FlsFree, ret1),
    R(InitializeCriticalSectionEx, ret1), R(InitializeCriticalSectionAndSpinCount, ret1), R(EnterCriticalSection, ret0), R(LeaveCriticalSection, ret0),
    R(DeleteCriticalSection, ret0), R(TryEnterCriticalSection, ret1), R(InitializeSRWLock, ret0), R(AcquireSRWLockExclusive, ret0), R(ReleaseSRWLockExclusive, ret0),
    R(CreateEventW, ret1), R(SetEvent, ret1), R(ResetEvent, ret1), R(WaitForSingleObjectEx, ret0), R(CloseHandle, ret1),
    R(InitializeSListHead, ret0), R(InterlockedFlushSList, ret0), R(EncodePointer, same), R(DecodePointer, same),
    K(QueryPerformanceCounter), K(QueryPerformanceFrequency), K(GetSystemTimeAsFileTime), K(Sleep),
    K(GetCurrentProcessId), K(GetCurrentThreadId), K(GetCurrentProcess), K(ExitProcess), K(TerminateProcess), K(RaiseException),
    R(IsDebuggerPresent, ret0), R(SetUnhandledExceptionFilter, ret0), R(UnhandledExceptionFilter, ret0), K(IsProcessorFeaturePresent),
    K(GetStartupInfoW), K(GetCommandLineA), K(GetCommandLineW), K(GetEnvironmentStringsW), R(FreeEnvironmentStringsW, ret1), R(SetEnvironmentVariableW, ret1),
    K(GetStdHandle), R(SetStdHandle, ret1), K(GetFileType), K(WriteFile), K(WriteConsoleA), R(FlushFileBuffers, ret1), R(GetConsoleMode, ret0), R(GetConsoleWindow, ret0),
    K(OutputDebugStringA), R(OutputDebugStringW, ret0), K(CreateFileW), K(GetFileAttributesW), K(FindFirstFileExW), R(FindNextFileW, ret0), R(FindClose, ret1), K(RegOpenKeyExW), R(RegCloseKey, ret0),
    K(GetACP), R(GetOEMCP, k_GetACP), R(IsValidCodePage, ret1), K(GetCPInfo), K(MultiByteToWideChar), K(WideCharToMultiByte), K(GetStringTypeW), K(LCMapStringEx), K(LCMapStringW),
    R(VerSetConditionMask, ret1), R(VerifyVersionInfoW, ret1), // "is this Windows new enough": yes
    K(GetModuleFileNameA), K(GetModuleFileNameW), R(GetModuleHandleA, k_GetModuleHandle), R(GetModuleHandleW, k_GetModuleHandle),
    R(GetModuleHandleExA, k_GetModuleHandleEx), R(GetModuleHandleExW, k_GetModuleHandleEx), K(LoadLibraryW), R(LoadLibraryExW, k_LoadLibraryW), R(FreeLibrary, ret1), K(GetProcAddress),
    K(FindResourceA), K(LoadResource), R(LockResource, same), K(SizeofResource),
};
static void *import_fn(const char *name) {
    for (size_t i = 0; i < sizeof kImports / sizeof *kImports; i++) if (!strcmp(kImports[i].name, name)) return kImports[i].fn;
    return make_stub(false, name, (void *)not_implemented);
}

// ---- the image ----

static bool inside(u64 rva, u64 n) { return rva <= g_size && n <= g_size - rva; }
static const uint8_t *nt_headers(void) { return g_img + rd32(g_img + 0x3C); }
static u32 dir_rva(int i) { return rd32(nt_headers() + 0x88 + i * 8); }
static u32 dir_size(int i) { return rd32(nt_headers() + 0x8C + i * 8); }

static bool map_image(int fd) {
    uint8_t h[4096]; struct stat st;
    if (pread(fd, h, sizeof h, 0) != sizeof h || fstat(fd, &st) != 0 || h[0] != 'M' || h[1] != 'Z') return false;
    const u32 pe = rd32(h + 0x3C);
    if (pe > sizeof h - 0x108 || rd32(h + pe) != 0x4550 || rd16(h + pe + 4) != 0x8664 || rd16(h + pe + 24) != 0x20B) return false; // PE32+, x64
    const u32 sections = rd16(h + pe + 6), table = pe + 24 + rd16(h + pe + 20);
    if (table + sections * 40 > sizeof h) return false;
    g_size = rd32(h + pe + 0x50);
    if (g_size < sizeof h) return false;
    g_img = mmap(NULL, g_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (g_img == MAP_FAILED) { g_img = NULL; return false; }
    memcpy(g_img, h, sizeof h);
    for (u32 i = 0; i < sections; i++) {
        const uint8_t *s = h + table + i * 40;
        u64 va = rd32(s + 12), n = rd32(s + 16), off = rd32(s + 20); const u32 vsize = rd32(s + 8);
        if (vsize && n > vsize) n = vsize;
        if (!inside(va, n) || off + n > (u64)st.st_size) return false;
        while (n) {
            const ssize_t r = pread(fd, g_img + va, n, (off_t)off);
            if (r <= 0) return false;
            va += (u64)r; off += (u64)r; n -= (u64)r;
        }
    }
    return true;
}

static bool relocate(void) {
    u64 base; memcpy(&base, nt_headers() + 0x30, 8);
    const u64 delta = (u64)(uintptr_t)g_img - base;
    u64 at = dir_rva(5); const u64 end = at + dir_size(5);
    if (!inside(at, dir_size(5))) return false;
    while (at + 8 <= end) {
        const u32 page = rd32(g_img + at), n = rd32(g_img + at + 4);
        if (n < 8 || at + n > end) break;
        for (u32 k = 8; k + 2 <= n; k += 2) {
            const u16 e = rd16(g_img + at + k); const u64 where = (u64)page + (e & 0xFFF);
            if (e >> 12 == 0) continue; // padding
            if (e >> 12 != 10 || !inside(where, 8)) return false; // DIR64 is the only kind on x64
            u64 v; memcpy(&v, g_img + where, 8); v += delta; memcpy(g_img + where, &v, 8);
        }
        at += n;
    }
    return true;
}

static bool bind_imports(void) {
    if (!dir_size(1)) return true;
    for (u64 d = dir_rva(1); inside(d, 20) && rd32(g_img + d + 12); d += 20) {
        for (u64 t = rd32(g_img + d + 16); inside(t, 8); t += 8) {
            u64 v; memcpy(&v, g_img + t, 8);
            if (!v) break;
            if (v >> 63 || !inside(v, 3)) return false; // by ordinal: the DLL has none
            void *f = import_fn((const char *)g_img + v + 2);
            memcpy(g_img + t, &f, 8);
        }
    }
    return true;
}

// The thread block Windows code reaches through GS, which Linux leaves free on x86-64: the stack limits,
// itself, the thread variables' array and the process block.
static void *g_tls_data;
static bool make_thread_block(void) {
    uint8_t *teb = calloc(1, 0x2000), *peb = calloc(1, 0x1000); void **tls = calloc(64, sizeof *tls);
    if (!teb || !peb || !tls) return false;
    AT(void *, peb + 0x10) = kProcess;
    AT(void *, peb + 0x18) = calloc(1, 0x100);  // Ldr
    AT(void *, peb + 0x20) = calloc(1, 0x1000); // ProcessParameters
    AT(u64, teb + 0x08) = ~0ull;                // stack base; the limit stays 0, so no stack probing
    AT(void *, teb + 0x30) = teb; AT(void *, teb + 0x58) = tls; AT(void *, teb + 0x60) = peb;
    if (dir_size(9)) {
        const uint8_t *d = g_img + dir_rva(9); u64 from, to, index;
        memcpy(&from, d, 8); memcpy(&to, d + 8, 8); memcpy(&index, d + 16, 8);
        const u64 lo = (u64)(uintptr_t)g_img;
        if (to < from || !inside(from - lo, to - from) || !inside(index - lo, 4)) return false;
        g_tls_data = aligned_alloc(64, (to - from + rd32(d + 32) + 127) & ~63ull);
        if (!g_tls_data) return false;
        memset(g_tls_data, 0, (to - from + rd32(d + 32) + 127) & ~63ull);
        memcpy(g_tls_data, (void *)(uintptr_t)from, to - from);
        AT(u32, (uintptr_t)index) = 0; tls[0] = g_tls_data;
    }
    return syscall(SYS_arch_prctl, ARCH_SET_GS, teb) == 0;
}

static bool protect_code(void) {
    const uint8_t *nt = nt_headers(), *s = nt + 24 + rd16(nt + 20);
    for (u32 i = 0; i < rd16(nt + 6); i++, s += 40)
        if ((rd32(s + 36) & 0x20000000) && mprotect(g_img + rd32(s + 12), (rd32(s + 8) + 4095u) & ~4095u, PROT_READ | PROT_EXEC) != 0) return false;
    return true;
}

void *pe_load(const char *path) {
    if (g_img) return NULL; // one per process
    const int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) { perror("pe_loader: open"); return NULL; }
    const bool mapped = map_image(fd);
    close(fd);
    g_rsrc = mapped ? dir_rva(2) : 0; g_rsrc_size = mapped ? dir_size(2) : 0;
    if (!mapped || !inside(g_rsrc, g_rsrc_size) || !relocate() || !bind_imports() || !make_thread_block() || !protect_code()) {
        fprintf(stderr, "pe_loader: %s is not a 64-bit DLL this process can load\n", path);
        return NULL;
    }
    MS int (*entry)(void *, u32, void *) = (void *)(g_img + rd32(nt_headers() + 0x28));
    if (rd32(nt_headers() + 0x28) && !entry(g_img, 1, NULL)) { fprintf(stderr, "pe_loader: the DLL refused to start\n"); return NULL; }
    return g_img;
}

void *pe_sym(void *dll, const char *name) {
    if (!dll || dll != g_img || !inside(dir_rva(0), 40) || !dir_size(0)) return NULL;
    const uint8_t *e = g_img + dir_rva(0);
    const u32 n = rd32(e + 24), fns = rd32(e + 28), names = rd32(e + 32), ords = rd32(e + 36);
    if (!inside(names, n * 4ull) || !inside(ords, n * 2ull)) return NULL;
    for (u32 i = 0; i < n; i++) {
        const u32 s = rd32(g_img + names + i * 4), f = fns + rd16(g_img + ords + i * 2) * 4u;
        if (inside(s, 1) && !strcmp((const char *)g_img + s, name)) return inside(f, 4) ? g_img + rd32(g_img + f) : NULL;
    }
    return NULL;
}

uint8_t *pe_code(void *dll, size_t *size) {
    (void)dll;
    const uint8_t *nt = nt_headers(), *s = nt + 24 + rd16(nt + 20);
    for (u32 i = 0; i < rd16(nt + 6); i++, s += 40)
        if (rd32(s + 36) & 0x20000000) { *size = rd32(s + 8); return g_img + rd32(s + 12); }
    *size = 0; return g_img;
}

bool pe_patch(uint8_t *at, const void *bytes, size_t n) {
    uint8_t *page = (uint8_t *)((uintptr_t)at & ~4095ull); const size_t len = (size_t)(at + n - page);
    if (mprotect(page, len, PROT_READ | PROT_WRITE) != 0) return false;
    memcpy(at, bytes, n);
    return mprotect(page, len, PROT_READ | PROT_EXEC) == 0;
}

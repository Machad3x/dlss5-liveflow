// The DLL test_pe_loader.c loads: what the network's DLL needs from a loader, in small.
#include <windows.h>
#define API __declspec(dllexport)

static int g_value = 41, *g_ptr = &g_value; // g_ptr needs a base relocation
static DWORD g_attached;

API int fx_relocated(void) { return ++*g_ptr; }
API int fx_attached(void) { return (int)g_attached; }
API int fx_heap(void) {
    char *p = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 64); int sum = 0;
    for (int i = 0; i < 64; i++) sum += p[i];
    HeapFree(GetProcessHeap(), 0, p);
    return sum;
}
API int fx_caller_name(char *out, int cap) { return (int)GetModuleFileNameA(NULL, out, (DWORD)cap); }
API int fx_missing_import(void) { return (int)GetTickCount(); } // not in the loader's table: 0
API int fx_teb(void) { void *t; __asm__("movq %%gs:0x30, %0" : "=r"(t)); return t != NULL; }

typedef void (*Fn)(void);
typedef Fn (*Gipa)(void *, const char *);
API int fx_vulkan_version(unsigned *v) { // through LoadLibrary, GetProcAddress and the calling-convention bridge
    HMODULE m = LoadLibraryW(L"vulkan-1.dll");
    Gipa gipa = m ? (Gipa)(void *)GetProcAddress(m, "vkGetInstanceProcAddr") : NULL;
    int (*ver)(unsigned *) = gipa ? (int (*)(unsigned *))(void *)gipa(NULL, "vkEnumerateInstanceVersion") : NULL;
    return ver ? ver(v) : -1;
}
API int fx_patch_me(void) { return 7; }

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r) { (void)h; (void)r; if (why == DLL_PROCESS_ATTACH) g_attached = 1; return TRUE; }

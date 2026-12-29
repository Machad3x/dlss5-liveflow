#include "arch_override.h"
#include "arch_scan.h"
#include <windows.h>

static uintptr_t g_at; static unsigned g_arch;

static LONG CALLBACK on_single_step(EXCEPTION_POINTERS *ep) {
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP || ep->ContextRecord->Rip != g_at)
        return EXCEPTION_CONTINUE_SEARCH;
    ep->ContextRecord->Rax = g_arch;
    ep->ContextRecord->EFlags |= 0x10000; // resume flag: step over the breakpoint
    return EXCEPTION_CONTINUE_EXECUTION;
}

bool arch_override_arm(void *dll, unsigned arch) {
    const uint8_t *img = (const uint8_t *)dll;
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(img + ((const IMAGE_DOS_HEADER *)img)->e_lfanew);
    size_t call, after;
    if (find_arch_check(img, nt->OptionalHeader.SizeOfImage, &call, &after) != 1) return false;
    g_at = (uintptr_t)img + after; g_arch = arch;
    static bool handler;
    if (!handler) { AddVectoredExceptionHandler(1, on_single_step); handler = true; }
    CONTEXT c = {0}; c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    c.Dr0 = g_at; c.Dr7 = 0x1; // local enable Dr0, execute breakpoint
    return SetThreadContext(GetCurrentThread(), &c);
}

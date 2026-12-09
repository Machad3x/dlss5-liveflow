#pragma once
#include <stddef.h>
#include <stdint.h>

// Finds "call [rip+X]; lea ecx,[rax-0x140]; cmp ecx,0x70" - the GPU-architecture switch inside
// nvngx_dlssnr.dll. Returns the number of matches; when exactly 1, *call_off is the FF 15 and
// *after_off the instruction right after the call (where RAX holds the architecture).
int find_arch_check(const uint8_t *img, size_t size, size_t *call_off, size_t *after_off);

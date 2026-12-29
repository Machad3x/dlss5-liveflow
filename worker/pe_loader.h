#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// A Windows x64 DLL inside a Linux process, without Wine: enough of the loader and of KERNEL32 for
// nvngx_dlssnr.dll, which reaches the GPU only through vulkan-1.dll. Limits: one DLL per process, called
// from the thread that loaded it; a C++ exception thrown inside it ends the process.
void *pe_load(const char *path); // NULL (reason on stderr) when it is not such a DLL or refuses to start
void *pe_sym(void *dll, const char *name); // an export; call it as ms_abi
uint8_t *pe_code(void *dll, size_t *size); // its code section
bool pe_patch(uint8_t *at, const void *bytes, size_t n); // writes over code, which is otherwise read-only

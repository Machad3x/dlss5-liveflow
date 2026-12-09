#pragma once
#include <stdbool.h>
#include <windows.h>

// Under Wine the DLL reads a wrong GPU architecture (0xE0) and refuses the card. Arms a hardware
// breakpoint on the calling thread at the instruction after the architecture query and replaces
// the value with `arch`. Fails when the byte pattern is not found exactly once.
bool arch_override_arm(HMODULE dll, unsigned arch);

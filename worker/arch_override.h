#pragma once
#include <stdbool.h>

// Without NVAPI the DLL reads a wrong GPU architecture (0xE0) and refuses the card: this gives it `arch`.
// Under Wine, with a hardware breakpoint on the calling thread at the instruction after the query; in the
// Linux build, by writing the value over the query in the loaded copy (the file is never changed).
// Fails when the byte pattern is not found exactly once.
bool arch_override_arm(void *dll, unsigned arch);

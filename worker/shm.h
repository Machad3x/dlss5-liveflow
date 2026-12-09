#pragma once
#include <stddef.h>

// Maps the app's shared-memory file. `unix_path` is the Linux path (e.g. /dev/shm/dlss5-lf-123),
// reached through Wine's Z: drive. Returns NULL on failure.
void *shm_map(const char *unix_path, size_t size);

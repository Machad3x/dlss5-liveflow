// Native test of the architecture-check byte scanner used by the Wine worker.
#include "arch_scan.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static const uint8_t PAT[] = {0xFF, 0x15, 1, 2, 3, 4, 0x8D, 0x88, 0xC0, 0xFE, 0xFF, 0xFF, 0x83, 0xF9, 0x70};

int main(void) {
    uint8_t buf[64]; size_t call = 0, after = 0;
    memset(buf, 0x90, sizeof buf); memcpy(buf + 10, PAT, sizeof PAT);
    assert(find_arch_check(buf, sizeof buf, &call, &after) == 1);
    assert(call == 10 && after == 16);

    memset(buf, 0x90, sizeof buf);
    assert(find_arch_check(buf, sizeof buf, &call, &after) == 0);

    memcpy(buf + 2, PAT, sizeof PAT); memcpy(buf + 30, PAT, sizeof PAT);
    assert(find_arch_check(buf, sizeof buf, &call, &after) == 2);

    memset(buf, 0x90, sizeof buf); memcpy(buf + 10, PAT + 6, sizeof PAT - 6); // no FF 15 prefix
    assert(find_arch_check(buf, sizeof buf, &call, &after) == 0);
    puts("arch_scan OK");
    return 0;
}

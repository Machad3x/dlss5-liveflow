#include "arch_scan.h"
#include <string.h>

int find_arch_check(const uint8_t *img, size_t size, size_t *call_off, size_t *after_off) {
    static const uint8_t pat[] = {0x8D, 0x88, 0xC0, 0xFE, 0xFF, 0xFF, 0x83, 0xF9, 0x70};
    int hits = 0;
    for (size_t i = 6; i + sizeof pat <= size; i++) {
        if (img[i - 6] != 0xFF || img[i - 5] != 0x15 || memcmp(img + i, pat, sizeof pat) != 0) continue;
        if (++hits == 1) { *call_off = i - 6; *after_off = i; }
    }
    return hits;
}

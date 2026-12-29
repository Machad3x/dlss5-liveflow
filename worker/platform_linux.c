#include "platform.h"
#include "arch_override.h"
#include "arch_scan.h"
#include "ngx_sr.h"
#include "pe_loader.h"
#include "shm.h"
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

void *dll_open(const char *path) { return pe_load(path); }
void *dll_sym(void *dll, const char *name) { return pe_sym(dll, name); }
// The loader opens no files for the DLL, so any name does.
void ngx_data_dir(NgxWchar *out, size_t cap) { static const char p[] = "C:\\"; for (size_t i = 0; i < sizeof p && i < cap; i++) out[i] = (NgxWchar)p[i]; }
double now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
void binary_stdio(void) {}

void *shm_map(const char *unix_path, size_t size) {
    const int fd = open(unix_path, O_RDWR | O_CLOEXEC);
    if (fd < 0) return NULL;
    void *p = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    return p == MAP_FAILED ? NULL : p;
}

// The loaded copy is ours: the architecture query becomes "mov eax, arch; nop". The file stays as it is.
bool arch_override_arm(void *dll, unsigned arch) {
    size_t size, call, after;
    uint8_t *code = pe_code(dll, &size);
    if (find_arch_check(code, size, &call, &after) != 1) return false;
    uint8_t mov[6] = {0xB8, 0, 0, 0, 0, 0x90};
    memcpy(mov + 1, &arch, 4);
    return pe_patch(code + call, mov, sizeof mov);
}

#ifndef LF_HAVE_SR // built without NVIDIA's NGX SDK: the app starts the Wine build when DLSS SR is on
NgxSr *ngx_sr_open(VkCtx *vk, char *err, int errlen) { (void)vk; snprintf(err, (size_t)errlen, "sr-init"); return NULL; }
bool ngx_sr_prepare(NgxSr *s, uint32_t w, uint32_t h, uint32_t ow, uint32_t oh) { (void)s; (void)w; (void)h; (void)ow; (void)oh; return false; }
bool ngx_sr_record(NgxSr *s, VkCommandBuffer cb, VkTex *in, VkTex *mvec, LfJitter j, bool reset) { (void)s; (void)cb; (void)in; (void)mvec; (void)j; (void)reset; return false; }
VkTex *ngx_sr_out(NgxSr *s) { (void)s; return NULL; }
#endif

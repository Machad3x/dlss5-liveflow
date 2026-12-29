// Test double for nvngx.dll.exe --serve: same protocol, inverts RGB instead of running the network.
// Usage: fake_worker [--crash-after N | --subtle] <shm-path>   (--subtle: a small change, like the real network's)
#include "lf_protocol.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

static bool rd(void *m) { return std::fread(m, 64, 1, stdin) == 1; }
static void wr(const void *m) { std::fwrite(m, 64, 1, stdout); std::fflush(stdout); }

int main(int argc, char **argv) {
    int crashAfter = -1;
    if (argc == 4 && !std::strcmp(argv[1], "--crash-after")) crashAfter = std::atoi(argv[2]);
    const bool subtle = argc == 3 && !std::strcmp(argv[1], "--subtle");
    LfHello h;
    if (!rd(&h) || h.type != LF_HELLO) return 2;
    const size_t size = lf_shm_bytes(h.max_w, h.max_h);
    const int fd = open(argv[argc - 1], O_RDWR);
    auto *shm = static_cast<uint8_t *>(mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
    if (shm == MAP_FAILED) return 3;
    wr(&h);
    for (int done = 0;; done++) {
        if (done == crashAfter) return 4;
        LfMsgHeader m;
        if (!rd(&m) || m.type == LF_QUIT) return 0;
        const auto *f = reinterpret_cast<const LfFrame *>(&m);
        const uint8_t *in = shm + lf_color_off(f->slot, h.max_w, h.max_h);
        uint8_t *out = shm + lf_out_off(f->slot, h.max_w, h.max_h);
        for (size_t i = 0; i < size_t(f->w) * f->h * 4; i++) out[i] = (i % 4 == 3) ? in[i] : subtle ? uint8_t(in[i] ^ 4) : uint8_t(255 - in[i]);
        const uint32_t ow = f->out_w ? f->out_w : f->w, oh = f->out_h ? f->out_h : f->h;
        if (size_t(ow) * oh > size_t(f->w) * f->h) std::memset(out, 128, size_t(ow) * oh * 4); // "upscaled": grey
        LfDone d{LF_DONE, f->seq, f->slot, 1.5f, {}};
        wr(&d);
    }
}

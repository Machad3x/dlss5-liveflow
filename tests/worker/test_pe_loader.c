// worker/pe_loader.c against a real Windows DLL (pe_fixture.c, built by mingw). No Wine, no GPU.
#include "pe_loader.h"
#include <stdio.h>
#include <string.h>
#define MS __attribute__((ms_abi))
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

int main(int argc, char **argv) {
    CHECK(argc == 2);
    CHECK(!pe_load(argv[0])); // an ELF, not a DLL
    CHECK(!pe_load("/nonexistent"));
    void *d = pe_load(argv[1]);
    CHECK(d);
    CHECK(!pe_sym(d, "nothing"));
#define FN(ret, name, ...) MS ret (*name)(__VA_ARGS__) = (MS ret (*)(__VA_ARGS__))pe_sym(d, #name); CHECK(name)
    FN(int, fx_attached, void); CHECK(fx_attached() == 1);
    FN(int, fx_relocated, void); CHECK(fx_relocated() == 42);
    FN(int, fx_heap, void); CHECK(fx_heap() == 0);
    FN(int, fx_teb, void); CHECK(fx_teb() == 1);
    FN(int, fx_missing_import, void); CHECK(fx_missing_import() == 0);
    char name[64]; FN(int, fx_caller_name, char *, int); CHECK(fx_caller_name(name, 64) > 0 && strstr(name, "nvngx.dll"));
    unsigned v = 0; FN(int, fx_vulkan_version, unsigned *); CHECK(fx_vulkan_version(&v) == 0 && v >> 22 >= 1);
    FN(int, fx_patch_me, void);
    const uint8_t mov9[6] = {0xB8, 9, 0, 0, 0, 0xC3}; // mov eax, 9; ret
    CHECK(pe_patch((uint8_t *)(void *)fx_patch_me, mov9, 6) && fx_patch_me() == 9);
    size_t n; const uint8_t *code = pe_code(d, &n);
    CHECK((uint8_t *)(void *)fx_patch_me > code && (uint8_t *)(void *)fx_patch_me < code + n);
    puts("ok");
    return 0;
}

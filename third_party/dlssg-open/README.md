# dlssg-open (vendored)

From https://github.com/dniminenn/dlssg-open (MIT, see LICENSE), commit in `UPSTREAM`. Only the native parts:

- `nvml_shim.c`: a `libnvidia-ml.so.1` that reports a newer GPU architecture to NVIDIA's NGX, so DLSS Frame
  Generation is offered on RTX 20/30 cards.
- `cubin_layer.cpp` + `VkLayer_dlssg_open.json`: a Vulkan layer that hands NGX's kernels the variants built for
  the real GPU.

Built by `cmake/dlssg_open.cmake`; the app turns them on at start on RTX 20/30 cards (`src/DlssgOpen.cpp`).
No NVIDIA code is in these files.

Changed here, for Mesa's NVK: the shim answers NGX's NVML calls when NVIDIA's kernel module is not there, and the layer
builds NGX's PTX with `ptxas`, because NVK has no PTX compiler.

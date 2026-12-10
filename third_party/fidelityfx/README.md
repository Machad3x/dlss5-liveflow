# AMD FidelityFX SDK v1.1.4 (vendored subset)

From https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK, tag `v1.1.4` (MIT, see LICENSE.txt). Only frame
interpolation, optical flow, the Vulkan backend and their shared code — FSR 3.1 frame generation, used by the app's
"AMD FSR 3.1 FG" generator (`src/FsrFg.cpp`). Built by `cmake/fidelityfx.cmake`.

`shaders/` holds the SPIR-V permutation headers generated from the SDK's GLSL shaders with AMD's FidelityFX_SC
(a Windows tool, run under Wine): `shaders/compile.sh <sdk>/sdk <out>` regenerates them.

Changes for Linux (the SDK only builds on Windows):
- `linux_compat.h`, force-included: `_countof`, `sprintf_s`, `swprintf_s`, `wcscpy_s`, `strcpy_s`, `OutputDebugString`.
- `src/shared/ffx_message.cpp`: the non-Windows branch did not compile; it now calls the callback or prints.
- `include/FidelityFX/host/ffx_frameinterpolation.h`, `ffx_opticalflow.h`: context sizes doubled (`wchar_t` is 4 bytes
  on Linux, so the private context outgrew the public one).
- `src/backends/vk/ffx_vk.cpp`: the scratch arrays are 64-byte aligned (they were packed at 4 bytes, which crashed
  on aligned SSE stores at -O2).

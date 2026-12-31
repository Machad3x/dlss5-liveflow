# How it works

**English** · [Português (Brasil)](how-it-works.pt-BR.md) · [中文](how-it-works.zh-CN.md)

[← Back to the README](../README.md)

What happens inside the app and what was measured. To use the app, the README is enough.

## Super Resolution

As in a game, each frame is downscaled at a different sub-pixel spot (Halton jitter) and SR combines the
frames to rebuild the detail. Against DLSS 5 at full resolution (1280x720, 40 frames):

| Resolution | Stretched | DLSS SR |
|---|---|---|
| 50% | 29.6 dB | 35.4 dB |
| 58% | 30.1 dB | 33.3 dB |
| 67% | 31.7 dB | 35.3 dB |

## Frame generation (FLOW MFG)

Per pair of real frames:

1. **Motion** ([`shaders/flow_est.comp`](../shaders/flow_est.comp)): a pyramid up to 800x450, a candidate search at each level
   (neighbours, the previous pair, nudges), sub-pixel refinement, both directions with a round-trip test.
   Where the round trip fails (something being covered or uncovered), the motion comes from the nearest
   similar area that passes. The result is upsampled to the frame's size guided by the image edges.
2. **In-between frames** ([`shaders/mfg.comp`](../shaders/mfg.comp)): both frames' motion is splatted to time t; where two points
   land on the same pixel the better match wins. A surface seen in both frames is taken from both; one seen
   in only one (covered or uncovered) is taken from that one alone, never a blend of the two, which is what
   makes double trails. Pixels still for several frames (HUD) stay as in the real frame.

Quality (PSNR of the generated frame against the real middle frame, 7 clips of a 60 FPS video halved to 30):
x2 43.9 dB, x4 41.7 dB; a fast synthetic object with a HUD 42.9 dB (HUD 78 dB). Cost of x2
(`build/manual_fg_bench`, RTX 3080 Ti): 2560x1440 ~17 ms, 3840x2160 ~39 ms.

### NVIDIA DLSS FG (optional)

The Generator list also offers NVIDIA's DLSS Frame Generation (the native Linux runtime, downloaded from
NVIDIA's DLSS SDK on first use, ~7 MB). It gets no motion data from the game here (only the captured image),
so it relies on its own optical flow: on the same clips x2 43.8 dB, x4 41.0 dB, but the fast synthetic object
30.1 dB and the HUD 45 dB — FLOW MFG stays the default.

RTX 40/50 run it as NVIDIA ships it. On RTX 20/30 it uses [dlssg-open](https://github.com/dniminenn/dlssg-open)
(MIT, [`third_party/dlssg-open`](../third_party/dlssg-open)): the app restarts itself once with its NVML shim and Vulkan layer on, which also
allows up to x6. Building needs network once: CMake fetches NVIDIA's NGX SDK headers and `libnvsdk_ngx.a` at a
fixed commit (`-DLF_DLSS_FG=OFF` builds without DLSS FG).

### AMD FSR 3.1 FG (optional)

Also in the Generator list, x2 only: AMD's FSR 3.1 frame interpolation from the FidelityFX SDK v1.1.4
([`third_party/fidelityfx`](../third_party/fidelityfx), MIT, with a few changes to build on Linux; its shaders are precompiled). Fed only the image,
FSR just blends the two frames (video 40.7 dB, fast object 21.3 dB), so it gets FLOW MFG's motion estimate and does
the synthesis: video 43.4 dB, fast object 35.3 dB, HUD 38 dB.

## ANR: Super Resolution and Frame Generation (experimental)

[Apex Neural Rendering](https://github.com/apex-compute/ANR) 0.2.1 has a native Linux library. The app loads it on a Vulkan device of its own
([`src/AnrDevice.cpp`](../src/AnrDevice.cpp)) and shares frames with it on the card, or through memory where the driver cannot. Its authors
publish no license, so nothing of it is in this repository: the app downloads the pinned release and checks its SHA256.

- **ANR SR** runs in the app, on the network's result, so it is the same with and without Proton. It gets the same jitter
  and motion as DLSS SR.
- **ANR FG** gets FLOW MFG's motion estimate and flat depth. Without the motion it is of no use (15.0 dB against 32.1 dB).

Measured with `build/manual_anr` on a synthetic moving scene at 640x360, on a software Vulkan (no graphics card yet, so there
are no times): SR 32.4 dB at 67% (just stretched, 27.1), 28.0 at 50% (24.3) and 26.8 at 33% (20.2); FG x2 32.1 dB. These
are not comparable with the clips above.

## Without Wine or Proton (experimental)

NVIDIA ships the DLSS 5 network only as a Windows DLL. In **Settings**, **Without Proton** runs it in a
Linux process, `dlss5-net` ([`worker/pe_loader.c`](../worker/pe_loader.c)): it maps `nvngx_dlssnr.dll`, answers the few Windows
functions it calls and hands its Vulkan calls to the driver. The work on the GPU is the same, so this saves the Wine install and its
prefix, not GPU time.

- If the network or Super Resolution does not start this way, the app uses the Proton or Wine you last chose, or the first it finds.
- DLSS Super Resolution runs in the same process, through the Linux library of NVIDIA's public SDK (a separate ~60 MB download).
  It needs the driver's `libnvidia-ngx.so.1` (in `nvidia-utils`).
- A new version of the DLL may call Windows functions the loader lacks; `~/.cache/dlss5-liveflow/worker.log` names them.

## Mesa's NVK driver (experimental)

The network, DLSS Super Resolution and DLSS FG also run on NVK, the open-source driver, with a patched Mesa. Tested only
on an RTX 3080 Ti with Mesa 26.3.3, in short sessions.

NVK has had experimental DLSS support since Mesa 26.2 (`NVK_EXPERIMENTAL=dlss`, which the app sets by itself).
[`packaging/mesa-nvk-dlss5.patch`](../packaging/mesa-nvk-dlss5.patch) adds what is still missing:

1. **zstd:** the DLL's GPU code is compressed, and NVK does not decompress it.
2. **Stack and memory windows:** the network's kernels read them from fields that NVK leaves at zero.
3. **Constants:** some kernels of Super Resolution and FG read theirs from a constant bank that NVK does not bind.
4. **External functions:** 11 kernels of Super Resolution's Linux library (model K) name a function that only exists in CUDA, for
   failed assertions. NVK rejected them, which left a grid pattern along the edges.

NVIDIA's user-space package (`nvidia-utils`) stays installed for its NGX files; its kernel module is not used. DLSS FG also
needs NVIDIA's `ptxas` (in the `cuda` package, or point `LF_PTXAS` to it): part of FG only carries code for RTX 40, and NVK
cannot compile the rest. The first start builds that code and keeps it in the app's cache.

The app does this by itself: on an RTX card that runs on NVK without the patch, or with an old version of it, a notice leads to
the **NVK driver** page (the first-run setup gets a step of its own). It checks the build tools, downloads Mesa's source
(pinned by its SHA512), compiles only NVK and runs the network on the result, with progress and log. The driver goes to
`~/.local/share/dlss5-liveflow/nvk/` and only the app uses it; the system's Mesa does not change. A driver chosen with
`VK_DRIVER_FILES` comes first.

What is missing to compile is named with the command that installs it, for Arch, Fedora and Debian families; only Arch was
tested, and `apt` also needs the source repositories (`deb-src`) enabled. The test covers the network, not Super Resolution or FG.

The same build by hand:

```sh
packaging/nvk-build.sh packaging/mesa-nvk-dlss5.patch /tmp/nvk-build "$HOME/.local/share/mesa-nvk-dlss5"
VK_DRIVER_FILES="$HOME/.local/share/mesa-nvk-dlss5/share/vulkan/icd.d/nouveau_icd.x86_64.json" dlss5-liveflow
```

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

At 100% there is no jitter: nothing has to be rebuilt, and sampling between pixels would only soften the frame.

With an intensity above 1, the app amplifies what the network changed, compared at the network's size. Compared with the
full-size capture, it would amplify the detail SR lost as well.

**Original detail** ([`shaders/compose.comp`](../shaders/compose.comp)) needs no SR: the network runs on the smaller frame, and the
difference between its result and its input is stretched and added to the capture. In a simulation without the network
(1280x720, 67%, intensity 1.8) this gave 48.6 dB against 32.3 dB for a stretched result. That is the best case: it takes for
granted that the network changes a small frame the way it changes a full one.

## Frame generation (FLOW MFG)

Per pair of real frames:

1. **Motion** ([`shaders/flow_est.comp`](../shaders/flow_est.comp)): a pyramid up to 800x450 (960x540 for 1080p frames, ended by a light pass), a candidate search at each level
   (neighbours, the previous pair, nudges), sub-pixel refinement, both directions with a round-trip test.
   Where the round trip fails (something being covered or uncovered), the motion comes from the nearest
   similar area that passes. The result is upsampled to the frame's size guided by the image edges.
   One estimate per pair serves the network and the in-between frames.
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

Measured with `build/manual_anr` on a synthetic moving scene (RTX 3080 Ti, NVIDIA 620.85.02), so not comparable with the clips
above; no game yet:

| Size | SR from | SR (just stretched) | FG x2, median |
|---|---|---|---|
| 1280x720 | 67% | 2.6 ms, 39.8 dB (36.6) | 12.7 ms, 36.7 dB |
| 1920x1080 | 67% | 4.6 ms, 42.4 dB (38.9) | 13.0 ms, 39.2 dB |
| 2560x1440 | 67% | 6.9 ms, 44.4 dB (40.4) | 16.7 ms, 41.1 dB |
| 3840x2160 | 50% | 11.9 ms, 44.2 dB (42.0) | 33.1 ms, 44.0 dB |

Reading the frames back to memory, as `build/manual_fg_bench` does, FG x2 takes 25.7 ms at 2560x1440 and 51.5 ms at 3840x2160,
against 20.3 and 42.4 ms for FLOW MFG.

## Without Wine or Proton (experimental)

NVIDIA ships the DLSS 5 network only as a Windows DLL. In **Settings**, **Without Proton** runs it in a
Linux process, `dlss5-net` ([`worker/pe_loader.c`](../worker/pe_loader.c)): it maps `nvngx_dlssnr.dll`, answers the few Windows
functions it calls and hands its Vulkan calls to the driver. The work on the GPU is the same, so this saves the Wine install and its
prefix, not GPU time.

- If the network or Super Resolution does not start this way, the app uses the Proton or Wine you last chose, or the first it finds.
- DLSS Super Resolution runs in the same process, through the Linux library of NVIDIA's public SDK (a separate ~60 MB download).
  It needs the driver's `libnvidia-ngx.so.1` (in `nvidia-utils` on Arch).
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

NVIDIA's user-space package (`nvidia-utils` on Arch) stays installed for its NGX files; its kernel module is not used. DLSS FG also
needs NVIDIA's `ptxas` (in the `cuda` package on Arch or NVIDIA's CUDA Toolkit elsewhere, or point `LF_PTXAS` to it): part of FG only carries code for RTX 40, and NVK
cannot compile the rest. The first start builds that code and keeps it in the app's cache.

The app does this by itself: on an RTX card that runs on NVK without the patch, or with an old version of it, a notice leads to
the **NVK driver** page (the first-run setup gets a step of its own). It checks the build tools, downloads Mesa's source
(pinned by its SHA512), compiles only NVK and runs the network on the result, with progress and log. The driver goes to
`~/.local/share/dlss5-liveflow/nvk/` and only the app uses it; the system's Mesa does not change. A driver chosen with
`VK_DRIVER_FILES` comes first.

What is missing to compile is named with the command that installs it, for Arch, Fedora and Debian families; the build
itself was only tested on Arch, and `apt` also needs the source repositories (`deb-src`) enabled. The test covers the network, not Super Resolution or FG.

The same build by hand:

```sh
packaging/nvk-build.sh packaging/mesa-nvk-dlss5.patch /tmp/nvk-build "$HOME/.local/share/mesa-nvk-dlss5"
VK_DRIVER_FILES="$HOME/.local/share/mesa-nvk-dlss5/share/vulkan/icd.d/nouveau_icd.x86_64.json" dlss5-liveflow
```

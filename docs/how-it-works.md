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

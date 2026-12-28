# DLSS 5 Live Flow for Linux

**English** · [Português (Brasil)](README.pt-BR.md) · [中文](README.zh-CN.md)

Applies NVIDIA's DLSS 5 network (`nvngx_dlssnr.dll`) live over a window or the whole screen on Linux, with
optional frame generation (FLOW MFG, x2–x6) and DLSS Super Resolution upscaling.

An independent, unofficial project. Not affiliated with NVIDIA or NODIX-TECH. Inspired by the Live Flow
feature of NODIX-TECH's DLSS 5 MANAGER; none of its code is used.

> The interface is in English, Brazilian Portuguese and Simplified Chinese: switch it in the Menu at the bottom left (Language). About shows the version, the project's link and the licenses.

## Requirements

KDE Plasma 6 on Wayland and an NVIDIA RTX card with the proprietary driver.

### To run

```sh
sudo pacman -S --needed qt6-base qt6-svg layer-shell-qt pipewire wireplumber vulkan-icd-loader \
    nvidia-utils xdg-desktop-portal-kde wine
```

- `nvidia-utils` brings the Vulkan driver, `nvidia-smi` and the NGX runtime for Wine (`/usr/lib/nvidia/wine`).
- `xdg-desktop-portal-kde` shows the window/screen picker.
- `wine` can be replaced by a Steam Proton (for example Proton-CachyOS); the app looks for both.

### To build

```sh
sudo pacman -S --needed base-devel cmake pkgconf vulkan-headers mingw-w64-gcc shaderc qt6-tools
```

- `mingw-w64-gcc` builds the process that runs the network inside Wine.
- `shaderc` compiles the shaders.

## The network DLL

`nvngx_dlssnr.dll` is not part of the source code.

- **Shipped with the app:** version 310.9.16 (with `sm_75`, `sm_86` and `sm_120`, so it runs on RTX 20, 30, 40
  and 50) is attached to the [releases](../../releases). On an RTX 3080 Ti: ~3.9 ms per frame at 640x360.
  It has two models, chosen in **DLSS 5 network → Model**: fast (~3.7 ms) and quality (~7.9 ms).
- **Your own DLL:** any build can be picked at first start or later in **DLSS 5 network → Change DLL**.
  Builds are available at [rhi-repo](https://github.com/RankFTW/rhi-repo/releases)
  (`310.8.SF-v2` runs on an RTX 30, ~2.5x slower).
- **Does not work on RTX 30/20:** NVIDIA's signed official 310.9.16 only has `sm_120` (RTX 50).

## Upscaling (DLSS Super Resolution)

In **Super Resolution → Upscaling**. Off: the network runs at the window's size. On: it runs at Ultra
Performance (33%), Performance (50%), Balanced (58%), Quality (67%) or DLAA (100%, Super Resolution as
anti-aliasing only), and DLSS Super Resolution brings it back to the window's size. The first time, the app
downloads `nvngx_dlss.dll` from NVIDIA's public SDK (~60 MB, github.com/NVIDIA/DLSS). Needs a Proton (it uses
its DXVK-NVAPI).

**SR model:** Automatic follows NVIDIA (K at Quality and Balanced, M at Performance, L at Ultra Performance);
J, K, L or M can be fixed.

As in a game, each frame is downscaled at a different sub-pixel spot (Halton jitter) and SR combines the
frames to rebuild the detail. Against DLSS 5 at full resolution (1280x720, 40 frames):

| Resolution | Stretched | DLSS SR |
|---|---|---|
| 50% | 29.6 dB | 35.4 dB |
| 58% | 30.1 dB | 33.3 dB |
| 67% | 31.7 dB | 35.3 dB |

## Frame generation (FLOW MFG)

Per pair of real frames:

1. **Motion** (`shaders/flow_est.comp`): a pyramid up to 800x450, a candidate search at each level
   (neighbours, the previous pair, nudges), sub-pixel refinement, both directions with a round-trip test.
   Where the round trip fails (something being covered or uncovered), the motion comes from the nearest
   similar area that passes. The result is upsampled to the frame's size guided by the image edges.
2. **In-between frames** (`shaders/mfg.comp`): both frames' motion is splatted to time t; where two points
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
(MIT, `third_party/dlssg-open`): the app restarts itself once with its NVML shim and Vulkan layer on, which also
allows up to x6. Building needs network once: CMake fetches NVIDIA's NGX SDK headers and `libnvsdk_ngx.a` at a
fixed commit (`-DLF_DLSS_FG=OFF` builds without DLSS FG).

### AMD FSR 3.1 FG (optional)

Also in the Generator list, x2 only: AMD's FSR 3.1 frame interpolation from the FidelityFX SDK v1.1.4
(`third_party/fidelityfx`, MIT, with a few changes to build on Linux; its shaders are precompiled). Fed only the image,
FSR just blends the two frames (video 40.7 dB, fast object 21.3 dB), so it gets FLOW MFG's motion estimate and does
the synthesis: video 43.4 dB, fast object 35.3 dB, HUD 38 dB.

## Build

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build          # tests
build/dlss5-liveflow            # run from the build
```

Arch package: `cd packaging && makepkg -si`, then open "DLSS 5 Live Flow" from the menu.

## First start

1. Download `nvngx_dlssnr.dll`, or pick your own file or its folder; it goes to `~/.local/share/dlss5-liveflow/ngx`.
2. Pick Wine/Proton; the app sets up its own prefix in `~/.local/share/dlss5-liveflow/prefix`.
3. Optional: download DLSS Super Resolution (needs a Proton). It can also be done later.
4. A test image runs through the network live on your GPU, with 2 passes: drag the divider to compare before and after.

Then: **Turn on**, pick the window in KDE's dialog (first time only) and tune the look live.
`Ctrl+Alt+L` toggles it from anywhere. Closing the window keeps the app in the tray.

- **Single window** (default): the effect follows the window and shows up in Sunshine/OBS.
- **Whole screen**: the effect covers the screen but does not show up in recordings or streaming.

Logs: `~/.cache/dlss5-liveflow/liveflow.log` and `worker.log`.

## License

[MIT](LICENSE) for this project's own code. NVIDIA's DLLs, the DLSS FG runtime and the NGX SDK library linked
for DLSS FG remain under NVIDIA's terms. `third_party/dlssg-open` and `third_party/fidelityfx` (AMD) are MIT (their own LICENSE files).
The interface's font is [Saira](assets/fonts/OFL.txt) (SIL OFL 1.1). The setup's test image is a frame of Charge, (CC) Blender Foundation, studio.blender.org, [CC BY 4.0](assets/setup/CREDITS.md).

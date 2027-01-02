<div align="center">

<img src="packaging/icons/dlss5-liveflow.svg" width="96" alt="">

# DLSS 5 Live Flow for Linux

NVIDIA's DLSS 5 network, live over any window or the whole screen.

**English** · [Português (Brasil)](README.pt-BR.md) · [中文](README.zh-CN.md)

<img src="docs/images/home-en.png" width="820" alt="Home screen: the Turn on button, the five stages at the left, and the look, generated frames and HUD at the right">

</div>

Applies the DLSS 5 network (`nvngx_dlssnr.dll`) to the image of a game or any other window while you use it. It can
also generate frames (x2 to x6) and upscale with DLSS Super Resolution.

An independent, unofficial project, not affiliated with NVIDIA or NODIX-TECH. Inspired by the Live Flow feature of
NODIX-TECH's DLSS 5 MANAGER; none of its code is used.

[See the effect](#see-the-effect) · [Requirements](#requirements) · [Install](#install) · [First start](#first-start) ·
[Using it](#using-it) · [The network DLL](#the-network-dll) · [Build from source](#build-from-source) ·
[How it works](docs/how-it-works.md)

## See the effect

<div align="center">

<img src="docs/images/compare-en.png" width="820" alt="The setup's test: the same picture before the network, left of the divider, and after it, right of the divider">

</div>

The last step of the setup runs this picture through the network live on your GPU. Drag the divider to compare before
and after. Captured on an RTX 3080 Ti with the Natural look and 2 passes.

<sub>Picture: a frame of [Charge](https://studio.blender.org/films/charge/), (CC) Blender Foundation, studio.blender.org, [CC BY 4.0](assets/setup/CREDITS.md), processed by the network on the "after" side.</sub>

## Requirements

- **System:** KDE Plasma 6 on Wayland. The steps below are for Arch Linux and its derivatives, such as CachyOS, and for Fedora (tested on Fedora 45).
- **Graphics card:** NVIDIA RTX 20, 30, 40 or 50 with the proprietary driver. Mesa's NVK also works, as an experiment, [with a patch the app compiles for itself](docs/how-it-works.md#mesas-nvk-driver-experimental).
- **Wine or a Steam Proton:** the network runs inside it. There, DLSS Super Resolution needs a Proton, for example Proton-CachyOS. An experimental mode [needs neither](docs/how-it-works.md#without-wine-or-proton-experimental).

## Install

### Arch Linux and derivatives

```sh
sudo pacman -S --needed git base-devel
git clone https://github.com/Machad3x/dlss5-liveflow.git
cd dlss5-liveflow/packaging
makepkg -si
```

`makepkg` installs the dependencies, builds the app and installs it. Then open **DLSS 5 Live Flow** from the menu.

To update, run `git pull` and `makepkg -si` again in the same folder.

### Fedora

```sh
sudo dnf install git
git clone https://github.com/Machad3x/dlss5-liveflow.git
dlss5-liveflow/packaging/fedora-install.sh
```

The script installs the dependencies, builds the app's package and installs it. Then open **DLSS 5 Live Flow** from the menu.
To update, run `git pull` in the folder and the script again.

The NVIDIA driver is not in Fedora's own repositories. If you do not have it yet, enable [RPM Fusion](https://rpmfusion.org/Configuration)
and install `akmod-nvidia` and `xorg-x11-drv-nvidia-cuda`, which brings `nvidia-smi`. If your driver came from another repository, such as
negativo17, keep that one: the two conflict.

## First start

The setup has four steps, done only once:

1. **DLSS 5 network:** download `nvngx_dlssnr.dll`, or pick your own file or its folder.
2. **Wine or Proton:** pick one. The app prepares a prefix of its own and leaves your games alone.
3. **Super Resolution (optional):** download NVIDIA's file. It can also be done later.
4. **Test:** a picture goes through the network live, to confirm that everything works.

Then open the game, click **Turn on** and pick the window in KDE's dialog (first time only).

`Ctrl+Alt+L` turns it on and off from anywhere. Closing the window keeps the app in the tray.

## Using it

**Home** has the day-to-day choices. The bars at the left follow the frame's path and open the settings of each stage:

| Stage | What it does |
|---|---|
| **Capture** | One window or the whole screen, and which monitor. |
| **DLSS 5 network** | The look (Faithful, Natural, Strong / Cinematic, Extreme / Overdrive), sliders to fine-tune it, the model (Fast or Quality), 1 to 3 passes and the DLL. |
| **Super Resolution** | Runs the network at a lower resolution and brings the image back to the window's size. |
| **Frame generation** | Creates x2 to x6 frames with FLOW MFG, NVIDIA DLSS FG, AMD FSR 3.1 FG (x2 only) or ANR FG. |
| **Display** | The HUD over the video: FPS, frame time, DLSS time and input latency, with one switch for all of it. |

**Settings**, at the foot of the sidebar, has what belongs to the computer: running the network with Proton or Wine
(and which one) or without them, the language (English, Brazilian Portuguese or Simplified Chinese), opening with the
system, the tray, the keyboard shortcut, the saved game presets, and the logs and system information for a bug report.

The **Menu** at the bottom left has About and **Save preset for this game**, which brings your settings back whenever
that game is captured.

### Window or whole screen

- **Single window** (default): the effect follows the window and shows up in Sunshine/OBS.
- **Whole screen**: the effect covers the screen but does not show up in recordings or streaming.

While the chosen window is not in front, the effect is hidden and the network pauses, leaving the card free.

### Super Resolution

| Resolution | Share of the window's size |
|---|---|
| Ultra Performance | 33% |
| Performance | 50% |
| Balanced | 58% |
| Quality | 67% |
| DLAA | 100%, as anti-aliasing only |

With **Upscaling** off, the network runs at the window's size. **Upscaler** chooses what brings the image back:

- **NVIDIA DLSS SR** (default): the app downloads NVIDIA's file (~60 MB) from [NVIDIA's public SDK](https://github.com/NVIDIA/DLSS)
  the first time.
- **ANR SR** (experimental): from [Apex Neural Rendering](https://github.com/apex-compute/ANR). The app downloads its SDK (~56 MB) the first time,
  or uses `anr-sdk-linux-x64-0.2.1.tar.gz` from your Downloads folder. Its authors allow single-player and offline games only.
- **Original detail** (experimental): keeps the game's own image and adds only what the network changed, so nothing of the original
  gets softer. Downloads nothing.

- **Auto (GPU)**, on by default, picks the network's model, the resolution and the SR model for your card's
  generation. Choosing any of them by hand turns it off.
- **SR model** (DLSS SR only): Automatic follows NVIDIA (K at Quality and Balanced, M at Performance, L at Ultra Performance). J, K, L
  or M can be fixed.

### Frame generation

| Generator | When to use it |
|---|---|
| **FLOW MFG** (default) | Made for captured images; the best result with fast motion and a HUD. x2 to x6. |
| **NVIDIA DLSS FG** | Downloaded on first use (~7 MB). On RTX 20/30 the app restarts itself once to turn it on. |
| **AMD FSR 3.1 FG** | x2 only. |
| **ANR FG** (experimental) | Comes with the same SDK as ANR SR. Up to x6, for images of at least 640x360. Single-player and offline games only. |

The measurements behind this are in [How it works](docs/how-it-works.md).

### OptiScaler, inside the game

The **OptiScaler** page installs [OptiScaler](https://github.com/optiscaler/OptiScaler) into a game, so that DLSS 5 runs inside it,
without capturing the screen. It lists your Steam games with their banners; **Choose a game folder** is for the others.

- **[OptiScaler F5](https://github.com/janblade/OptiScaler-F5-DLSSNR-Multipass)**: Stable or Nightly, with other model weights if you
  want them. It does not bring `nvngx_dlssnr.dll`, so the app downloads the one you choose, or uses its own copy.
- **[DLSS Unlocked](https://github.com/ShyVortex/dlss-unlocked)**: the latest release, which comes with the DLL.

Its INT8, FP8 and NVFP4 kernel sets are left out: they need NvAPI calls that Proton does not have yet.

The page then shows what to put in the game's launch options. **Remove** takes everything out and puts the game's own files back.
Do not use it in games with an anti-cheat: it can get your account banned.

### Where the files are

| What | Where |
|---|---|
| Settings | `~/.config/dlss5-liveflow/settings.json` |
| Network DLL | `~/.local/share/dlss5-liveflow/ngx` |
| Wine prefix | `~/.local/share/dlss5-liveflow/prefix` |
| OptiScaler downloads | `~/.cache/dlss5-liveflow/optiscaler` |
| Logs | `~/.cache/dlss5-liveflow/liveflow.log` and `worker.log` |

## The network DLL

`nvngx_dlssnr.dll` is NVIDIA's and is not part of the source code.

- **Downloaded by the app:** version 310.9.16 from this project's [releases](../../releases), checked before it is
  installed. It runs on RTX 20, 30, 40 and 50 (`sm_75`, `sm_86` and `sm_120`) and has two models. On an RTX 3080 Ti at
  640x360, Fast takes ~3.7 ms per frame and Quality ~7.9 ms.
- **Your own DLL:** pick it at first start or later in **DLSS 5 network → Change DLL**. There are builds at
  [rhi-repo](https://github.com/RankFTW/rhi-repo/releases) (`310.8.SF-v2` runs on an RTX 30, ~2.5x slower).
- **Does not work on RTX 20/30:** the official 310.9.16 signed by NVIDIA, which only has `sm_120` (RTX 50).

## Build from source

To run the app without installing it. What it needs to run:

```sh
sudo pacman -S --needed qt6-base qt6-svg layer-shell-qt pipewire wireplumber wayland vulkan-icd-loader \
    nvidia-utils xdg-desktop-portal-kde wine   # Arch
```

```sh
sudo dnf install qt6-qtbase qt6-qtsvg layer-shell-qt pipewire wireplumber vulkan-loader xdg-desktop-portal-kde unzip wine
```

What it needs to build:

```sh
sudo pacman -S --needed git base-devel cmake vulkan-headers mingw-w64-gcc shaderc qt6-tools   # Arch
```

```sh
sudo dnf install git cmake gcc gcc-c++ libstdc++-static qt6-qtbase-devel qt6-qtsvg-devel qt6-qttools-devel layer-shell-qt-devel \
    pipewire-devel wayland-devel vulkan-headers vulkan-loader-devel glslc mingw64-gcc mingw64-winpthreads-static
```

Then, in the repository's folder:

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build          # tests
build/dlss5-liveflow            # run from the build
```

- `wine` can be left out if you have a Steam Proton.
- `nvidia-utils` brings the Vulkan driver, `nvidia-smi` and the NGX runtime for Wine. On Fedora they come with [the driver](#fedora).
- `mingw-w64-gcc` (`mingw64-gcc` on Fedora) builds the process that runs the network inside Wine.
- The first configuration needs internet access: CMake fetches NVIDIA's NGX SDK for DLSS FG. `-DLF_DLSS_FG=OFF` builds
  without it.

## License

This project's own code is [MIT](LICENSE). What comes from others keeps its own license:

| Part | License |
|---|---|
| NVIDIA's DLLs, the DLSS FG runtime and the NGX SDK library | NVIDIA's terms |
| [ANR SDK](https://github.com/apex-compute/ANR), downloaded and not included | No license published by its authors |
| [`third_party/dlssg-open`](third_party/dlssg-open) | [MIT](third_party/dlssg-open/LICENSE) |
| [`third_party/fidelityfx`](third_party/fidelityfx) (AMD) | [MIT](third_party/fidelityfx/LICENSE.txt) |
| [KWin's screencast protocol](third_party/zkde-screencast-unstable-v1.xml) (KDE) | LGPL 2.1 or later |
| [Saira](assets/fonts/OFL.txt), the interface's font | SIL OFL 1.1 |
| The test picture, a frame of Charge, (CC) Blender Foundation, studio.blender.org | [CC BY 4.0](assets/setup/CREDITS.md) |

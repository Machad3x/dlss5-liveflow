<div align="center">

<img src="packaging/icons/dlss5-liveflow.svg" width="96" alt="">

# 适用于 Linux 的 DLSS 5 Live Flow

将 NVIDIA 的 DLSS 5 神经网络实时应用到任意窗口或整个屏幕。

[English](README.md) · [Português (Brasil)](README.pt-BR.md) · **中文**

<img src="docs/images/home-zh-CN.png" width="820" alt="主页:开启按钮,左侧是五个阶段,右侧是外观、生成的帧和 HUD">

</div>

在你使用游戏或其他任意窗口时,将 DLSS 5 神经网络(`nvngx_dlssnr.dll`)应用到它的画面上。
还可以生成帧(x2 到 x6),并使用 DLSS Super Resolution 放大。

独立、非官方项目,与 NVIDIA 或 NODIX-TECH 无关联。灵感来自 NODIX-TECH 的 DLSS 5 MANAGER
的 Live Flow 功能;未使用其任何代码。

[查看效果](#查看效果) · [要求](#要求) · [安装](#安装) · [首次启动](#首次启动) ·
[使用方法](#使用方法) · [神经网络 DLL](#神经网络-dll) · [从源码构建](#从源码构建) ·
[工作原理](docs/how-it-works.zh-CN.md)

## 查看效果

<div align="center">

<img src="docs/images/compare-zh-CN.png" width="820" alt="设置中的测试:同一张图像,分隔线左侧为处理前,右侧为处理后">

</div>

设置的最后一步会在你的 GPU 上让这张图像实时通过神经网络。拖动分隔线即可对比前后效果。
截图来自 RTX 3080 Ti,使用“自然”外观和 2 遍处理。

<sub>图像:[Charge](https://studio.blender.org/films/charge/) 的一帧,(CC) Blender Foundation, studio.blender.org, [CC BY 4.0](assets/setup/CREDITS.md),“处理后”一侧经过神经网络处理。</sub>

## 要求

- **系统:** KDE Plasma 6(Wayland)。以下步骤适用于 Arch Linux 及其衍生版(例如 CachyOS)以及 Fedora(已在 Fedora 45 上测试)。
- **显卡:** NVIDIA RTX 20、30、40 或 50,并使用专有驱动。Mesa 的 NVK 也可以实验性地使用，[应用会为自己编译所需的补丁版本](docs/how-it-works.zh-CN.md#mesa-的-nvk-驱动实验性)。
- **Wine 或 Steam Proton:** 神经网络在其中运行。此时 DLSS Super Resolution 需要 Proton,例如 Proton-CachyOS。实验性模式[两者都不需要](docs/how-it-works.zh-CN.md#不使用-wine-或-proton实验性)。

## 安装

### Arch Linux 及其衍生版

```sh
sudo pacman -S --needed git base-devel
git clone https://github.com/Machad3x/dlss5-liveflow.git
cd dlss5-liveflow/packaging
makepkg -si
```

`makepkg` 会安装依赖、构建并安装应用。然后从菜单打开 **DLSS 5 Live Flow**。

更新时,在同一文件夹中再次运行 `git pull` 和 `makepkg -si`。

### Fedora

```sh
sudo dnf install git
git clone https://github.com/Machad3x/dlss5-liveflow.git
dlss5-liveflow/packaging/fedora-install.sh
```

脚本会安装依赖、构建应用的软件包并安装。然后从菜单打开 **DLSS 5 Live Flow**。更新时,在该文件夹中运行 `git pull`,再运行一次脚本。

Fedora 自己的仓库不含 NVIDIA 驱动。如果还没有安装,请启用 [RPM Fusion](https://rpmfusion.org/Configuration),并安装 `akmod-nvidia` 和
`xorg-x11-drv-nvidia-cuda`(后者带来 `nvidia-smi`)。如果你的驱动来自其他仓库,例如 negativo17,请继续使用它:两者会冲突。

## 首次启动

设置共四步,只需完成一次:

1. **DLSS 5 神经网络:** 下载 `nvngx_dlssnr.dll`,或选择你自己的文件或其所在文件夹。
2. **Wine 或 Proton:** 选择一个。应用会建立自己的前缀,不会影响你的游戏。
3. **Super Resolution(可选):** 下载 NVIDIA 的文件。也可以之后再下载。
4. **测试:** 一张图像实时通过神经网络,以确认一切正常。

然后打开游戏,点击 **开启**,并在 KDE 的对话框中选择窗口(仅首次)。

`Ctrl+Alt+L` 可在任意位置开关。关闭窗口后应用会留在托盘里。

## 使用方法

**主页** 提供日常设置。左侧的条目按照帧的处理路径排列,点击可打开各阶段的设置:

| 阶段 | 作用 |
|---|---|
| **捕获** | 单个窗口或整个屏幕,以及使用哪个显示器。 |
| **DLSS 5 神经网络** | 外观(忠实、自然、强烈 / 电影感、极限 / 超频)、微调滑块、模型(快速或质量)、1 到 3 遍处理和 DLL。 |
| **Super Resolution** | 以较低分辨率运行神经网络,再将图像还原为窗口尺寸。 |
| **帧生成** | 使用 FLOW MFG、NVIDIA DLSS FG、AMD FSR 3.1 FG(仅 x2)或 ANR FG 生成 x2 到 x6 的帧。 |
| **显示** | 视频上的 HUD:FPS、帧时间、DLSS 耗时、输入延迟,并有一个总开关。 |

侧边栏底部的 **设置** 包含与电脑相关的选项:使用 Proton 或 Wine(以及使用哪一个)或不使用它们来运行神经网络、
语言(英文、巴西葡萄牙语或简体中文)、随系统启动、托盘、键盘快捷键、已保存的游戏预设,以及错误报告所需的日志和系统信息。

左下角的 **菜单** 包含关于,以及 **为当前游戏保存预设**:
每次捕获该游戏时都会恢复你的设置。

### 窗口或整个屏幕

- **单个窗口**(默认):效果跟随窗口,并会出现在 Sunshine/OBS 中。
- **整个屏幕**:效果覆盖屏幕,但不会出现在录屏或直播中。

所选窗口不在最前面时,效果会隐藏,神经网络也会暂停,把显卡让出来。

### Super Resolution

| 分辨率 | 占窗口尺寸的比例 |
|---|---|
| 超级性能 | 33% |
| 性能 | 50% |
| 平衡 | 58% |
| 质量 | 67% |
| DLAA | 100%,仅作抗锯齿 |

关闭 **放大** 时,神经网络以窗口尺寸运行。**放大器** 选择由谁还原图像:

- **NVIDIA DLSS SR**(默认):首次使用时,应用会从 [NVIDIA 的公开 SDK](https://github.com/NVIDIA/DLSS) 下载该文件(约 60 MB)。
- **ANR SR**(实验性):来自 [Apex Neural Rendering](https://github.com/apex-compute/ANR)。首次使用时,应用会下载其 SDK(约 56 MB),
  或使用“下载”文件夹中的 `anr-sdk-linux-x64-0.2.1.tar.gz`。其作者仅允许用于单机和离线游戏。
- **原始细节**(实验性):保留游戏自身的图像,只叠加神经网络带来的变化,因此原图不会变模糊。无需下载。

- **自动 (GPU)** 默认开启,会根据显卡的代际选择神经网络模型、分辨率和 SR 模型。手动选择其中任意一项都会将其关闭。
- **SR 模型**(仅 DLSS SR):自动模式遵循 NVIDIA(质量与平衡用 K,性能用 M,超级性能用 L)。也可以固定为 J、K、L 或 M。

### 帧生成

| 生成器 | 适用情况 |
|---|---|
| **FLOW MFG**(默认) | 专为捕获的图像设计;在快速运动和有 HUD 时效果最好。x2 到 x6。 |
| **NVIDIA DLSS FG** | 首次使用时下载(约 7 MB)。在 RTX 20/30 上,应用会重启自己一次以启用它。 |
| **AMD FSR 3.1 FG** | 仅 x2。 |
| **ANR FG**(实验性) | 与 ANR SR 使用同一个 SDK。最高 x6,图像至少 640x360。仅限单机和离线游戏。 |

相关实测数据见 [工作原理](docs/how-it-works.zh-CN.md)。

### OptiScaler：在游戏内运行

**OptiScaler** 页面可将 [OptiScaler](https://github.com/optiscaler/OptiScaler) 安装到游戏中，让 DLSS 5 在游戏内运行，无需捕获屏幕。
页面会列出 Steam 游戏及其横幅；其他游戏请使用**选择游戏文件夹**。

- **[OptiScaler F5](https://github.com/janblade/OptiScaler-F5-DLSSNR-Multipass)**：Stable 或 Nightly，可选其他模型权重。其 INT8、FP8 和 NVFP4 内核未提供：它们需要 Proton 尚不具备的 NvAPI 函数。它不包含
  `nvngx_dlssnr.dll`，应用会下载您选择的版本，或使用自己已有的文件。
- **[DLSS Unlocked](https://github.com/ShyVortex/dlss-unlocked)**：最新版本，自带该 DLL。

安装后，页面会显示需要填入游戏启动选项的内容。**移除**会删除全部文件并恢复游戏原有的文件。请勿用于带有反作弊的游戏，账号可能被封禁。

### 文件位置

| 内容 | 位置 |
|---|---|
| 设置 | `~/.config/dlss5-liveflow/settings.json` |
| 神经网络 DLL | `~/.local/share/dlss5-liveflow/ngx` |
| Wine 前缀 | `~/.local/share/dlss5-liveflow/prefix` |
| OptiScaler 下载 | `~/.cache/dlss5-liveflow/optiscaler` |
| 日志 | `~/.cache/dlss5-liveflow/liveflow.log` 和 `worker.log` |

## 神经网络 DLL

`nvngx_dlssnr.dll` 属于 NVIDIA,不是源代码的一部分。

- **由应用下载:** 来自本项目 [releases](../../releases) 的 310.9.16 版,安装前会进行校验。
  可在 RTX 20、30、40 和 50 上运行(`sm_75`、`sm_86` 和 `sm_120`),并包含两个模型。
  在 RTX 3080 Ti 上以 640x360 运行时,快速模型每帧约 3.7 ms,质量模型约 7.9 ms。
- **你自己的 DLL:** 可在首次启动时选择,或之后在 **DLSS 5 神经网络 → 更换 DLL** 中选择。
  构建版本可从 [rhi-repo](https://github.com/RankFTW/rhi-repo/releases) 获取
  (`310.8.SF-v2` 可在 RTX 30 上运行,约慢 2.5 倍)。
- **在 RTX 20/30 上不可用:** NVIDIA 签名的官方 310.9.16,它只含 `sm_120`(RTX 50)。

## 从源码构建

用于不安装而直接运行应用。运行所需:

```sh
sudo pacman -S --needed qt6-base qt6-svg layer-shell-qt pipewire wireplumber wayland vulkan-icd-loader \
    nvidia-utils xdg-desktop-portal-kde wine   # Arch
```

```sh
sudo dnf install qt6-qtbase qt6-qtsvg layer-shell-qt pipewire wireplumber vulkan-loader xdg-desktop-portal-kde unzip wine
```

构建所需:

```sh
sudo pacman -S --needed git base-devel cmake vulkan-headers mingw-w64-gcc shaderc qt6-tools   # Arch
```

```sh
sudo dnf install git cmake gcc gcc-c++ libstdc++-static qt6-qtbase-devel qt6-qtsvg-devel qt6-qttools-devel layer-shell-qt-devel \
    pipewire-devel wayland-devel vulkan-headers vulkan-loader-devel glslc mingw64-gcc mingw64-winpthreads-static
```

然后在仓库文件夹中:

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build          # 测试
build/dlss5-liveflow            # 从构建目录运行
```

- 如果你有 Steam Proton,可以不装 `wine`。
- `nvidia-utils` 带来 Vulkan 驱动、`nvidia-smi` 和供 Wine 使用的 NGX 运行时。在 Fedora 上,它们随[驱动](#fedora)提供。
- `mingw-w64-gcc`(Fedora 上为 `mingw64-gcc`)构建在 Wine 内运行神经网络的那个进程。
- 首次配置需要联网:CMake 会为 DLSS FG 下载 NVIDIA 的 NGX SDK。`-DLF_DLSS_FG=OFF` 可在不含它的情况下构建。

## 许可证

本项目自有代码采用 [MIT](LICENSE) 许可证。来自第三方的部分保留各自的许可证:

| 部分 | 许可证 |
|---|---|
| NVIDIA 的 DLL、DLSS FG 运行时和 NGX SDK 库 | NVIDIA 条款 |
| [ANR SDK](https://github.com/apex-compute/ANR),由应用下载,不随附 | 作者未公布许可证 |
| [`third_party/dlssg-open`](third_party/dlssg-open) | [MIT](third_party/dlssg-open/LICENSE) |
| [`third_party/fidelityfx`](third_party/fidelityfx)(AMD) | [MIT](third_party/fidelityfx/LICENSE.txt) |
| [KWin 的屏幕捕获协议](third_party/zkde-screencast-unstable-v1.xml)(KDE) | LGPL 2.1 或更高版本 |
| 界面字体 [Saira](assets/fonts/OFL.txt) | SIL OFL 1.1 |
| 测试图像:Charge 的一帧,(CC) Blender Foundation, studio.blender.org | [CC BY 4.0](assets/setup/CREDITS.md) |

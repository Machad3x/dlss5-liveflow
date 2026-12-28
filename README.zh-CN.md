# 适用于 Linux 的 DLSS 5 Live Flow

[English](README.md) · [Português (Brasil)](README.pt-BR.md) · **中文**

在 Linux 上将 NVIDIA 的 DLSS 5 神经网络(`nvngx_dlssnr.dll`)实时应用到窗口或整个屏幕,
可选帧生成(FLOW MFG,x2–x6)和 DLSS 超级分辨率放大。

独立、非官方项目。与 NVIDIA 或 NODIX-TECH 无关联。灵感来自 NODIX-TECH 的 DLSS 5 MANAGER
的 Live Flow 功能;未使用其任何代码。

> 界面提供英文、巴西葡萄牙语和简体中文:在左下角的菜单(语言)中切换。关于页面显示版本、项目链接和许可证。

## 要求

KDE Plasma 6(Wayland)和采用专有驱动的 NVIDIA RTX 显卡。

### 运行所需

```sh
sudo pacman -S --needed qt6-base qt6-svg layer-shell-qt pipewire wireplumber vulkan-icd-loader \
    nvidia-utils xdg-desktop-portal-kde wine
```

- `nvidia-utils` 带来 Vulkan 驱动、`nvidia-smi` 和供 Wine 使用的 NGX 运行时(`/usr/lib/nvidia/wine`)。
- `xdg-desktop-portal-kde` 提供窗口/屏幕选择器。
- `wine` 可以换成 Steam Proton(例如 Proton-CachyOS);应用两者都会查找。

### 构建所需

```sh
sudo pacman -S --needed base-devel cmake pkgconf vulkan-headers mingw-w64-gcc shaderc qt6-tools
```

- `mingw-w64-gcc` 构建在 Wine 内运行神经网络的那个进程。
- `shaderc` 编译着色器。

## 神经网络 DLL

`nvngx_dlssnr.dll` 不属于源代码的一部分。

- **随应用附带:** 310.9.16 版(含 `sm_75`、`sm_86` 和 `sm_120`,因此可在 RTX 20、30、40
  和 50 上运行)附加在 [releases](../../releases) 上。在 RTX 3080 Ti 上:640x360 下每帧约 3.9 ms。
  它有两个模型,在 **DLSS 5 神经网络 → 模型** 中选择:快速(约 3.7 ms)和质量(约 7.9 ms)。
- **你自己的 DLL:** 任何构建版本都可以在首次启动时或之后在 **DLSS 5 神经网络 → 更换 DLL** 中选择。
  构建版本可从 [rhi-repo](https://github.com/RankFTW/rhi-repo/releases) 获取
  (`310.8.SF-v2` 可在 RTX 30 上运行,约慢 2.5 倍)。
- **在 RTX 30/20 上不可用:** NVIDIA 签名的官方 310.9.16 只含 `sm_120`(RTX 50)。

## 放大(DLSS 超级分辨率)

在 **Super Resolution → 放大** 中。关闭:神经网络以窗口尺寸运行。开启:它以超级性能(33%)、
性能(50%)、均衡(58%)、质量(67%)或 DLAA(100%,超级分辨率仅作抗锯齿)运行,
然后由 DLSS 超级分辨率还原为窗口尺寸。首次使用时,应用会从 NVIDIA 的公开 SDK 下载
`nvngx_dlss.dll`(约 60 MB,github.com/NVIDIA/DLSS)。需要 Proton(使用其 DXVK-NVAPI)。

**SR 模型:** 自动模式遵循 NVIDIA(质量与均衡用 K,性能用 M,超级性能用 L);
也可以固定为 J、K、L 或 M。

和游戏中一样,每一帧在不同的亚像素位置下采样(Halton 抖动),SR 合并各帧以重建细节。
对比全分辨率(1280x720,40 帧)下的 DLSS 5:

| 分辨率 | 直接拉伸 | DLSS SR |
|---|---|---|
| 50% | 29.6 dB | 35.4 dB |
| 58% | 30.1 dB | 33.3 dB |
| 67% | 31.7 dB | 35.3 dB |

## 帧生成(FLOW MFG)

每对真实帧:

1. **运动**(`shaders/flow_est.comp`):最高 800x450 的金字塔,在每一级做候选搜索
   (邻域、上一对帧、微调),亚像素精化,两个方向各做一次往返测试。
   往返失败之处(有东西被遮挡或露出),运动取自最近的通过测试的相似区域。
   结果在图像边缘的引导下上采样到帧的尺寸。
2. **中间帧**(`shaders/mfg.comp`):两帧的运动被投射到时间 t;两个点落在同一像素时,
   匹配更好的胜出。两帧都可见的表面取自两帧;只在一帧中可见的(被遮挡或露出的)
   只取自那一帧,绝不混合两者——混合正是产生重影的原因。多帧保持静止的像素(HUD)
   保持真实帧中的样子。

质量(生成帧相对真实中间帧的 PSNR,一个 60 FPS 视频减半到 30 后的 7 个片段):
x2 43.9 dB,x4 41.7 dB;带 HUD 的快速合成物体 42.9 dB(HUD 78 dB)。x2 的开销
(`build/manual_fg_bench`,RTX 3080 Ti):2560x1440 约 17 ms,3840x2160 约 39 ms。

### NVIDIA DLSS FG(可选)

生成器列表也提供 NVIDIA 的 DLSS 帧生成(原生 Linux 运行时,首次使用时从
NVIDIA 的 DLSS SDK 下载,约 7 MB)。它在这里拿不到游戏的运动数据(只有捕获的图像),
因此依赖自身的光流:在相同片段上 x2 43.8 dB,x4 41.0 dB,但快速合成物体只有
30.1 dB,HUD 为 45 dB——FLOW MFG 仍是默认选项。

RTX 40/50 按 NVIDIA 发布的方式运行它。RTX 20/30 使用 [dlssg-open](https://github.com/dniminenn/dlssg-open)
(MIT,`third_party/dlssg-open`):应用会开启它的 NVML 垫片和 Vulkan 层重启自己一次,
这也允许最高 x6。构建时需要联网一次:CMake 会在一个固定 commit 拉取 NVIDIA 的 NGX SDK
头文件和 `libnvsdk_ngx.a`(`-DLF_DLSS_FG=OFF` 可在无 DLSS FG 的情况下构建)。

### AMD FSR 3.1 FG(可选)

同样在生成器列表中,仅 x2:来自 FidelityFX SDK v1.1.4 的 AMD FSR 3.1 帧插值
(`third_party/fidelityfx`,MIT,为在 Linux 上构建做了少量修改;其着色器已预编译)。
只喂图像时,FSR 只是混合两帧(视频 40.7 dB,快速物体 21.3 dB),因此它使用 FLOW MFG
的运动估计并自行合成:视频 43.4 dB,快速物体 35.3 dB,HUD 38 dB。

## 构建

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build          # 测试
build/dlss5-liveflow            # 从构建目录运行
```

Arch 软件包:`cd packaging && makepkg -si`,然后从菜单打开“DLSS 5 Live Flow”。

## 首次启动

1. 下载 `nvngx_dlssnr.dll`,或选择你自己的文件或其所在文件夹;它会放到 `~/.local/share/dlss5-liveflow/ngx`。
2. 选择 Wine/Proton;应用会在 `~/.local/share/dlss5-liveflow/prefix` 建立自己的前缀。
3. 可选:下载 DLSS Super Resolution(需要 Proton)。也可以之后再下载。
4. 一张测试图像在你的 GPU 上以 2 遍处理实时通过神经网络:拖动分隔线对比前后效果。

然后:**开启**,在 KDE 的对话框中选择窗口(仅首次),并实时调整外观。
`Ctrl+Alt+L` 可在任意位置开关。关闭窗口后应用会留在托盘里。

- **单个窗口**(默认):效果跟随窗口,并会出现在 Sunshine/OBS 中。
- **整个屏幕**:效果覆盖屏幕,但不会出现在录屏或直播中。

日志:`~/.cache/dlss5-liveflow/liveflow.log` 和 `worker.log`。

## 许可证

本项目自有代码采用 [MIT](LICENSE) 许可证。NVIDIA 的 DLL、DLSS FG 运行时以及为 DLSS FG
链接的 NGX SDK 库仍受 NVIDIA 条款约束。`third_party/dlssg-open` 和 `third_party/fidelityfx`(AMD)
为 MIT(见其各自的 LICENSE 文件)。
设置中的测试图像是 Charge 的一帧,(CC) Blender Foundation, studio.blender.org, [CC BY 4.0](assets/setup/CREDITS.md)。
界面字体为 [Saira](assets/fonts/OFL.txt)(SIL OFL 1.1)。

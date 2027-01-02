# 工作原理

[English](how-it-works.md) · [Português (Brasil)](how-it-works.pt-BR.md) · **中文**

[← 返回 README](../README.zh-CN.md)

应用内部的工作方式与实测数据。如果只是使用应用,看 README 就够了。

## Super Resolution

和游戏中一样,每一帧在不同的亚像素位置下采样(Halton 抖动),SR 合并各帧以重建细节。
对比全分辨率(1280x720,40 帧)下的 DLSS 5:

| 分辨率 | 直接拉伸 | DLSS SR |
|---|---|---|
| 50% | 29.6 dB | 35.4 dB |
| 58% | 30.1 dB | 33.3 dB |
| 67% | 31.7 dB | 35.3 dB |

100% 时没有抖动:没有需要重建的内容,在像素之间采样只会让画面变软。

强度大于 1 时,应用放大的是神经网络带来的变化,并在神经网络的尺寸下比较。若与全尺寸的捕获图像比较,
SR 丢失的细节也会被一并放大。

**原始细节**([`shaders/compose.comp`](../shaders/compose.comp))不需要 SR:神经网络处理较小的帧,其输出与输入之差被拉伸后
加到捕获的图像上。在不含神经网络的模拟中(1280x720,67%,强度 1.8)为 48.6 dB,直接拉伸为 32.3 dB。
这是最好的情况:前提是神经网络对小帧的改变与对全尺寸帧的改变相同。

## 帧生成(FLOW MFG)

每对真实帧:

1. **运动**([`shaders/flow_est.comp`](../shaders/flow_est.comp)):最高 800x450 的金字塔(1080p 帧为 960x540,最后以一遍轻量处理结束),在每一级做候选搜索
   (邻域、上一对帧、微调),亚像素精化,两个方向各做一次往返测试。
   往返失败之处(有东西被遮挡或露出),运动取自最近的通过测试的相似区域。
   结果在图像边缘的引导下上采样到帧的尺寸。
   每对帧只估计一次,同时供神经网络和中间帧使用。
2. **中间帧**([`shaders/mfg.comp`](../shaders/mfg.comp)):两帧的运动被投射到时间 t;两个点落在同一像素时,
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
(MIT,[`third_party/dlssg-open`](../third_party/dlssg-open)):应用会开启它的 NVML 垫片和 Vulkan 层重启自己一次,
这也允许最高 x6。构建时需要联网一次:CMake 会在一个固定 commit 拉取 NVIDIA 的 NGX SDK
头文件和 `libnvsdk_ngx.a`(`-DLF_DLSS_FG=OFF` 可在无 DLSS FG 的情况下构建)。

### AMD FSR 3.1 FG(可选)

同样在生成器列表中,仅 x2:来自 FidelityFX SDK v1.1.4 的 AMD FSR 3.1 帧插值
([`third_party/fidelityfx`](../third_party/fidelityfx),MIT,为在 Linux 上构建做了少量修改;其着色器已预编译)。
只喂图像时,FSR 只是混合两帧(视频 40.7 dB,快速物体 21.3 dB),因此它使用 FLOW MFG
的运动估计并自行合成:视频 43.4 dB,快速物体 35.3 dB,HUD 38 dB。

## ANR:超级分辨率与帧生成(实验性)

[Apex Neural Rendering](https://github.com/apex-compute/ANR) 0.2.1 提供原生 Linux 库。应用在独立的 Vulkan 设备上加载它
([`src/AnrDevice.cpp`](../src/AnrDevice.cpp)),并在显卡上与其共享帧;驱动不支持时则经由内存。其作者未公布许可证,
因此本仓库不包含它的任何内容:应用会下载固定版本并校验 SHA256。

- **ANR SR** 在应用内处理神经网络的结果,因此使用或不使用 Proton 时都一样。它获得与 DLSS SR 相同的抖动和运动数据。
- **ANR FG** 使用 FLOW MFG 的运动估计和平坦的深度。没有运动数据时它没有用处(15.0 dB 对 32.1 dB)。

使用 `build/manual_anr` 在合成运动场景上测得(RTX 3080 Ti,NVIDIA 620.85.02),不能与上面的片段比较;尚未用游戏测试:

| 尺寸 | SR 起始比例 | SR(仅拉伸) | FG x2,中位数 |
|---|---|---|---|
| 1280x720 | 67% | 2.6 ms, 39.8 dB (36.6) | 12.7 ms, 36.7 dB |
| 1920x1080 | 67% | 4.6 ms, 42.4 dB (38.9) | 13.0 ms, 39.2 dB |
| 2560x1440 | 67% | 6.9 ms, 44.4 dB (40.4) | 16.7 ms, 41.1 dB |
| 3840x2160 | 50% | 11.9 ms, 44.2 dB (42.0) | 33.1 ms, 44.0 dB |

像 `build/manual_fg_bench` 那样把帧读回内存时,FG x2 在 2560x1440 需 25.7 ms,在 3840x2160 需 51.5 ms,
而 FLOW MFG 为 20.3 和 42.4 ms。

## 不使用 Wine 或 Proton（实验性）

NVIDIA 只以 Windows DLL 的形式提供 DLSS 5 神经网络。在 **设置** 中选择 **不使用 Proton** 后，它会在 Linux 进程
`dlss5-net`（[`worker/pe_loader.c`](../worker/pe_loader.c)）中运行：该进程加载 `nvngx_dlssnr.dll`，实现它调用的少量 Windows 函数，并把
Vulkan 调用交给驱动。GPU 上的工作量不变，因此省去的是安装 Wine 和建立前缀，而不是 GPU 时间。

- 如果神经网络或 Super Resolution 无法以这种方式启动，应用会改用你上次选择的 Proton 或 Wine，没有则使用找到的第一个。
- DLSS Super Resolution 在同一进程中运行，使用 NVIDIA 公开 SDK 中的 Linux 库（需另外下载，约 60 MB）。
  它需要驱动的 `libnvidia-ngx.so.1`（Arch 上在 `nvidia-utils` 包中）。
- 新版 DLL 可能调用加载器尚未实现的 Windows 函数；`~/.cache/dlss5-liveflow/worker.log` 会列出它们。

## Mesa 的 NVK 驱动（实验性）

使用打过补丁的 Mesa，网络、DLSS 超分辨率和 DLSS FG 也能在开源驱动 NVK 上运行。目前只在 RTX 3080 Ti 和 Mesa 26.3.3 上
做过短时间测试。

NVK 从 Mesa 26.2 起提供实验性的 DLSS 支持（`NVK_EXPERIMENTAL=dlss`，应用会自动设置）。
[`packaging/mesa-nvk-dlss5.patch`](../packaging/mesa-nvk-dlss5.patch) 补上了仍然缺少的部分：

1. **zstd：** DLL 中的 GPU 代码是压缩的，而 NVK 不会解压。
2. **栈和内存窗口：** 网络的程序从一些字段读取这些地址，而 NVK 把这些字段留为零。
3. **常量：** 超分辨率和 FG 的部分程序从一个 NVK 没有绑定的常量区读取常量。
4. **外部函数：** 超分辨率 Linux 库中的 11 个程序（K 模型）引用了一个只存在于 CUDA 中、用于断言失败的函数。NVK 会拒绝这些程序，
   导致边缘出现网格状瑕疵。

仍需安装 NVIDIA 驱动包（Arch 上为 `nvidia-utils`），因为要用到其中的 NGX 文件；不使用 NVIDIA 的内核模块。DLSS FG 还需要 NVIDIA 的 `ptxas`
（Arch 上在 `cuda` 包中，其他发行版在 NVIDIA 的 CUDA Toolkit 中，或用 `LF_PTXAS` 指定路径）：FG 的一部分只带有 RTX 40 的代码，而 NVK 无法编译其余部分。首次启动时会生成
这些代码并保存在应用的缓存中。

应用会自动完成：当 RTX 显卡使用没有补丁（或补丁过时）的 NVK 时，会出现提示并引导至 **NVK 驱动** 页面（首次设置也会多出一步）。
它会检查编译工具、下载 Mesa 源代码（以 SHA512 校验）、只编译 NVK，并在编译结果上运行网络，同时显示进度和日志。驱动安装在
`~/.local/share/dlss5-liveflow/nvk/`，仅供本应用使用；系统的 Mesa 不会改变。用 `VK_DRIVER_FILES` 指定的驱动优先。

如果缺少编译所需的程序，应用会给出 Arch、Fedora 和 Debian 系的安装命令；编译本身只在 Arch 上测试过，`apt` 还需要启用源代码仓库（`deb-src`）。测试只覆盖网络，不包括超分辨率和 FG。

手动进行同样的编译：

```sh
packaging/nvk-build.sh packaging/mesa-nvk-dlss5.patch /tmp/nvk-build "$HOME/.local/share/mesa-nvk-dlss5"
VK_DRIVER_FILES="$HOME/.local/share/mesa-nvk-dlss5/share/vulkan/icd.d/nouveau_icd.x86_64.json" dlss5-liveflow
```

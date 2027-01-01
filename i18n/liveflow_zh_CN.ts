<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_CN">
<context>
    <name>AboutDialog</name>
    <message>
        <location filename="../src/AboutDialog.cpp" line="9"/>
        <source>About DLSS 5 Live Flow</source>
        <translation>关于 DLSS 5 Live Flow</translation>
    </message>
    <message>
        <location filename="../src/AboutDialog.cpp" line="20"/>
        <source>Version %1</source>
        <translation>版本 %1</translation>
    </message>
    <message>
        <location filename="../src/AboutDialog.cpp" line="21"/>
        <source>Applies NVIDIA&apos;s DLSS 5 network live over a window or the whole screen on Linux (KDE Plasma on Wayland), with optional frame generation (FLOW MFG) and DLSS Super Resolution upscaling.</source>
        <translation>在 Linux（KDE Plasma on Wayland）上，将 NVIDIA 的 DLSS 5 神经网络实时应用到窗口或整个屏幕，可选帧生成（FLOW MFG）与 DLSS 超级分辨率放大。</translation>
    </message>
    <message>
        <location filename="../src/AboutDialog.cpp" line="24"/>
        <source>An independent project, not affiliated with NVIDIA or NODIX-TECH. Inspired by the Live Flow of NODIX-TECH&apos;s DLSS 5 Manager, with no code of it.</source>
        <translation>独立项目，与 NVIDIA 或 NODIX-TECH 无关联。灵感来自 NODIX-TECH 的 DLSS 5 Manager 中的 Live Flow，但未使用其任何代码。</translation>
    </message>
    <message>
        <location filename="../src/AboutDialog.cpp" line="31"/>
        <source>License (MIT)</source>
        <translation>许可证（MIT）</translation>
    </message>
    <message>
        <location filename="../src/AboutDialog.cpp" line="34"/>
        <source>NVIDIA&apos;s DLSS DLLs and runtimes, and the NGX SDK library, are under NVIDIA&apos;s terms. dlssg-open (MIT). AMD FidelityFX SDK (MIT). Built with Qt (LGPLv3).</source>
        <translation>NVIDIA 的 DLSS DLL 与运行时以及 NGX SDK 库受 NVIDIA 条款约束。dlssg-open（MIT）。AMD FidelityFX SDK（MIT）。基于 Qt（LGPLv3）构建。</translation>
    </message>
    <message>
        <location filename="../src/AboutDialog.cpp" line="36"/>
        <source>Close</source>
        <translation>关闭</translation>
    </message>
</context>
<context>
    <name>Anr</name>
    <message>
        <location filename="../src/AnrDevice.cpp" line="40"/>
        <source>This ANR version does not work with the app.</source>
        <translation>此版本的 ANR 无法与本应用配合使用。</translation>
    </message>
    <message>
        <location filename="../src/AnrDevice.cpp" line="73"/>
        <source>The graphics card or its driver does not offer Vulkan 1.3.</source>
        <translation>显卡或其驱动不支持 Vulkan 1.3。</translation>
    </message>
    <message>
        <location filename="../src/AnrDevice.cpp" line="89"/>
        <source>The driver lacks %1.</source>
        <translation>驱动缺少 %1。</translation>
    </message>
    <message>
        <location filename="../src/AnrFg.cpp" line="115"/>
        <location filename="../src/AnrSr.cpp" line="54"/>
        <source>ANR does not support this graphics card or driver.</source>
        <translation>ANR 不支持此显卡或驱动。</translation>
    </message>
    <message>
        <location filename="../src/AnrFg.cpp" line="122"/>
        <source>The motion estimate did not start.</source>
        <translation>运动估计未能启动。</translation>
    </message>
    <message>
        <location filename="../src/AnrFg.cpp" line="134"/>
        <source>ANR Frame Generation needs an image of at least 640x360.</source>
        <translation>ANR 帧生成需要至少 640x360 的图像。</translation>
    </message>
    <message>
        <location filename="../src/AnrFg.cpp" line="135"/>
        <source>ANR Frame Generation did not start at this size.</source>
        <translation>ANR 帧生成无法在此尺寸下启动。</translation>
    </message>
    <message>
        <location filename="../src/AnrSdk.cpp" line="31"/>
        <location filename="../src/AnrSdk.cpp" line="38"/>
        <source>Could not unpack the ANR SDK.</source>
        <translation>无法解压 ANR SDK。</translation>
    </message>
</context>
<context>
    <name>Compare</name>
    <message>
        <location filename="../src/Style.cpp" line="235"/>
        <source>Compare before and after the network</source>
        <translation>对比网络处理前后</translation>
    </message>
    <message>
        <location filename="../src/Style.cpp" line="280"/>
        <source>After</source>
        <translation>处理后</translation>
    </message>
    <message>
        <location filename="../src/Style.cpp" line="282"/>
        <source>Before</source>
        <translation>处理前</translation>
    </message>
</context>
<context>
    <name>DlssFg</name>
    <message>
        <location filename="../src/DlssFg.cpp" line="210"/>
        <source>DLSS Frame Generation is not downloaded.</source>
        <translation>DLSS 帧生成尚未下载。</translation>
    </message>
    <message>
        <location filename="../src/DlssFg.cpp" line="213"/>
        <source>On Mesa&apos;s NVK it needs NVIDIA&apos;s ptxas, from the cuda package.</source>
        <translation>在 Mesa 的 NVK 上，它需要 cuda 包中的 NVIDIA ptxas。</translation>
    </message>
    <message>
        <location filename="../src/DlssFg.cpp" line="245"/>
        <source>DLSS Frame Generation needs an NVIDIA GPU.</source>
        <translation>DLSS 帧生成需要 NVIDIA GPU。</translation>
    </message>
    <message>
        <location filename="../src/DlssFg.cpp" line="300"/>
        <source>This GPU or driver does not offer DLSS Frame Generation (on RTX 20/30 it needs dlssg-open, built with the app).</source>
        <translation>此 GPU 或驱动不提供 DLSS 帧生成（在 RTX 20/30 上需要 dlssg-open，随应用一起构建）。</translation>
    </message>
    <message>
        <location filename="../src/DlssFg.cpp" line="396"/>
        <source>This build has no DLSS Frame Generation.</source>
        <translation>此构建版本不包含 DLSS 帧生成。</translation>
    </message>
</context>
<context>
    <name>FsrFg</name>
    <message>
        <location filename="../src/FsrFg.cpp" line="25"/>
        <source>The motion estimate could not start.</source>
        <translation>运动估计无法启动。</translation>
    </message>
    <message>
        <location filename="../src/FsrSynth.cpp" line="197"/>
        <source>Vulkan is not available.</source>
        <translation>Vulkan 不可用。</translation>
    </message>
    <message>
        <location filename="../src/FsrSynth.cpp" line="207"/>
        <source>No NVIDIA GPU with Vulkan 1.3 was found.</source>
        <translation>未找到支持 Vulkan 1.3 的 NVIDIA GPU。</translation>
    </message>
    <message>
        <location filename="../src/FsrSynth.cpp" line="230"/>
        <source>The GPU could not be opened for FSR.</source>
        <translation>无法为 FSR 打开 GPU。</translation>
    </message>
</context>
<context>
    <name>LiveFlow</name>
    <message>
        <location filename="../src/KWinScreencast.cpp" line="112"/>
        <source>Monitor %1 is not connected.</source>
        <translation>显示器 %1 未连接。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="127"/>
        <source>The network stopped responding.</source>
        <translation>神经网络失去响应。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="177"/>
        <location filename="../src/LiveFlow.cpp" line="585"/>
        <source>Screen sharing was interrupted.</source>
        <translation>屏幕共享被中断。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="177"/>
        <source>The captured window was closed.</source>
        <translation>被捕获的窗口已关闭。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="184"/>
        <source>The network was running without Proton: choose a Proton under DLSS 5 network if it happens again.</source>
        <translation>神经网络当时未使用 Proton：如果再次发生，请在“DLSS 5 网络”中选择一个 Proton。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="310"/>
        <source>FPS</source>
        <translation>FPS</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="312"/>
        <source>%1 ms/frame</source>
        <translation>每帧 %1 毫秒</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="313"/>
        <source>DLSS %1 ms</source>
        <translation>DLSS %1 毫秒</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="314"/>
        <source>Input %1 ms</source>
        <translation>输入 %1 毫秒</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="415"/>
        <source>ANR Super Resolution stopped working. Turn it on again, or choose DLSS SR under Super Resolution.</source>
        <translation>ANR 超级分辨率已停止工作。请重新开启，或在“超级分辨率”中选择 DLSS SR。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="482"/>
        <source>DLSS 5 DLL: </source>
        <translation>DLSS 5 DLL: </translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="484"/>
        <location filename="../src/NvkDriver.cpp" line="278"/>
        <source>No Wine/Proton found.</source>
        <translation>未找到 Wine/Proton。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="487"/>
        <source>The network process (nvngx.dll.exe) was not found next to the app.</source>
        <translation>未在应用旁边找到神经网络进程（nvngx.dll.exe）。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="524"/>
        <source>The network did not start without Proton. Using %1.</source>
        <translation>神经网络未能在不使用 Proton 的情况下启动。正在使用 %1。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="543"/>
        <location filename="../src/LiveFlow.cpp" line="747"/>
        <source>ANR Super Resolution is unavailable: %1</source>
        <translation>ANR 超级分辨率不可用：%1</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="590"/>
        <location filename="../src/LiveFlow.cpp" line="601"/>
        <source>Could not open PipeWire.</source>
        <translation>无法打开 PipeWire。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="621"/>
        <location filename="../src/LiveFlow.cpp" line="627"/>
        <source>DLSS Super Resolution was not downloaded. Turn it on again under Super Resolution.</source>
        <translation>DLSS 超级分辨率尚未下载。请在“超级分辨率”中重新开启。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="632"/>
        <source>Could not prepare the network process for DLSS Super Resolution.</source>
        <translation>无法为 DLSS 超级分辨率准备神经网络进程。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="637"/>
        <source>Could not start the network process.</source>
        <translation>无法启动神经网络进程。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="685"/>
        <source>DLSS Frame Generation is unavailable: %1 FLOW MFG is used instead.</source>
        <translation>DLSS 帧生成不可用：%1 已改用 FLOW MFG。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="697"/>
        <source>FSR 3.1 frame generation is unavailable: %1 FLOW MFG is used instead.</source>
        <translation>FSR 3.1 帧生成不可用：%1 已改用 FLOW MFG。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="709"/>
        <source>ANR Frame Generation is unavailable: %1 FLOW MFG is used instead.</source>
        <translation>ANR 帧生成不可用：%1 将改用 FLOW MFG。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="723"/>
        <source>The ANR SDK was not downloaded. Choose ANR again to download it.</source>
        <translation>尚未下载 ANR SDK。请重新选择 ANR 以下载。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="557"/>
        <source>The captured window was not found on the screen. Turn it on again, with the window in front.</source>
        <translation>在屏幕上找不到所捕获的窗口。请将该窗口置于最前，然后重新开启。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="280"/>
        <location filename="../src/LiveFlow.cpp" line="539"/>
        <source>The GPU stopped responding. Turn it on again to start over.</source>
        <translation>GPU 已停止响应。请重新开启以重新开始。</translation>
    </message>
</context>
<context>
    <name>MainWindow</name>
    <message>
        <location filename="../src/MainWindow.cpp" line="47"/>
        <source>Custom</source>
        <translation>自定义</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="50"/>
        <source>Faithful</source>
        <translation>忠实</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="51"/>
        <location filename="../src/MainWindow.cpp" line="317"/>
        <source>Natural</source>
        <translation>自然</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="52"/>
        <source>Strong / Cinematic</source>
        <translation>强烈 / 电影感</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="53"/>
        <source>Extreme / Overdrive</source>
        <translation>极限 / 超频</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="207"/>
        <location filename="../src/MainWindow.cpp" line="645"/>
        <source>Off</source>
        <translation>关</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="206"/>
        <location filename="../src/MainWindow.cpp" line="731"/>
        <source>Turn on</source>
        <translation>开启</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="210"/>
        <location filename="../src/MainWindow.cpp" line="272"/>
        <source>Capture</source>
        <translation>捕获</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="274"/>
        <location filename="../src/MainWindow.cpp" line="647"/>
        <source>Single window</source>
        <translation>单个窗口</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="251"/>
        <location filename="../src/MainWindow.cpp" line="274"/>
        <location filename="../src/MainWindow.cpp" line="647"/>
        <source>Whole screen</source>
        <translation>整个屏幕</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="250"/>
        <location filename="../src/MainWindow.cpp" line="275"/>
        <source>Change window</source>
        <translation>更换窗口</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="276"/>
        <source>Forgets the chosen window: KDE asks again on the next start.</source>
        <translation>清除已选窗口：KDE 会在下次启动时重新询问。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="280"/>
        <source>The monitor captured in whole-screen mode. Auto always takes the primary monitor.</source>
        <translation>整屏模式下捕获的显示器。自动模式始终使用主显示器。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="281"/>
        <source>Monitor</source>
        <translation>显示器</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="285"/>
        <source>In whole-screen mode the effect does not show in recordings or streams (Sunshine/OBS).</source>
        <translation>整屏模式下，效果不会出现在录屏或直播中（Sunshine/OBS）。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="391"/>
        <source>FPS</source>
        <translation>FPS</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="392"/>
        <source>Frame time</source>
        <translation>帧时间</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="393"/>
        <source>DLSS time</source>
        <translation>DLSS 耗时</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="394"/>
        <source>Input latency</source>
        <translation>输入延迟</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="387"/>
        <source>Shows the HUD over the video. Off hides it and keeps the stats you chose.</source>
        <translation>在视频上显示 HUD。关闭后隐藏，并保留所选的统计项。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="391"/>
        <source>Real frames per second, with the generated ones in parentheses.</source>
        <translation>真实帧率，括号内为插帧生成的帧率。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="392"/>
        <source>Average time between real frames.</source>
        <translation>真实帧之间的平均时间。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="393"/>
        <source>Time the DLSS network takes per frame.</source>
        <translation>DLSS 网络每帧耗时。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="314"/>
        <source>How many times the network runs on each frame. Each extra pass costs another full network run.</source>
        <translation>神经网络在每帧上运行的遍数。每多一遍都会额外消耗一次完整的神经网络运行。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="317"/>
        <source>Default</source>
        <translation>默认</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="317"/>
        <source>Cinematic</source>
        <translation>电影感</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="260"/>
        <source>Look</source>
        <translation>外观</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="318"/>
        <source>Style</source>
        <translation>风格</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="301"/>
        <source>Intensity</source>
        <translation>强度</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="301"/>
        <source>Local tone</source>
        <translation>局部色调</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="301"/>
        <source>Local structure</source>
        <translation>局部结构</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="301"/>
        <source>Skin structure</source>
        <translation>皮肤结构</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="210"/>
        <location filename="../src/MainWindow.cpp" line="370"/>
        <location filename="../src/MainWindow.cpp" line="376"/>
        <source>Frame generation</source>
        <translation>帧生成</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="376"/>
        <source>Multiplier</source>
        <translation>倍率</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="376"/>
        <source>Generator</source>
        <translation>生成器</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="210"/>
        <location filename="../src/MainWindow.cpp" line="293"/>
        <source>DLSS 5 network</source>
        <translation>DLSS 5 神经网络</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="322"/>
        <source>Downloads the latest nvngx_dlssnr.dll from the app&apos;s releases, verified by SHA256SUMS.</source>
        <translation>从应用的 releases 下载最新的 nvngx_dlssnr.dll，并通过 SHA256SUMS 校验。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="323"/>
        <source>Checks the app&apos;s releases for a newer nvngx_dlssnr.dll.</source>
        <translation>检查应用的 releases 是否有更新的 nvngx_dlssnr.dll。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="325"/>
        <location filename="../src/MainWindow.cpp" line="537"/>
        <source>Remove</source>
        <translation>移除</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="325"/>
        <source>Forgets the DLL. The download option comes back.</source>
        <translation>忘记该 DLL；下载选项会重新出现。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="352"/>
        <source>Picks the model and the resolution share from the GPU generation. Choosing by hand turns it off.</source>
        <translation>根据 GPU 世代选择模型和分辨率比例。手动选择会关闭此项。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="356"/>
        <source>Auto (GPU)</source>
        <translation>自动 (GPU)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="968"/>
        <source>No valid DLL chosen</source>
        <translation>未选择有效的 DLL</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="324"/>
        <source>Change DLL</source>
        <translation>更换 DLL</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="324"/>
        <source>Picks another nvngx_dlssnr.dll (or the folder holding it).</source>
        <translation>选择另一个 nvngx_dlssnr.dll（或包含它的文件夹）。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="313"/>
        <source>Fast</source>
        <translation>快速</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="61"/>
        <location filename="../src/MainWindow.cpp" line="313"/>
        <source>Quality</source>
        <translation>质量</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="312"/>
        <source>The 310.9.16 DLL has two models. Quality costs about twice the network time per frame.</source>
        <translation>310.9.16 版 DLL 有两个模型。质量模式的每帧神经网络耗时约为两倍。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="318"/>
        <source>Model</source>
        <translation>模型</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="318"/>
        <source>Passes</source>
        <translation>遍数</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="356"/>
        <source>Resolution</source>
        <translation>分辨率</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="356"/>
        <source>Upscaling</source>
        <translation>放大</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="353"/>
        <source>DLSS SR model. Automatic follows NVIDIA: K at Quality and Balanced, M at Performance, L at Ultra Performance.</source>
        <translation>DLSS SR 模型。自动模式遵循 NVIDIA 的选择：质量与均衡用 K，性能用 M，超级性能用 L。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="354"/>
        <source>Automatic</source>
        <translation>自动</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="355"/>
        <source>Preset %1</source>
        <translation>预设 %1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="356"/>
        <source>SR model</source>
        <translation>SR 模型</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="322"/>
        <location filename="../src/MainWindow.cpp" line="1106"/>
        <location filename="../src/MainWindow.cpp" line="1112"/>
        <source>Download</source>
        <translation>下载</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="323"/>
        <location filename="../src/MainWindow.cpp" line="1112"/>
        <source>Update</source>
        <translation>更新</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="189"/>
        <source>Turn on/off</source>
        <translation>开/关</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="190"/>
        <location filename="../src/MainWindow.cpp" line="443"/>
        <source>Open</source>
        <translation>打开</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="191"/>
        <source>Quit</source>
        <translation>退出</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="731"/>
        <source>Turn off</source>
        <translation>关闭</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="674"/>
        <location filename="../src/MainWindow.cpp" line="675"/>
        <source>Starting…</source>
        <translation>正在启动…</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="52"/>
        <source>Strong</source>
        <translation>强烈</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="53"/>
        <source>Extreme</source>
        <translation>极致</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="58"/>
        <source>Ultra Performance</source>
        <translation>超级性能</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="59"/>
        <source>Performance</source>
        <translation>性能</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="60"/>
        <source>Balanced</source>
        <translation>平衡</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="69"/>
        <source>Original detail</source>
        <translation>原始细节</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="210"/>
        <source>Home</source>
        <translation>主页</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="210"/>
        <location filename="../src/MainWindow.cpp" line="346"/>
        <source>Super Resolution</source>
        <translation>Super Resolution</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="210"/>
        <source>Display</source>
        <translation>显示</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="232"/>
        <source>Ctrl+Alt+L turns it on and off</source>
        <translation>Ctrl+Alt+L 开启和关闭</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="256"/>
        <source>None</source>
        <translation>无</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="260"/>
        <source>Game window</source>
        <translation>游戏窗口</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="261"/>
        <source>Generated frames</source>
        <translation>生成帧</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="261"/>
        <source>HUD in the game</source>
        <translation>游戏内 HUD</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="272"/>
        <source>The image that enters the flow. KDE asks which window to use the first time.</source>
        <translation>进入流程的画面。首次使用时 KDE 会询问使用哪个窗口。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="278"/>
        <source>Chosen window</source>
        <translation>已选窗口</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="284"/>
        <source>What to capture</source>
        <translation>捕获内容</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="293"/>
        <source>The game&apos;s look. Pick a starting point and adjust what you like.</source>
        <translation>游戏的画面风格。选择一个起点，再按喜好调整。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="348"/>
        <source>DLSS SR is NVIDIA&apos;s; ANR SR is Apex Neural Rendering&apos;s, for single-player and offline games only. Original detail keeps the game&apos;s own image and adds only what the network changed; it downloads nothing.</source>
        <translation>DLSS SR 来自 NVIDIA；ANR SR 来自 Apex Neural Rendering，仅适用于单机和离线游戏。原始细节保留游戏自身的图像，只叠加神经网络带来的变化；无需下载。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="370"/>
        <source>In-between frames created from each pair of the game&apos;s real frames.</source>
        <translation>在游戏的每两个真实帧之间生成的中间帧。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="385"/>
        <source>Display and HUD</source>
        <translation>显示与 HUD</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="385"/>
        <source>What shows over the video.</source>
        <translation>显示在画面上方的内容。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="388"/>
        <source>Show the HUD</source>
        <translation>显示 HUD</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="645"/>
        <source>%1 ms</source>
        <translation>%1 毫秒</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="648"/>
        <source>%1, %2</source>
        <comment>look, milliseconds</comment>
        <translation>%1，%2</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="651"/>
        <source>With the HUD</source>
        <translation>显示 HUD</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="651"/>
        <source>No HUD</source>
        <translation>无 HUD</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="665"/>
        <source>Ready to turn on</source>
        <translation>准备就绪</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="666"/>
        <source>Open the game and click Turn on.</source>
        <translation>打开游戏，然后点击“开启”。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="667"/>
        <source>Open the game and click Turn on. KDE asks which window to use.</source>
        <translation>打开游戏，然后点击“开启”。KDE 会询问使用哪个窗口。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="668"/>
        <source>Open the game and click Turn on. The window you chose last time is used again.</source>
        <translation>打开游戏，然后点击“开启”。将再次使用你上次选择的窗口。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="674"/>
        <location filename="../src/MainWindow.cpp" line="675"/>
        <source>On</source>
        <translation>已开启</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="676"/>
        <source>The network is getting ready.</source>
        <translation>网络正在准备。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="678"/>
        <source>%1 fps in the game, %2 fps on screen</source>
        <translation>游戏 %1 fps，屏幕 %2 fps</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="678"/>
        <location filename="../src/MainWindow.cpp" line="679"/>
        <source>%1 fps on screen</source>
        <translation>屏幕 %1 fps</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="680"/>
        <source>The DLSS 5 network takes %1 per frame.</source>
        <translation>DLSS 5 神经网络每帧耗时 %1。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="681"/>
        <source>%1 from the game and %2 generated by %3.</source>
        <translation>%1 帧来自游戏，%2 帧由 %3 生成。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="682"/>
        <source>Only the game&apos;s own frames.</source>
        <translation>仅游戏自身的帧。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="739"/>
        <source>Menu</source>
        <translation>菜单</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="472"/>
        <source>Language</source>
        <translation>语言</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="139"/>
        <location filename="../src/MainWindow.cpp" line="421"/>
        <source>Fix it</source>
        <translation>解决</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="210"/>
        <location filename="../src/MainWindow.cpp" line="428"/>
        <source>Settings</source>
        <translation>设置</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="210"/>
        <source>NVK driver</source>
        <translation>NVK 驱动</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="233"/>
        <source>From anywhere, also in a game.</source>
        <translation>在任何地方都有效,游戏中也可以。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1103"/>
        <source>Downloads DLSS Super Resolution (~60 MB) from NVIDIA&apos;s public DLSS SDK on GitHub.</source>
        <translation>从 NVIDIA 在 GitHub 上的公开 DLSS SDK 下载 DLSS 超级分辨率（约 60 MB）。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="418"/>
        <source>Compiling the patched NVK driver. You can keep using the app.</source>
        <translation>正在编译打过补丁的 NVK 驱动。您可以继续使用应用。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="346"/>
        <source>The network runs smaller and Super Resolution brings the image back to the window&apos;s size.</source>
        <translation>网络以较小尺寸运行，再由超级分辨率将图像还原到窗口尺寸。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="347"/>
        <source>Runs the network at a lower resolution and uses the upscaler chosen below (downloaded the first time) to bring it back to the window&apos;s size.</source>
        <translation>以较低分辨率运行网络，并使用下方所选的放大器（首次使用时下载）还原到窗口尺寸。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="356"/>
        <source>Upscaler</source>
        <translation>放大器</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="374"/>
        <source>FLOW MFG is made for captured images; DLSS FG is NVIDIA&apos;s (downloaded on first use); FSR 3.1 FG is AMD&apos;s (x2 only); ANR FG is Apex Neural Rendering&apos;s (downloaded on first use).</source>
        <translation>FLOW MFG 专为捕获的图像设计；DLSS FG 来自 NVIDIA（首次使用时下载）；FSR 3.1 FG 来自 AMD（仅 x2）；ANR FG 来自 Apex Neural Rendering（首次使用时下载）。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="394"/>
        <source>From the capture to the frame&apos;s turn on screen, with the wait for generated frames. The game&apos;s own latency before the capture is not counted.</source>
        <translation>从捕获到该帧在屏幕上显示的时刻，包含等待生成帧的时间。游戏在捕获前的延迟不计入。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="419"/>
        <source>Your patched NVK driver is outdated. Super Resolution and DLSS FG can fail with it.</source>
        <translation>您的 NVK 补丁驱动已过时。使用它时超分辨率和 DLSS FG 可能出错。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="420"/>
        <source>DLSS 5 needs a patched NVK driver, and yours does not have the patch.</source>
        <translation>DLSS 5 需要打过补丁的 NVK 驱动，而您的驱动没有该补丁。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="421"/>
        <source>See progress</source>
        <translation>查看进度</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="428"/>
        <source>How the network runs on this computer, and how the app behaves.</source>
        <translation>神经网络在这台电脑上的运行方式,以及应用的行为。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="434"/>
        <source>Running the network</source>
        <translation>运行神经网络</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="435"/>
        <source>With Proton or Wine</source>
        <translation>使用 Proton 或 Wine</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="435"/>
        <source>The most tested way.</source>
        <translation>测试最充分的方式。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="436"/>
        <source>Without Proton</source>
        <translation>不使用 Proton</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="436"/>
        <source>Not included in this build of the app.</source>
        <translation>此版本的应用未包含。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="436"/>
        <source>Native on Linux. Experimental.</source>
        <translation>在 Linux 上原生运行。实验性。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="438"/>
        <source>The Wine or Proton the network runs in.</source>
        <translation>运行神经网络的 Wine 或 Proton。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="439"/>
        <source>Recreate</source>
        <translation>重新创建</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="439"/>
        <source>Deletes the app&apos;s own Wine prefix; the next start makes a new one, in about a minute. Your games&apos; prefixes are not touched.</source>
        <translation>删除应用自己的 Wine 前缀;下次开启时会新建一个,约需一分钟。不会影响游戏的前缀。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="440"/>
        <source>Proton or Wine</source>
        <translation>Proton 或 Wine</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="440"/>
        <source>The app&apos;s Wine prefix</source>
        <translation>应用的 Wine 前缀</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="443"/>
        <source>Compile or test the patched copy of Mesa&apos;s NVK that DLSS 5 needs.</source>
        <translation>编译或测试 DLSS 5 所需的 Mesa NVK 补丁版。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="445"/>
        <source>Patched NVK</source>
        <translation>NVK 补丁版</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="450"/>
        <source>Prefix deleted. The next start with Proton or Wine makes a new one.</source>
        <translation>前缀已删除。下次使用 Proton 或 Wine 开启时会新建。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="450"/>
        <source>Could not delete the prefix.</source>
        <translation>无法删除前缀。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="455"/>
        <source>App</source>
        <translation>应用</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="463"/>
        <source>Starts in the tray when you log in. The effect stays off until you turn it on.</source>
        <translation>登录时在托盘中启动。效果保持关闭,直到你开启。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="469"/>
        <source>Closing the window keeps the app and the effect running. Off: closing quits the app.</source>
        <translation>关闭窗口后应用和效果继续运行。关闭此项:关闭窗口即退出应用。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="472"/>
        <source>Open with the system</source>
        <translation>随系统启动</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="472"/>
        <source>Keep in the tray when closed</source>
        <translation>关闭时保留在托盘</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="474"/>
        <source>Open KDE&apos;s shortcuts</source>
        <translation>打开 KDE 快捷键</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="474"/>
        <source>The shortcut that turns the effect on and off belongs to KDE: it is changed in System Settings.</source>
        <translation>开关效果的快捷键由 KDE 管理:请在系统设置中更改。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="476"/>
        <source>Keyboard shortcut</source>
        <translation>键盘快捷键</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="480"/>
        <source>Game presets</source>
        <translation>游戏预设</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="485"/>
        <source>Help with a problem</source>
        <translation>问题排查</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="486"/>
        <source>Open the logs folder</source>
        <translation>打开日志文件夹</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="487"/>
        <source>Copy system information</source>
        <translation>复制系统信息</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="487"/>
        <source>Versions of the app, the system, the driver and the DLLs, to paste in a bug report. Nothing is sent.</source>
        <translation>应用、系统、驱动和 DLL 的版本,可粘贴到错误报告中。不会发送任何内容。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="488"/>
        <source>What to attach to a bug report.</source>
        <translation>错误报告需要附上的内容。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="494"/>
        <source>Copied. Paste it in the report.</source>
        <translation>已复制。请粘贴到报告中。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="504"/>
        <source>%1 (not found)</source>
        <translation>%1(未找到)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="519"/>
        <source>No Wine or Proton found. Install a Proton in Steam or the wine package.</source>
        <translation>未找到 Wine 或 Proton。请在 Steam 中安装 Proton,或安装 wine 软件包。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="520"/>
        <source>Super Resolution is on, so the network runs in %1 for now.</source>
        <translation>Super Resolution 已开启,因此神经网络目前在 %1 中运行。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="521"/>
        <source>The one you chose is not on this computer any more. %1 is used.</source>
        <translation>你选择的版本已不在这台电脑上。当前使用 %1。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="522"/>
        <source>Super Resolution needs another file for this choice. Its download is on the Super Resolution page.</source>
        <translation>此选择需要另一个 Super Resolution 文件。可在 Super Resolution 页面下载。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="541"/>
        <source>None yet. With a game on, use Menu, Save preset for this game.</source>
        <translation>暂无。捕获游戏时,使用菜单中的“为当前游戏保存预设”。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="670"/>
        <location filename="../src/MainWindow.cpp" line="671"/>
        <source>Paused</source>
        <translation>已暂停</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="672"/>
        <source>The game&apos;s window is not in front. The effect comes back when it is.</source>
        <translation>游戏窗口不在最前面。回到最前面时效果会恢复。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="676"/>
        <source>Preparing ANR. The first time takes about 15 seconds.</source>
        <translation>正在准备 ANR。首次约需 15 秒。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="744"/>
        <source>Save preset for this game</source>
        <translation>为当前游戏保存预设</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="745"/>
        <source>Remove this game&apos;s preset</source>
        <translation>删除当前游戏的预设</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="749"/>
        <source>About</source>
        <translation>关于</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="763"/>
        <source>Auto (primary: %1)</source>
        <translation>自动（主显示器：%1）</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="767"/>
        <source>%1 (not connected)</source>
        <translation>%1（未连接）</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="967"/>
        <source>nvngx_dlssnr.dll, version %1</source>
        <translation>nvngx_dlssnr.dll，版本 %1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="997"/>
        <source>Downloading the DLSS 5 network…</source>
        <translation>正在下载 DLSS 5 神经网络…</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1021"/>
        <source>The DLSS 5 network is up to date (version %1).</source>
        <translation>DLSS 5 神经网络已是最新（版本 %1）。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1079"/>
        <source>Checking for a newer DLSS Super Resolution…</source>
        <translation>正在检查更新的 DLSS 超级分辨率…</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1090"/>
        <source>Could not check for updates: </source>
        <translation>无法检查更新： </translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1076"/>
        <location filename="../src/MainWindow.cpp" line="1092"/>
        <source>DLSS Super Resolution is up to date.</source>
        <translation>DLSS 超级分辨率已是最新。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1101"/>
        <source>Nothing to download</source>
        <translation>无需下载</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1102"/>
        <source>Downloads the ANR SDK (~56 MB) from its release on GitHub, or uses the one in your Downloads folder.</source>
        <translation>从 GitHub 发布页下载 ANR SDK（约 56 MB），或使用“下载”文件夹中已有的文件。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1105"/>
        <source>ANR SDK, version %1</source>
        <translation>ANR SDK，版本 %1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1105"/>
        <source>ANR SDK, not downloaded</source>
        <translation>ANR SDK，未下载</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1111"/>
        <source>DLSS Super Resolution, version %1</source>
        <translation>DLSS Super Resolution，版本 %1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1111"/>
        <source>DLSS Super Resolution, not downloaded</source>
        <translation>DLSS Super Resolution，未下载</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1117"/>
        <location filename="../src/MainWindow.cpp" line="1153"/>
        <location filename="../src/MainWindow.cpp" line="1168"/>
        <location filename="../src/MainWindow.cpp" line="1193"/>
        <source>Downloading %1…</source>
        <translation>正在下载 %1…</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1119"/>
        <location filename="../src/MainWindow.cpp" line="1155"/>
        <location filename="../src/MainWindow.cpp" line="1170"/>
        <location filename="../src/MainWindow.cpp" line="1195"/>
        <source>Downloading %1… %2%</source>
        <translation>正在下载 %1… %2%</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1153"/>
        <location filename="../src/MainWindow.cpp" line="1155"/>
        <location filename="../src/MainWindow.cpp" line="1193"/>
        <location filename="../src/MainWindow.cpp" line="1195"/>
        <source>the ANR SDK (~56 MB)</source>
        <translation>ANR SDK（约 56 MB）</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1160"/>
        <location filename="../src/MainWindow.cpp" line="1202"/>
        <source>Could not get the ANR SDK: </source>
        <translation>无法获取 ANR SDK：</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1168"/>
        <location filename="../src/MainWindow.cpp" line="1170"/>
        <source>NVIDIA DLSS Super Resolution (~60 MB)</source>
        <translation>NVIDIA DLSS 超级分辨率（约 60 MB）</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1175"/>
        <source>Could not download DLSS Super Resolution: </source>
        <translation>无法下载 DLSS 超级分辨率： </translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1182"/>
        <source>AMD FSR 3.1 frame generation, on FLOW MFG&apos;s motion estimate. x2 only; the HUD comes out softer than with FLOW MFG.</source>
        <translation>AMD FSR 3.1 帧生成，使用 FLOW MFG 的运动估计。仅支持 x2；HUD 会比 FLOW MFG 偏软。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1185"/>
        <source>ANR frame generation, on FLOW MFG&apos;s motion estimate. For single-player and offline games only.</source>
        <translation>ANR 帧生成，使用 FLOW MFG 的运动估计。仅适用于单机和离线游戏。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1210"/>
        <source>NVIDIA DLSS Frame Generation (~7 MB)</source>
        <translation>NVIDIA DLSS 帧生成（约 7 MB）</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1216"/>
        <source>Could not download DLSS Frame Generation: </source>
        <translation>无法下载 DLSS 帧生成： </translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1223"/>
        <source>Restarting the app to turn DLSS Frame Generation on for this GPU…</source>
        <translation>正在重启应用，为此 GPU 开启 DLSS 帧生成…</translation>
    </message>
</context>
<context>
    <name>NgxDll</name>
    <message>
        <location filename="../src/NgxDll.cpp" line="49"/>
        <source>The file does not exist.</source>
        <translation>文件不存在。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="50"/>
        <source>Could not open the file.</source>
        <translation>无法打开文件。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="52"/>
        <source>The file is not a valid Windows DLL.</source>
        <translation>该文件不是有效的 Windows DLL。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="57"/>
        <source>The DLL is not 64-bit.</source>
        <translation>该 DLL 不是 64 位。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="74"/>
        <source>The DLL has no NVSDK_NGX_VULKAN_Init_Ext (it is not the DLSS 5 network).</source>
        <translation>该 DLL 缺少 NVSDK_NGX_VULKAN_Init_Ext（它不是 DLSS 5 神经网络）。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="92"/>
        <source>This DLSS 5 network version (%1) is not supported: the app does not recognise its code.</source>
        <translation>不支持此 DLSS 5 神经网络版本（%1）：应用无法识别其代码。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="116"/>
        <source>No nvngx_dlssnr.dll there.</source>
        <translation>该位置没有 nvngx_dlssnr.dll。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="118"/>
        <source>This file will not do: </source>
        <translation>此文件不可用： </translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="126"/>
        <source>Could not copy the DLL to </source>
        <translation>无法将 DLL 复制到 </translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="131"/>
        <source>DLSS 5 found (version %1).</source>
        <translation>已找到 DLSS 5（版本 %1）。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="237"/>
        <source>The latest release has no DLL or checksums.</source>
        <translation>最新的 release 没有 DLL 或校验和。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="294"/>
        <source>No space for the temporary download.</source>
        <translation>没有空间存放临时下载。</translation>
    </message>
    <message>
        <location filename="../src/AnrSdk.cpp" line="25"/>
        <location filename="../src/MainWindow.cpp" line="1216"/>
        <location filename="../src/NgxDll.cpp" line="324"/>
        <location filename="../src/OptiScaler.cpp" line="462"/>
        <location filename="../src/OptiScaler.cpp" line="479"/>
        <location filename="../src/OptiScaler.cpp" line="520"/>
        <source>Checksum mismatch: the download was rejected.</source>
        <translation>校验和不符：下载已被拒绝。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="327"/>
        <source>Could not unpack the release (no unzip nor bsdtar?).</source>
        <translation>无法解包 release（没有 unzip 或 bsdtar？）。</translation>
    </message>
</context>
<context>
    <name>NvkBuilder</name>
    <message>
        <location filename="../src/NvkDriver.cpp" line="101"/>
        <source>Could not start the build (bash was not found).</source>
        <translation>无法开始编译（未找到 bash）。</translation>
    </message>
    <message>
        <location filename="../src/NvkDriver.cpp" line="112"/>
        <source>The network did not answer within 60 s.</source>
        <translation>神经网络在 60 秒内未应答。</translation>
    </message>
    <message>
        <location filename="../src/NvkDriver.cpp" line="174"/>
        <source>Could not write to %1.</source>
        <translation>无法写入 %1。</translation>
    </message>
    <message>
        <location filename="../src/NvkDriver.cpp" line="213"/>
        <source>Some programs needed to compile Mesa are missing.</source>
        <translation>缺少编译 Mesa 所需的一些程序。</translation>
    </message>
    <message>
        <location filename="../src/NvkDriver.cpp" line="214"/>
        <source>Could not download Mesa. Check the connection and try again.</source>
        <translation>无法下载 Mesa。请检查网络连接后重试。</translation>
    </message>
    <message>
        <location filename="../src/NvkDriver.cpp" line="215"/>
        <source>The build stopped with an error. The log says where.</source>
        <translation>编译因错误而停止。日志中有具体位置。</translation>
    </message>
    <message>
        <location filename="../src/NvkDriver.cpp" line="235"/>
        <source>The driver was built, but Vulkan did not load it.</source>
        <translation>驱动已编译，但 Vulkan 没有加载它。</translation>
    </message>
    <message>
        <location filename="../src/NvkDriver.cpp" line="236"/>
        <source>No DLSS 5 network installed yet: the driver was not tested.</source>
        <translation>尚未安装 DLSS 5 网络：驱动未经测试。</translation>
    </message>
    <message>
        <location filename="../src/NvkDriver.cpp" line="238"/>
        <source>Testing the DLSS 5 network on this driver…</source>
        <translation>正在此驱动上测试 DLSS 5 网络…</translation>
    </message>
    <message>
        <location filename="../src/NvkDriver.cpp" line="252"/>
        <source>%1 frames, %2 ms per frame at best, mean change in the picture %3 of 255</source>
        <translation>%1 帧，最快每帧 %2 毫秒，画面平均变化 %3（满值 255）</translation>
    </message>
    <message>
        <location filename="../src/NvkDriver.cpp" line="254"/>
        <source>The network ran, but the picture that came back is wrong.</source>
        <translation>网络已运行，但返回的画面不正确。</translation>
    </message>
    <message>
        <location filename="../src/NvkDriver.cpp" line="264"/>
        <source>Could not start the network process.</source>
        <translation>无法启动神经网络进程。</translation>
    </message>
    <message>
        <location filename="../src/NvkDriver.cpp" line="323"/>
        <source>Cancelled.</source>
        <translation>已取消。</translation>
    </message>
</context>
<context>
    <name>NvkPanel</name>
    <message>
        <location filename="../src/NvkPanel.cpp" line="39"/>
        <source>Copy command</source>
        <translation>复制命令</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="40"/>
        <source>Check again</source>
        <translation>重新检查</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="58"/>
        <source>Test again</source>
        <translation>再次测试</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="59"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="60"/>
        <source>Copy log</source>
        <translation>复制日志</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="61"/>
        <source>Downloads about 100 MB and can take several minutes</source>
        <translation>约需下载 100 MB，可能需要几分钟</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="66"/>
        <source>Build log</source>
        <translation>编译日志</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="87"/>
        <source>Compiling the patched NVK</source>
        <translation>正在编译打过补丁的 NVK</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="87"/>
        <source>Testing on your GPU</source>
        <translation>正在你的 GPU 上测试</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="88"/>
        <source>The patched NVK is in use</source>
        <translation>正在使用打过补丁的 NVK</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="88"/>
        <source>The patched NVK is outdated</source>
        <translation>NVK 补丁版本已过时</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="88"/>
        <source>The NVK driver needs a patch</source>
        <translation>NVK 驱动需要补丁</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="89"/>
        <source>DLSS 5 runs on this driver. Compile it again only if something in it stopped working.</source>
        <translation>DLSS 5 可在此驱动上运行。仅当它出现问题时才需要重新编译。</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="90"/>
        <source>The driver in use has only part of the patch. Super Resolution and DLSS FG can fail with it, or even crash the GPU. The app can compile the current one.</source>
        <translation>当前驱动只包含部分补丁。使用它时超分辨率和 DLSS FG 可能出错，甚至导致显卡崩溃。应用可以编译最新版本。</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="91"/>
        <source>Your card runs on Mesa&apos;s NVK, and DLSS 5 only works on it with a patch. The app can compile a patched copy in a folder of its own, used only by Live Flow. Your system&apos;s Mesa does not change.</source>
        <translation>您的显卡使用 Mesa 的 NVK，DLSS 5 只有在打过补丁后才能在其上运行。应用可以在自己的文件夹中编译一份打过补丁的副本，仅供 Live Flow 使用。系统的 Mesa 不会改变。</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="92"/>
        <source>Checking what is needed</source>
        <translation>正在检查所需程序</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="92"/>
        <source>Downloading Mesa</source>
        <translation>正在下载 Mesa</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="92"/>
        <source>Preparing the build</source>
        <translation>正在准备编译</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="92"/>
        <source>Compiling</source>
        <translation>正在编译</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="92"/>
        <source>Installing in the app&apos;s folder</source>
        <translation>正在安装到应用文件夹</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="92"/>
        <source>Testing the DLSS 5 network</source>
        <translation>正在测试 DLSS 5 网络</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="94"/>
        <source>Step %1 of %2: %3</source>
        <translation>第 %1 步，共 %2 步：%3</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="99"/>
        <source>Before compiling, install what is missing on this computer: %1. Run this command in a terminal:</source>
        <translation>编译前，请安装此电脑上缺少的程序：%1。在终端中运行此命令：</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="100"/>
        <source>Before compiling, install what is missing on this computer: %1. Use your system&apos;s package manager.</source>
        <translation>编译前，请安装此电脑上缺少的程序：%1。请使用系统的软件包管理器。</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="103"/>
        <source>This command also needs the source repositories (deb-src) enabled in apt.</source>
        <translation>此命令还需要在 apt 中启用源代码仓库（deb-src）。</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="104"/>
        <source>Not tested on this distribution yet, only on Arch Linux and its derivatives.</source>
        <translation>尚未在此发行版上测试，仅在 Arch Linux 及其衍生版上测试过。</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="107"/>
        <source>The test passed: %1 ms per frame at best.</source>
        <translation>测试通过：最快每帧 %1 毫秒。</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="108"/>
        <source>The driver is ready. The next step tests it.</source>
        <translation>驱动已就绪。下一步将进行测试。</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="109"/>
        <source>The driver is ready, but not tested. Install the DLSS 5 network, then click Test again.</source>
        <translation>驱动已就绪，但尚未测试。请安装 DLSS 5 网络，然后点击“再次测试”。</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="111"/>
        <source>Compile again</source>
        <translation>重新编译</translation>
    </message>
    <message>
        <location filename="../src/NvkPanel.cpp" line="111"/>
        <source>Compile the patched NVK</source>
        <translation>编译打过补丁的 NVK</translation>
    </message>
</context>
<context>
    <name>OptiPanel</name>
    <message>
        <location filename="../src/OptiPanel.cpp" line="56"/>
        <source>With OptiScaler</source>
        <translation>已安装 OptiScaler</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="84"/>
        <source>Puts DLSS 5 inside the game itself, without capturing the screen. Pick a game.</source>
        <translation>把 DLSS 5 放进游戏本身，无需捕获屏幕。请选择一个游戏。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="86"/>
        <location filename="../src/OptiPanel.cpp" line="86"/>
        <source>Search</source>
        <translation>搜索</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="87"/>
        <location filename="../src/OptiPanel.cpp" line="171"/>
        <source>Choose a game folder</source>
        <translation>选择游戏文件夹</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="87"/>
        <source>Search again</source>
        <translation>重新查找</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="93"/>
        <source>The downloads are kept to install in another game without getting them again. The games are not touched.</source>
        <translation>保留下载的文件，以便安装到其他游戏时无需重新下载。删除它们不会影响游戏。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="98"/>
        <source>All games</source>
        <translation>所有游戏</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="108"/>
        <source>The folder of the game&apos;s own .exe, where OptiScaler goes.</source>
        <translation>游戏自身 .exe 所在的文件夹，OptiScaler 将安装在这里。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="109"/>
        <source>Other folder</source>
        <translation>其他文件夹</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="110"/>
        <source>Game&apos;s program</source>
        <translation>游戏程序</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="116"/>
        <source>Kernels and DLSS 5 DLL of your choice</source>
        <translation>可自选内核和 DLSS 5 DLL</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="117"/>
        <source>Comes with the DLSS 5 DLL</source>
        <translation>自带 DLSS 5 DLL</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="126"/>
        <source>Version</source>
        <translation>版本</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="127"/>
        <source>nvngx_dlssnr.dll, which OptiScaler F5 does not bring. It is downloaded and checked.</source>
        <translation>nvngx_dlssnr.dll，OptiScaler F5 不包含此文件。应用会下载并校验它。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="128"/>
        <source>DLSS 5 DLL</source>
        <translation>DLSS 5 DLL</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="131"/>
        <source>The name the game loads OptiScaler by. Try another one when OptiScaler does not open, or when a mod already uses this one.</source>
        <translation>游戏加载 OptiScaler 时使用的文件名。如果 OptiScaler 没有启动，或已有模组占用此名称，请换一个。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="133"/>
        <source>Load as</source>
        <translation>加载名称</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="135"/>
        <source>Try again</source>
        <translation>重试</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="150"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="150"/>
        <source>Remove</source>
        <translation>移除</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="151"/>
        <source>Takes OptiScaler out and puts the game&apos;s own files back.</source>
        <translation>移除 OptiScaler，并恢复游戏原有的文件。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="158"/>
        <source>To finish</source>
        <translation>最后几步</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="159"/>
        <source>1. Put this in the game&apos;s launch options in Steam. What is already there goes before %command%, which appears only once.</source>
        <translation>1. 将以下内容填入 Steam 中该游戏的启动选项。原有内容放在 %command% 之前，%command% 只能出现一次。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="162"/>
        <source>Copy</source>
        <translation>复制</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="162"/>
        <source>Open the game&apos;s properties in Steam</source>
        <translation>在 Steam 中打开游戏属性</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="164"/>
        <source>2. In the game, turn DLSS on, press Insert and turn on Neural Rendering. Kernels are picked on its Kernels page.</source>
        <translation>2. 在游戏中开启 DLSS，按 Insert 键并打开 Neural Rendering。内核在其 Kernels 页面中选择。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="165"/>
        <source>3. Keep Live Flow&apos;s own effect off in this game, or the image goes through the network twice.</source>
        <translation>3. 在此游戏中请关闭 Live Flow 自身的效果，否则画面会经过网络两次。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="175"/>
        <source>The folder of the game&apos;s .exe</source>
        <translation>游戏 .exe 所在的文件夹</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="220"/>
        <source>Looking for your Steam games…</source>
        <translation>正在查找 Steam 游戏…</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="242"/>
        <source>No Steam game found on this computer. Choose the game&apos;s folder.</source>
        <translation>此电脑上未找到 Steam 游戏。请选择游戏文件夹。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="242"/>
        <source>No game with this name.</source>
        <translation>没有此名称的游戏。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="276"/>
        <source>This game has an anti-cheat. OptiScaler can stop it from opening or get your account banned: do not use it online.</source>
        <translation>此游戏带有反作弊。OptiScaler 可能导致游戏无法启动或账号被封禁：请勿在线使用。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="277"/>
        <source>No 64-bit Windows program found here. OptiScaler does not work in native Linux games. If this is a Windows game, choose the folder of its .exe.</source>
        <translation>此处未找到 64 位 Windows 程序。OptiScaler 不适用于 Linux 原生游戏。如果这是 Windows 游戏，请选择其 .exe 所在的文件夹。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="316"/>
        <source>%1, published on %2</source>
        <translation>%1，发布于 %2</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="317"/>
        <source>Asking GitHub for the release…</source>
        <translation>正在向 GitHub 查询版本…</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="317"/>
        <source>Could not get the release: %1</source>
        <translation>无法获取版本信息：%1</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="323"/>
        <source>untested</source>
        <translation>未测试</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="325"/>
        <source>None, I will copy it myself</source>
        <translation>不下载，我自行复制</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="342"/>
        <source>Does not run on RTX %1</source>
        <translation>无法在 RTX %1 上运行</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="342"/>
        <source>Comes with OptiScaler</source>
        <translation>OptiScaler 自带</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="349"/>
        <source>Optional kernels and weights</source>
        <translation>可选内核与权重</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="349"/>
        <source>Optional parts</source>
        <translation>可选组件</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="351"/>
        <source>Sets marked RTX 30+ also need wilsjo2&apos;s kernels (%1), downloaded once. Their authors tested them only on RTX 50.</source>
        <translation>标有 RTX 30+ 的内核还需要 wilsjo2 的内核（%1），只需下载一次。作者仅在 RTX 50 上测试过。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="367"/>
        <source>Delete the downloads (%1)</source>
        <translation>删除下载的文件（%1）</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="372"/>
        <source>Looking for the game&apos;s program…</source>
        <translation>正在查找游戏程序…</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="373"/>
        <source>%1 %2 installed. There is a newer one.</source>
        <translation>已安装 %1 %2。有更新的版本。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="373"/>
        <source>%1 %2 installed</source>
        <translation>已安装 %1 %2</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="374"/>
        <source>Has an OptiScaler installed by hand as %1. Installing here puts it aside.</source>
        <translation>已手动安装 OptiScaler（%1）。在此安装会将其另行保存。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="374"/>
        <source>Without OptiScaler</source>
        <translation>未安装 OptiScaler</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="375"/>
        <source>Without nvngx_dlssnr.dll in the game&apos;s folder, DLSS 5 does not turn on.</source>
        <translation>游戏文件夹中没有 nvngx_dlssnr.dll 时，DLSS 5 无法启用。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="376"/>
        <source>Only NVIDIA&apos;s own file is signed. The others were changed by the community to run on older cards.</source>
        <translation>只有 NVIDIA 原版文件带有签名。其他文件由社区修改，以便在较旧的显卡上运行。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="378"/>
        <source>Downloading</source>
        <translation>正在下载</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="378"/>
        <source>Checking and unpacking</source>
        <translation>正在校验并解压</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="378"/>
        <source>Copying to the game</source>
        <translation>正在复制到游戏</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="381"/>
        <source>Install</source>
        <translation>安装</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="381"/>
        <source>Update</source>
        <translation>更新</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="381"/>
        <source>Apply</source>
        <translation>应用</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="385"/>
        <source>Downloads %1. Close the game first.</source>
        <translation>将下载 %1。请先关闭游戏。</translation>
    </message>
    <message>
        <location filename="../src/OptiPanel.cpp" line="385"/>
        <source>Already downloaded. Close the game first.</source>
        <translation>已下载。请先关闭游戏。</translation>
    </message>
</context>
<context>
    <name>OptiScaler</name>
    <message>
        <location filename="../src/OptiScaler.cpp" line="171"/>
        <source>REFramework patch, for Capcom&apos;s RE Engine games</source>
        <translation>REFramework 补丁，用于 Capcom 的 RE Engine 游戏</translation>
    </message>
    <message>
        <location filename="../src/OptiScaler.cpp" line="172"/>
        <source>DLSS SR and RR acceleration</source>
        <translation>DLSS SR 与 RR 加速</translation>
    </message>
    <message>
        <location filename="../src/OptiScaler.cpp" line="176"/>
        <location filename="../src/OptiScaler.cpp" line="194"/>
        <source>Model weights (other looks)</source>
        <translation>模型权重（其他风格）</translation>
    </message>
    <message>
        <location filename="../src/OptiScaler.cpp" line="183"/>
        <source>This release has no download the app knows.</source>
        <translation>此版本没有应用可识别的下载文件。</translation>
    </message>
    <message>
        <location filename="../src/OptiScaler.cpp" line="221"/>
        <source>The download is not the OptiScaler the app knows.</source>
        <translation>下载的文件不是应用可识别的 OptiScaler。</translation>
    </message>
    <message>
        <location filename="../src/OptiScaler.cpp" line="235"/>
        <location filename="../src/OptiScaler.cpp" line="504"/>
        <source>%1 is not in its download.</source>
        <translation>下载的文件中没有 %1。</translation>
    </message>
    <message>
        <location filename="../src/OptiScaler.cpp" line="273"/>
        <source>Not enough space in the game&apos;s disk.</source>
        <translation>游戏所在磁盘空间不足。</translation>
    </message>
    <message>
        <location filename="../src/OptiScaler.cpp" line="289"/>
        <location filename="../src/OptiScaler.cpp" line="318"/>
        <source>Could not write to the game&apos;s folder.</source>
        <translation>无法写入游戏文件夹。</translation>
    </message>
    <message>
        <location filename="../src/OptiScaler.cpp" line="305"/>
        <source>Could not write %1 in the game&apos;s folder. Is the game open?</source>
        <translation>无法在游戏文件夹中写入 %1。游戏是否正在运行？</translation>
    </message>
    <message>
        <location filename="../src/OptiScaler.cpp" line="340"/>
        <source>Could not remove every file. Is the game open?</source>
        <translation>无法移除所有文件。游戏是否正在运行？</translation>
    </message>
    <message>
        <location filename="../src/OptiScaler.cpp" line="418"/>
        <source>GitHub refused the request: too many in the last hour. Try again later.</source>
        <translation>GitHub 拒绝了请求：过去一小时内请求过多。请稍后再试。</translation>
    </message>
    <message>
        <location filename="../src/OptiScaler.cpp" line="446"/>
        <source>Not enough space for the download in %1.</source>
        <translation>%1 中没有足够的空间存放下载文件。</translation>
    </message>
    <message>
        <location filename="../src/OptiScaler.cpp" line="482"/>
        <source>Could not unpack the download. Is there space on the disk, and unzip or bsdtar installed?</source>
        <translation>无法解压下载的文件。请检查磁盘空间，以及是否已安装 unzip 或 bsdtar。</translation>
    </message>
    <message>
        <location filename="../src/OptiScaler.cpp" line="511"/>
        <source>These kernels need files of another version, which the app does not know yet.</source>
        <translation>这些内核需要其他版本的文件，应用目前尚不支持。</translation>
    </message>
</context>
<context>
    <name>QCoreApplication::OptiScaler</name>
    <message>
        <location filename="../src/OptiScaler.cpp" line="462"/>
        <source>Could not download %1: %2</source>
        <translation>无法下载 %1：%2</translation>
    </message>
</context>
<context>
    <name>ScreenCast</name>
    <message>
        <location filename="../src/ScreenCast.cpp" line="64"/>
        <source>KDE&apos;s capture portal did not answer: </source>
        <translation>KDE 捕获门户未应答： </translation>
    </message>
    <message>
        <location filename="../src/ScreenCast.cpp" line="81"/>
        <location filename="../src/ScreenCast.cpp" line="92"/>
        <source>The capture was cancelled.</source>
        <translation>捕获被取消。</translation>
    </message>
    <message>
        <location filename="../src/ScreenCast.cpp" line="99"/>
        <source>You did not allow the capture.</source>
        <translation>你未允许此次捕获。</translation>
    </message>
    <message>
        <location filename="../src/ScreenCast.cpp" line="100"/>
        <source>The portal delivered no image.</source>
        <translation>门户未提供图像。</translation>
    </message>
    <message>
        <location filename="../src/ScreenCast.cpp" line="104"/>
        <source>Could not open PipeWire.</source>
        <translation>无法打开 PipeWire。</translation>
    </message>
</context>
<context>
    <name>SetupWizard</name>
    <message>
        <location filename="../src/SetupWizard.cpp" line="47"/>
        <source>Set up DLSS 5 Live Flow</source>
        <translation>设置 DLSS 5 Live Flow</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="137"/>
        <location filename="../src/SetupWizard.cpp" line="185"/>
        <source>Download</source>
        <translation>下载</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="150"/>
        <source>DLSS 5 folder</source>
        <translation>DLSS 5 文件夹</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="163"/>
        <source>Nothing to install or prepare. Still being tested.</source>
        <translation>无需安装或准备。仍在测试中。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="175"/>
        <source>No Wine/Proton found. Install Proton (Steam) or the wine package.</source>
        <translation>未找到 Wine/Proton。请安装 Proton（Steam）或 wine 软件包。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="67"/>
        <source>Test</source>
        <translation>测试</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="183"/>
        <source>NVIDIA&apos;s DLSS Super Resolution. With it the network runs at a lower resolution and the image comes back to the window&apos;s size.</source>
        <translation>NVIDIA 的 DLSS 超级分辨率。使用后，神经网络以较低分辨率运行，图像再恢复到窗口大小。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="420"/>
        <source>Could not start the network process.</source>
        <translation>无法启动神经网络进程。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="229"/>
        <source>First time here? Four steps, done only once.</source>
        <translation>第一次使用？只需四步，且仅需一次。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="58"/>
        <source>The network did not answer within 60 s.</source>
        <translation>神经网络在 60 秒内未应答。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="67"/>
        <source>DLSS 5 network</source>
        <translation>DLSS 5 神经网络</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="67"/>
        <source>Wine or Proton</source>
        <translation>Wine 或 Proton</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="67"/>
        <location filename="../src/SetupWizard.cpp" line="246"/>
        <source>Super Resolution</source>
        <translation>Super Resolution</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="67"/>
        <source>NVK driver</source>
        <translation>NVK 驱动</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="89"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="90"/>
        <source>Back</source>
        <translation>返回</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="91"/>
        <location filename="../src/SetupWizard.cpp" line="282"/>
        <source>Continue</source>
        <translation>继续</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="92"/>
        <source>Open Live Flow</source>
        <translation>打开 Live Flow</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="135"/>
        <source>The file nvngx_dlssnr.dll, which processes the game&apos;s image. It comes from the app&apos;s releases and is checked before it is installed.</source>
        <translation>即 nvngx_dlssnr.dll 文件，用于处理游戏画面。它来自本应用的发布页，安装前会进行校验。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="140"/>
        <source>Choose file</source>
        <translation>选择文件</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="140"/>
        <source>Choose folder</source>
        <translation>选择文件夹</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="141"/>
        <source>Already have the file on this computer?</source>
        <translation>电脑上已有该文件？</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="143"/>
        <source>DLSS Super Resolution is optional and has a step of its own, after Wine or Proton.</source>
        <translation>DLSS Super Resolution 是可选的，在 Wine 或 Proton 之后有单独的步骤。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="159"/>
        <source>Choose the Wine or Proton</source>
        <translation>选择 Wine 或 Proton</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="159"/>
        <source>NVIDIA&apos;s network runs inside it. The app prepares a prefix of its own and leaves your games alone.</source>
        <translation>NVIDIA 的网络在其中运行。应用会准备自己的前缀，不会影响你的游戏。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="163"/>
        <source>Can also run DLSS Super Resolution.</source>
        <translation>也可运行 DLSS Super Resolution。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="163"/>
        <source>Works, but without DLSS Super Resolution.</source>
        <translation>可用，但不支持 DLSS Super Resolution。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="186"/>
        <source>About 60 MB, from NVIDIA&apos;s public SDK on GitHub</source>
        <translation>约 60 MB，来自 NVIDIA 在 GitHub 上的公开 SDK</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="190"/>
        <source>Back to Wine or Proton</source>
        <translation>返回 Wine 或 Proton</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="191"/>
        <source>Super Resolution needs a Proton, and you chose one that cannot run it. Switch to a Proton or go on without Super Resolution.</source>
        <translation>Super Resolution 需要 Proton，而你选择的版本无法运行它。请改用 Proton，或不使用 Super Resolution 继续。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="193"/>
        <source>This step is optional. You can also download it later, in the app&apos;s Super Resolution stage.</source>
        <translation>此步骤可选。之后也可在应用的 Super Resolution 阶段下载。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="207"/>
        <source>Image: %1</source>
        <translation>图像:%1</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="211"/>
        <source>Test again</source>
        <translation>再次测试</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="229"/>
        <source>First time here? Five steps, done only once.</source>
        <translation>第一次使用？只需五步，且仅需一次。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="230"/>
        <source>Version %1</source>
        <translation>版本 %1</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="234"/>
        <source>DLSS 5 network ready</source>
        <translation>DLSS 5 神经网络已就绪</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="234"/>
        <source>Download the DLSS 5 network</source>
        <translation>下载 DLSS 5 神经网络</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="237"/>
        <source>Checking and installing the DLSS 5 network</source>
        <translation>正在校验并安装 DLSS 5 神经网络</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="237"/>
        <source>Downloading the DLSS 5 network</source>
        <translation>正在下载 DLSS 5 神经网络</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="239"/>
        <source>Network installed</source>
        <translation>网络已安装</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="239"/>
        <source>nvngx_dlssnr.dll, version %1</source>
        <translation>nvngx_dlssnr.dll，版本 %1</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="243"/>
        <source>Preparing the Wine prefix. It may take a minute.</source>
        <translation>正在准备 Wine 前缀，可能需要一分钟。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="246"/>
        <source>Super Resolution ready</source>
        <translation>Super Resolution 已就绪</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="246"/>
        <source>Download Super Resolution</source>
        <translation>下载 Super Resolution</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="249"/>
        <source>Downloading DLSS Super Resolution</source>
        <translation>正在下载 DLSS Super Resolution</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="251"/>
        <source>Super Resolution installed</source>
        <translation>Super Resolution 已安装</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="251"/>
        <source>Version %1. Turn it on in the app&apos;s Super Resolution stage.</source>
        <translation>版本 %1。请在应用的 Super Resolution 阶段开启。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="255"/>
        <source>All set!</source>
        <translation>一切就绪！</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="255"/>
        <source>The test did not pass</source>
        <translation>测试未通过</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="255"/>
        <source>Testing on your GPU</source>
        <translation>正在你的 GPU 上测试</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="256"/>
        <source>Drag the divider to see what the network changes in the picture.</source>
        <translation>拖动分隔线，查看网络对画面的改变。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="257"/>
        <source>The scene goes through the network in real time, to confirm that everything works.</source>
        <translation>场景实时通过网络，以确认一切正常。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="258"/>
        <source>%1 passes of the network on your GPU</source>
        <translation>网络在你的 GPU 上运行 %1 遍</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="261"/>
        <source>The test passed</source>
        <translation>测试通过</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="268"/>
        <location filename="../src/SetupWizard.cpp" line="270"/>
        <source>Downloading</source>
        <translation>下载中</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="268"/>
        <source>To download</source>
        <translation>待下载</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="269"/>
        <source>Preparing</source>
        <translation>准备中</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="269"/>
        <source>To choose</source>
        <translation>待选择</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="270"/>
        <source>Without it</source>
        <translation>不使用</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="270"/>
        <source>Optional</source>
        <translation>可选</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="271"/>
        <source>Ready</source>
        <translation>就绪</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="271"/>
        <source>Compiling</source>
        <translation>正在编译</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="271"/>
        <source>Needs the patch</source>
        <translation>需要补丁</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="272"/>
        <source>Passed</source>
        <translation>已通过</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="272"/>
        <source>Testing</source>
        <translation>测试中</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="272"/>
        <source>Failed</source>
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="272"/>
        <source>Comes last</source>
        <translation>最后一步</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="282"/>
        <source>Skip</source>
        <translation>跳过</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="289"/>
        <source>Live on your GPU: %1 passes, %2 ms per frame at best</source>
        <translation>在你的 GPU 上实时运行：%1 遍，每帧最快 %2 毫秒</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="358"/>
        <source>Could not download DLSS Super Resolution: </source>
        <translation>无法下载 DLSS Super Resolution：</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="419"/>
        <source>The network process (nvngx.dll.exe) was not found next to the app.</source>
        <translation>未在应用旁边找到神经网络进程（nvngx.dll.exe）。</translation>
    </message>
</context>
<context>
    <name>Shortcuts</name>
    <message>
        <location filename="../src/Shortcuts.cpp" line="45"/>
        <source>Turn Live Flow on/off</source>
        <translation>开启/关闭 Live Flow</translation>
    </message>
</context>
<context>
    <name>VkCompute</name>
    <message>
        <location filename="../src/VkCompute.cpp" line="30"/>
        <source>Vulkan is not available.</source>
        <translation>Vulkan 不可用。</translation>
    </message>
    <message>
        <location filename="../src/VkCompute.cpp" line="38"/>
        <source>No NVIDIA GPU found in Vulkan.</source>
        <translation>在 Vulkan 中未找到 NVIDIA GPU。</translation>
    </message>
    <message>
        <location filename="../src/VkCompute.cpp" line="43"/>
        <source>The GPU has no graphics queue.</source>
        <translation>该 GPU 没有图形队列。</translation>
    </message>
    <message>
        <location filename="../src/VkCompute.cpp" line="61"/>
        <source>Could not create the Vulkan device.</source>
        <translation>无法创建 Vulkan 设备。</translation>
    </message>
</context>
<context>
    <name>WineEnv</name>
    <message>
        <location filename="../src/WineEnv.cpp" line="25"/>
        <source>(system)</source>
        <translation>（系统）</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="41"/>
        <source>Wine</source>
        <translation>Wine</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="47"/>
        <source>Without Proton (experimental)</source>
        <translation>不使用 Proton（实验性）</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="69"/>
        <source>Running Wine failed (%1): %2</source>
        <translation>运行 Wine 失败（%1）：%2</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="91"/>
        <source>%1 not found (install the NVIDIA driver with Wine support).</source>
        <translation>未找到 %1（请安装带 Wine 支持的 NVIDIA 驱动）。</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="92"/>
        <source>Could not copy the NGX runtime into the prefix.</source>
        <translation>无法将 NGX 运行时复制到前缀中。</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="191"/>
        <source>Could not query the NVIDIA GPU (nvidia-smi).</source>
        <translation>无法查询 NVIDIA GPU（nvidia-smi）。</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="194"/>
        <source>This GPU is not supported by the DLSS 5 network (it needs an RTX 20 or newer).</source>
        <translation>DLSS 5 神经网络不支持此 GPU（需要 RTX 20 或更新）。</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="265"/>
        <source>DLSS Super Resolution needs a Proton (with DXVK-NVAPI); the chosen Wine has none.</source>
        <translation>DLSS 超级分辨率需要 Proton（带 DXVK-NVAPI）；所选的 Wine 没有。</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="268"/>
        <source>Could not copy DXVK-NVAPI into the prefix.</source>
        <translation>无法将 DXVK-NVAPI 复制到前缀中。</translation>
    </message>
</context>
<context>
    <name>WorkerClient</name>
    <message>
        <location filename="../src/WorkerClient.cpp" line="13"/>
        <source>The network process did not start in time.</source>
        <translation>神经网络进程未能及时启动。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="16"/>
        <source>The network process ended unexpectedly (code %1).</source>
        <translation>神经网络进程意外结束（代码 %1）。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="104"/>
        <source>The driver&apos;s NGX runtime (_nvngx.dll) is not in the Wine prefix.</source>
        <translation>驱动的 NGX 运行时（_nvngx.dll）不在 Wine 前缀中。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="105"/>
        <source>The driver&apos;s NGX runtime is incompatible with DLSS Super Resolution.</source>
        <translation>驱动的 NGX 运行时与 DLSS 超级分辨率不兼容。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="107"/>
        <source>DLSS Super Resolution could not create the upscaler. Turn it off under Super Resolution.</source>
        <translation>DLSS Super Resolution 无法创建放大器。请在 Super Resolution 中将其关闭。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="19"/>
        <source>Could not start the network process.</source>
        <translation>无法启动神经网络进程。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="106"/>
        <source>DLSS Super Resolution did not start (in a Wine, it needs DXVK-NVAPI from a Proton).</source>
        <translation>DLSS 超级分辨率未能启动（在 Wine 中需要 Proton 提供的 DXVK-NVAPI）。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="108"/>
        <source>Vulkan is not available to the network process, or the driver lacks what the network needs.</source>
        <translation>神经网络进程无法使用 Vulkan，或驱动缺少神经网络所需的功能。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="109"/>
        <source>Could not load the DLSS 5 DLL.</source>
        <translation>无法加载 DLSS 5 DLL。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="110"/>
        <source>The chosen DLL is not the DLSS 5 network.</source>
        <translation>所选的 DLL 不是 DLSS 5 神经网络。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="111"/>
        <source>This DLSS 5 DLL version is not supported (the architecture patch was not found).</source>
        <translation>不支持此 DLSS 5 DLL 版本（未找到架构补丁）。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="112"/>
        <source>NVIDIA refused to start the network (NGX). Check the driver.</source>
        <translation>NVIDIA 拒绝启动神经网络（NGX）。请检查驱动。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="113"/>
        <source>The DLSS 5 network refused this image size.</source>
        <translation>DLSS 5 神经网络拒绝了此图像尺寸。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="114"/>
        <source>The DLSS 5 network failed on a frame.</source>
        <translation>DLSS 5 神经网络在某帧上失败。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="115"/>
        <source>The network process could not open the shared memory.</source>
        <translation>神经网络进程无法打开共享内存。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="116"/>
        <source>Error talking to the network process.</source>
        <translation>与神经网络进程通信时出错。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="118"/>
        <source>Network process error: </source>
        <translation>神经网络进程错误： </translation>
    </message>
</context>
<context>
    <name>main</name>
    <message>
        <location filename="../src/main.cpp" line="47"/>
        <source>Starts Live Flow without a window (testing).</source>
        <translation>无窗口启动 Live Flow（用于测试）。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="48"/>
        <source>With --headless-on: whole screen instead of a window.</source>
        <translation>配合 --headless-on：使用整个屏幕而非窗口。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="49"/>
        <source>Path of nvngx_dlssnr.dll.</source>
        <translation>nvngx_dlssnr.dll 的路径。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="50"/>
        <source>With --headless-on: FLOW MFG with this multiplier (2-6).</source>
        <translation>配合 --headless-on：使用此倍率的 FLOW MFG（2-6）。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="51"/>
        <source>With --headless-on: frame generator, flow, dlss, fsr or anr.</source>
        <translation>与 --headless-on 一起使用：帧生成器，flow、dlss、fsr 或 anr。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="52"/>
        <source>With --headless-on: network passes per frame (1-3).</source>
        <translation>配合 --headless-on：每帧的神经网络遍数（1-3）。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="53"/>
        <source>Look preset to apply (Faithful, Natural, Strong / Cinematic, Extreme / Overdrive).</source>
        <translation>要应用的画面预设（Faithful、Natural、Strong / Cinematic、Extreme / Overdrive）。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="54"/>
        <source>Game whose stored preset to apply (its window class or name).</source>
        <translation>要应用其已存预设的游戏（其窗口类名或名称）。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="55"/>
        <source>Starts in the tray, without opening the window.</source>
        <translation>在托盘中启动,不打开窗口。</translation>
    </message>
</context>
</TS>

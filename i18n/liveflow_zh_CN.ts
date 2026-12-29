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
        <location filename="../src/DlssFg.cpp" line="168"/>
        <source>DLSS Frame Generation is not downloaded.</source>
        <translation>DLSS 帧生成尚未下载。</translation>
    </message>
    <message>
        <location filename="../src/DlssFg.cpp" line="171"/>
        <source>On Mesa&apos;s NVK it needs NVIDIA&apos;s ptxas, from the cuda package.</source>
        <translation>在 Mesa 的 NVK 上，它需要 cuda 包中的 NVIDIA ptxas。</translation>
    </message>
    <message>
        <location filename="../src/DlssFg.cpp" line="203"/>
        <source>DLSS Frame Generation needs an NVIDIA GPU.</source>
        <translation>DLSS 帧生成需要 NVIDIA GPU。</translation>
    </message>
    <message>
        <location filename="../src/DlssFg.cpp" line="258"/>
        <source>This GPU or driver does not offer DLSS Frame Generation (on RTX 20/30 it needs dlssg-open, built with the app).</source>
        <translation>此 GPU 或驱动不提供 DLSS 帧生成（在 RTX 20/30 上需要 dlssg-open，随应用一起构建）。</translation>
    </message>
    <message>
        <location filename="../src/DlssFg.cpp" line="319"/>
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
        <location filename="../src/LiveFlow.cpp" line="109"/>
        <source>The network stopped responding.</source>
        <translation>神经网络失去响应。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="144"/>
        <location filename="../src/LiveFlow.cpp" line="444"/>
        <source>Screen sharing was interrupted.</source>
        <translation>屏幕共享被中断。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="144"/>
        <source>The captured window was closed.</source>
        <translation>被捕获的窗口已关闭。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="151"/>
        <source>The network was running without Proton: choose a Proton under DLSS 5 network if it happens again.</source>
        <translation>神经网络当时未使用 Proton：如果再次发生，请在“DLSS 5 网络”中选择一个 Proton。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="225"/>
        <source>FPS</source>
        <translation>FPS</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="227"/>
        <source>%1 ms/frame</source>
        <translation>每帧 %1 毫秒</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="228"/>
        <source>DLSS %1 ms</source>
        <translation>DLSS %1 毫秒</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="229"/>
        <source>Input %1 ms</source>
        <translation>输入 %1 毫秒</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="344"/>
        <source>DLSS 5 DLL: </source>
        <translation>DLSS 5 DLL: </translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="346"/>
        <source>No Wine/Proton found.</source>
        <translation>未找到 Wine/Proton。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="349"/>
        <source>The network process (nvngx.dll.exe) was not found next to the app.</source>
        <translation>未在应用旁边找到神经网络进程（nvngx.dll.exe）。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="386"/>
        <source>The network did not start without Proton. Using %1.</source>
        <translation>神经网络未能在不使用 Proton 的情况下启动。正在使用 %1。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="449"/>
        <location filename="../src/LiveFlow.cpp" line="460"/>
        <source>Could not open PipeWire.</source>
        <translation>无法打开 PipeWire。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="482"/>
        <source>DLSS Super Resolution&apos;s nvngx_dlss.dll was not downloaded. Turn it on again under Super Resolution.</source>
        <translation>尚未下载 DLSS Super Resolution 的 nvngx_dlss.dll。请在 Super Resolution 中重新开启。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="487"/>
        <source>Could not prepare the network process for DLSS Super Resolution.</source>
        <translation>无法为 DLSS 超级分辨率准备神经网络进程。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="492"/>
        <source>Could not start the network process.</source>
        <translation>无法启动神经网络进程。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="509"/>
        <source>DLSS Frame Generation is unavailable: %1 FLOW MFG is used instead.</source>
        <translation>DLSS 帧生成不可用：%1 已改用 FLOW MFG。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="521"/>
        <source>FSR 3.1 frame generation is unavailable: %1 FLOW MFG is used instead.</source>
        <translation>FSR 3.1 帧生成不可用：%1 已改用 FLOW MFG。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="416"/>
        <source>The captured window was not found on the screen. Turn it on again, with the window in front.</source>
        <translation>在屏幕上找不到所捕获的窗口。请将该窗口置于最前，然后重新开启。</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="400"/>
        <source>The GPU stopped responding. Turn it on again to start over.</source>
        <translation>GPU 已停止响应。请重新开启以重新开始。</translation>
    </message>
</context>
<context>
    <name>MainWindow</name>
    <message>
        <location filename="../src/MainWindow.cpp" line="43"/>
        <source>Custom</source>
        <translation>自定义</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="46"/>
        <source>Faithful</source>
        <translation>忠实</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="47"/>
        <location filename="../src/MainWindow.cpp" line="274"/>
        <source>Natural</source>
        <translation>自然</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="48"/>
        <source>Strong / Cinematic</source>
        <translation>强烈 / 电影感</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="49"/>
        <source>Extreme / Overdrive</source>
        <translation>极限 / 超频</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="174"/>
        <location filename="../src/MainWindow.cpp" line="578"/>
        <source>Off</source>
        <translation>关</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="173"/>
        <location filename="../src/MainWindow.cpp" line="654"/>
        <source>Turn on</source>
        <translation>开启</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="177"/>
        <location filename="../src/MainWindow.cpp" line="229"/>
        <source>Capture</source>
        <translation>捕获</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="231"/>
        <location filename="../src/MainWindow.cpp" line="580"/>
        <source>Single window</source>
        <translation>单个窗口</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="208"/>
        <location filename="../src/MainWindow.cpp" line="231"/>
        <location filename="../src/MainWindow.cpp" line="580"/>
        <source>Whole screen</source>
        <translation>整个屏幕</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="207"/>
        <location filename="../src/MainWindow.cpp" line="232"/>
        <source>Change window</source>
        <translation>更换窗口</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="233"/>
        <source>Forgets the chosen window: KDE asks again on the next start.</source>
        <translation>清除已选窗口：KDE 会在下次启动时重新询问。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="237"/>
        <source>The monitor captured in whole-screen mode. Auto always takes the primary monitor.</source>
        <translation>整屏模式下捕获的显示器。自动模式始终使用主显示器。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="238"/>
        <source>Monitor</source>
        <translation>显示器</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="242"/>
        <source>In whole-screen mode the effect does not show in recordings or streams (Sunshine/OBS).</source>
        <translation>整屏模式下，效果不会出现在录屏或直播中（Sunshine/OBS）。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="345"/>
        <source>FPS</source>
        <translation>FPS</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="346"/>
        <source>Frame time</source>
        <translation>帧时间</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="347"/>
        <source>DLSS time</source>
        <translation>DLSS 耗时</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="348"/>
        <source>Input latency</source>
        <translation>输入延迟</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="341"/>
        <source>Shows the HUD over the video. Off hides it and keeps the stats you chose.</source>
        <translation>在视频上显示 HUD。关闭后隐藏，并保留所选的统计项。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="345"/>
        <source>Real frames per second, with the generated ones in parentheses.</source>
        <translation>真实帧率，括号内为插帧生成的帧率。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="346"/>
        <source>Average time between real frames.</source>
        <translation>真实帧之间的平均时间。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="347"/>
        <source>Time the DLSS network takes per frame.</source>
        <translation>DLSS 网络每帧耗时。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="348"/>
        <source>Capture to processed frame: the game&apos;s own latency before capture is not counted.</source>
        <translation>从捕获到处理完成的帧：游戏在捕获前的延迟不计入。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="271"/>
        <source>How many times the network runs on each frame. Each extra pass costs another full network run.</source>
        <translation>神经网络在每帧上运行的遍数。每多一遍都会额外消耗一次完整的神经网络运行。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="274"/>
        <source>Default</source>
        <translation>默认</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="274"/>
        <source>Cinematic</source>
        <translation>电影感</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="217"/>
        <source>Look</source>
        <translation>外观</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="275"/>
        <source>Style</source>
        <translation>风格</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="258"/>
        <source>Intensity</source>
        <translation>强度</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="258"/>
        <source>Local tone</source>
        <translation>局部色调</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="258"/>
        <source>Local structure</source>
        <translation>局部结构</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="258"/>
        <source>Skin structure</source>
        <translation>皮肤结构</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="177"/>
        <location filename="../src/MainWindow.cpp" line="324"/>
        <location filename="../src/MainWindow.cpp" line="330"/>
        <source>Frame generation</source>
        <translation>帧生成</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="328"/>
        <source>FLOW MFG is made for captured images; DLSS FG is NVIDIA&apos;s (downloaded on first use); FSR 3.1 FG is AMD&apos;s (x2 only).</source>
        <translation>FLOW MFG 专为捕获的图像打造；DLSS FG 是 NVIDIA 的（首次使用时下载）；FSR 3.1 FG 是 AMD 的（仅 x2）。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="330"/>
        <source>Multiplier</source>
        <translation>倍率</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="330"/>
        <source>Generator</source>
        <translation>生成器</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="177"/>
        <location filename="../src/MainWindow.cpp" line="250"/>
        <source>DLSS 5 network</source>
        <translation>DLSS 5 神经网络</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="279"/>
        <source>Downloads the latest nvngx_dlssnr.dll from the app&apos;s releases, verified by SHA256SUMS.</source>
        <translation>从应用的 releases 下载最新的 nvngx_dlssnr.dll，并通过 SHA256SUMS 校验。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="280"/>
        <source>Checks the app&apos;s releases for a newer nvngx_dlssnr.dll.</source>
        <translation>检查应用的 releases 是否有更新的 nvngx_dlssnr.dll。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="282"/>
        <location filename="../src/MainWindow.cpp" line="471"/>
        <source>Remove</source>
        <translation>移除</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="282"/>
        <source>Forgets the DLL. The download option comes back.</source>
        <translation>忘记该 DLL；下载选项会重新出现。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="306"/>
        <source>Picks the model and the resolution share from the GPU generation. Choosing by hand turns it off.</source>
        <translation>根据 GPU 世代选择模型和分辨率比例。手动选择会关闭此项。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="310"/>
        <source>Auto (GPU)</source>
        <translation>自动 (GPU)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="874"/>
        <source>No valid DLL chosen</source>
        <translation>未选择有效的 DLL</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="281"/>
        <source>Change DLL</source>
        <translation>更换 DLL</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="281"/>
        <source>Picks another nvngx_dlssnr.dll (or the folder holding it).</source>
        <translation>选择另一个 nvngx_dlssnr.dll（或包含它的文件夹）。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="270"/>
        <source>Fast</source>
        <translation>快速</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="57"/>
        <location filename="../src/MainWindow.cpp" line="270"/>
        <source>Quality</source>
        <translation>质量</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="269"/>
        <source>The 310.9.16 DLL has two models. Quality costs about twice the network time per frame.</source>
        <translation>310.9.16 版 DLL 有两个模型。质量模式的每帧神经网络耗时约为两倍。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="313"/>
        <source>Downloads nvngx_dlss.dll (~60 MB) from NVIDIA&apos;s public DLSS SDK on GitHub.</source>
        <translation>从 GitHub 上 NVIDIA 公开的 DLSS SDK 下载 nvngx_dlss.dll（约 60 MB）。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="275"/>
        <source>Model</source>
        <translation>模型</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="275"/>
        <source>Passes</source>
        <translation>遍数</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="303"/>
        <source>Runs the network at a lower resolution and uses NVIDIA DLSS Super Resolution (downloaded the first time) to bring it back to the window&apos;s size.</source>
        <translation>以较低分辨率运行神经网络，并使用 NVIDIA DLSS 超级分辨率（首次使用时下载）将其还原为窗口尺寸。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="310"/>
        <source>Resolution</source>
        <translation>分辨率</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="310"/>
        <source>Upscaling</source>
        <translation>放大</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="307"/>
        <source>DLSS SR model. Automatic follows NVIDIA: K at Quality and Balanced, M at Performance, L at Ultra Performance.</source>
        <translation>DLSS SR 模型。自动模式遵循 NVIDIA 的选择：质量与均衡用 K，性能用 M，超级性能用 L。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="308"/>
        <source>Automatic</source>
        <translation>自动</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="309"/>
        <source>Preset %1</source>
        <translation>预设 %1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="310"/>
        <source>SR model</source>
        <translation>SR 模型</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="279"/>
        <location filename="../src/MainWindow.cpp" line="1004"/>
        <source>Download</source>
        <translation>下载</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="280"/>
        <location filename="../src/MainWindow.cpp" line="1004"/>
        <source>Update</source>
        <translation>更新</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="155"/>
        <source>Turn on/off</source>
        <translation>开/关</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="156"/>
        <source>Open</source>
        <translation>打开</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="157"/>
        <source>Quit</source>
        <translation>退出</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="654"/>
        <source>Turn off</source>
        <translation>关闭</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="603"/>
        <location filename="../src/MainWindow.cpp" line="604"/>
        <source>Starting…</source>
        <translation>正在启动…</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="48"/>
        <source>Strong</source>
        <translation>强烈</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="49"/>
        <source>Extreme</source>
        <translation>极致</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="54"/>
        <source>Ultra Performance</source>
        <translation>超级性能</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="55"/>
        <source>Performance</source>
        <translation>性能</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="56"/>
        <source>Balanced</source>
        <translation>平衡</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="177"/>
        <source>Home</source>
        <translation>主页</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="177"/>
        <location filename="../src/MainWindow.cpp" line="302"/>
        <source>Super Resolution</source>
        <translation>Super Resolution</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="177"/>
        <source>Display</source>
        <translation>显示</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="189"/>
        <source>Ctrl+Alt+L turns it on and off</source>
        <translation>Ctrl+Alt+L 开启和关闭</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="213"/>
        <source>None</source>
        <translation>无</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="217"/>
        <source>Game window</source>
        <translation>游戏窗口</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="218"/>
        <source>Generated frames</source>
        <translation>生成帧</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="218"/>
        <source>HUD in the game</source>
        <translation>游戏内 HUD</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="229"/>
        <source>The image that enters the flow. KDE asks which window to use the first time.</source>
        <translation>进入流程的画面。首次使用时 KDE 会询问使用哪个窗口。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="235"/>
        <source>Chosen window</source>
        <translation>已选窗口</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="241"/>
        <source>What to capture</source>
        <translation>捕获内容</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="250"/>
        <source>The game&apos;s look. Pick a starting point and adjust what you like.</source>
        <translation>游戏的画面风格。选择一个起点，再按喜好调整。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="302"/>
        <source>The network runs smaller and DLSS brings the image back to the window&apos;s size.</source>
        <translation>网络以较低分辨率运行，再由 DLSS 将画面恢复到窗口大小。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="324"/>
        <source>In-between frames created from each pair of the game&apos;s real frames.</source>
        <translation>在游戏的每两个真实帧之间生成的中间帧。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="339"/>
        <source>Display and HUD</source>
        <translation>显示与 HUD</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="339"/>
        <source>What shows over the video.</source>
        <translation>显示在画面上方的内容。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="342"/>
        <source>Show the HUD</source>
        <translation>显示 HUD</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="578"/>
        <source>%1 ms</source>
        <translation>%1 毫秒</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="581"/>
        <source>%1, %2</source>
        <comment>look, milliseconds</comment>
        <translation>%1，%2</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="584"/>
        <source>With the HUD</source>
        <translation>显示 HUD</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="584"/>
        <source>No HUD</source>
        <translation>无 HUD</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="598"/>
        <source>Ready to turn on</source>
        <translation>准备就绪</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="599"/>
        <source>Open the game and click Turn on.</source>
        <translation>打开游戏，然后点击“开启”。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="600"/>
        <source>Open the game and click Turn on. KDE asks which window to use.</source>
        <translation>打开游戏，然后点击“开启”。KDE 会询问使用哪个窗口。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="601"/>
        <source>Open the game and click Turn on. The window you chose last time is used again.</source>
        <translation>打开游戏，然后点击“开启”。将再次使用你上次选择的窗口。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="603"/>
        <location filename="../src/MainWindow.cpp" line="604"/>
        <source>On</source>
        <translation>已开启</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="605"/>
        <source>The network is getting ready.</source>
        <translation>网络正在准备。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="607"/>
        <source>%1 fps in the game, %2 fps on screen</source>
        <translation>游戏 %1 fps，屏幕 %2 fps</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="607"/>
        <location filename="../src/MainWindow.cpp" line="608"/>
        <source>%1 fps on screen</source>
        <translation>屏幕 %1 fps</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="609"/>
        <source>The DLSS 5 network takes %1 per frame.</source>
        <translation>DLSS 5 神经网络每帧耗时 %1。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="610"/>
        <source>%1 from the game and %2 generated by %3.</source>
        <translation>%1 帧来自游戏，%2 帧由 %3 生成。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="611"/>
        <source>Only the game&apos;s own frames.</source>
        <translation>仅游戏自身的帧。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="662"/>
        <source>Menu</source>
        <translation>菜单</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="406"/>
        <source>Language</source>
        <translation>语言</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="177"/>
        <location filename="../src/MainWindow.cpp" line="365"/>
        <source>Settings</source>
        <translation>设置</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="190"/>
        <source>From anywhere, also in a game.</source>
        <translation>在任何地方都有效,游戏中也可以。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="365"/>
        <source>How the network runs on this computer, and how the app behaves.</source>
        <translation>神经网络在这台电脑上的运行方式,以及应用的行为。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="371"/>
        <source>Running the network</source>
        <translation>运行神经网络</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="372"/>
        <source>With Proton or Wine</source>
        <translation>使用 Proton 或 Wine</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="372"/>
        <source>The most tested way.</source>
        <translation>测试最充分的方式。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="373"/>
        <source>Without Proton</source>
        <translation>不使用 Proton</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="373"/>
        <source>Not included in this build of the app.</source>
        <translation>此版本的应用未包含。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="373"/>
        <source>Native on Linux. Experimental.</source>
        <translation>在 Linux 上原生运行。实验性。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="375"/>
        <source>The Wine or Proton the network runs in.</source>
        <translation>运行神经网络的 Wine 或 Proton。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="376"/>
        <source>Recreate</source>
        <translation>重新创建</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="376"/>
        <source>Deletes the app&apos;s own Wine prefix; the next start makes a new one, in about a minute. Your games&apos; prefixes are not touched.</source>
        <translation>删除应用自己的 Wine 前缀;下次开启时会新建一个,约需一分钟。不会影响游戏的前缀。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="377"/>
        <source>Proton or Wine</source>
        <translation>Proton 或 Wine</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="377"/>
        <source>The app&apos;s Wine prefix</source>
        <translation>应用的 Wine 前缀</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="384"/>
        <source>Prefix deleted. The next start with Proton or Wine makes a new one.</source>
        <translation>前缀已删除。下次使用 Proton 或 Wine 开启时会新建。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="384"/>
        <source>Could not delete the prefix.</source>
        <translation>无法删除前缀。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="389"/>
        <source>App</source>
        <translation>应用</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="397"/>
        <source>Starts in the tray when you log in. The effect stays off until you turn it on.</source>
        <translation>登录时在托盘中启动。效果保持关闭,直到你开启。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="403"/>
        <source>Closing the window keeps the app and the effect running. Off: closing quits the app.</source>
        <translation>关闭窗口后应用和效果继续运行。关闭此项:关闭窗口即退出应用。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="406"/>
        <source>Open with the system</source>
        <translation>随系统启动</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="406"/>
        <source>Keep in the tray when closed</source>
        <translation>关闭时保留在托盘</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="408"/>
        <source>Open KDE&apos;s shortcuts</source>
        <translation>打开 KDE 快捷键</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="408"/>
        <source>The shortcut that turns the effect on and off belongs to KDE: it is changed in System Settings.</source>
        <translation>开关效果的快捷键由 KDE 管理:请在系统设置中更改。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="410"/>
        <source>Keyboard shortcut</source>
        <translation>键盘快捷键</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="414"/>
        <source>Game presets</source>
        <translation>游戏预设</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="419"/>
        <source>Help with a problem</source>
        <translation>问题排查</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="420"/>
        <source>Open the logs folder</source>
        <translation>打开日志文件夹</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="421"/>
        <source>Copy system information</source>
        <translation>复制系统信息</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="421"/>
        <source>Versions of the app, the system, the driver and the DLLs, to paste in a bug report. Nothing is sent.</source>
        <translation>应用、系统、驱动和 DLL 的版本,可粘贴到错误报告中。不会发送任何内容。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="422"/>
        <source>What to attach to a bug report.</source>
        <translation>错误报告需要附上的内容。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="429"/>
        <source>Copied. Paste it in the report.</source>
        <translation>已复制。请粘贴到报告中。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="439"/>
        <source>%1 (not found)</source>
        <translation>%1(未找到)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="454"/>
        <source>No Wine or Proton found. Install a Proton in Steam or the wine package.</source>
        <translation>未找到 Wine 或 Proton。请在 Steam 中安装 Proton,或安装 wine 软件包。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="455"/>
        <source>Super Resolution is on, so the network runs in %1 for now.</source>
        <translation>Super Resolution 已开启,因此神经网络目前在 %1 中运行。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="456"/>
        <source>The one you chose is not on this computer any more. %1 is used.</source>
        <translation>你选择的版本已不在这台电脑上。当前使用 %1。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="475"/>
        <source>None yet. With a game on, use Menu, Save preset for this game.</source>
        <translation>暂无。捕获游戏时,使用菜单中的“为当前游戏保存预设”。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="667"/>
        <source>Save preset for this game</source>
        <translation>为当前游戏保存预设</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="668"/>
        <source>Remove this game&apos;s preset</source>
        <translation>删除当前游戏的预设</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="672"/>
        <source>About</source>
        <translation>关于</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="686"/>
        <source>Auto (primary: %1)</source>
        <translation>自动（主显示器：%1）</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="690"/>
        <source>%1 (not connected)</source>
        <translation>%1（未连接）</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="873"/>
        <source>nvngx_dlssnr.dll, version %1</source>
        <translation>nvngx_dlssnr.dll，版本 %1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="903"/>
        <source>Downloading the DLSS 5 network…</source>
        <translation>正在下载 DLSS 5 神经网络…</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="927"/>
        <source>The DLSS 5 network is up to date (version %1).</source>
        <translation>DLSS 5 神经网络已是最新（版本 %1）。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="982"/>
        <source>Checking for a newer DLSS Super Resolution…</source>
        <translation>正在检查更新的 DLSS 超级分辨率…</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="993"/>
        <source>Could not check for updates: </source>
        <translation>无法检查更新： </translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="995"/>
        <source>DLSS Super Resolution is up to date.</source>
        <translation>DLSS 超级分辨率已是最新。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1003"/>
        <source>DLSS Super Resolution, version %1</source>
        <translation>DLSS Super Resolution，版本 %1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1003"/>
        <source>DLSS Super Resolution, not downloaded</source>
        <translation>DLSS Super Resolution，未下载</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1009"/>
        <source>Downloading %1…</source>
        <translation>正在下载 %1…</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1011"/>
        <source>Downloading %1… %2%</source>
        <translation>正在下载 %1… %2%</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1018"/>
        <source>NVIDIA DLSS Super Resolution (~60 MB)</source>
        <translation>NVIDIA DLSS 超级分辨率（约 60 MB）</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1023"/>
        <source>Could not download DLSS Super Resolution: </source>
        <translation>无法下载 DLSS 超级分辨率： </translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1030"/>
        <source>AMD FSR 3.1 frame generation, on FLOW MFG&apos;s motion estimate. x2 only; the HUD comes out softer than with FLOW MFG.</source>
        <translation>AMD FSR 3.1 帧生成，使用 FLOW MFG 的运动估计。仅支持 x2；HUD 会比 FLOW MFG 偏软。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1041"/>
        <source>NVIDIA DLSS Frame Generation (~7 MB)</source>
        <translation>NVIDIA DLSS 帧生成（约 7 MB）</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1047"/>
        <source>Could not download DLSS Frame Generation: </source>
        <translation>无法下载 DLSS 帧生成： </translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1054"/>
        <source>Restarting the app to turn DLSS Frame Generation on for this GPU…</source>
        <translation>正在重启应用，为此 GPU 开启 DLSS 帧生成…</translation>
    </message>
</context>
<context>
    <name>NgxDll</name>
    <message>
        <location filename="../src/NgxDll.cpp" line="46"/>
        <source>The file does not exist.</source>
        <translation>文件不存在。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="47"/>
        <source>Could not open the file.</source>
        <translation>无法打开文件。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="49"/>
        <source>The file is not a valid Windows DLL.</source>
        <translation>该文件不是有效的 Windows DLL。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="54"/>
        <source>The DLL is not 64-bit.</source>
        <translation>该 DLL 不是 64 位。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="71"/>
        <source>The DLL has no NVSDK_NGX_VULKAN_Init_Ext (it is not the DLSS 5 network).</source>
        <translation>该 DLL 缺少 NVSDK_NGX_VULKAN_Init_Ext（它不是 DLSS 5 神经网络）。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="89"/>
        <source>This DLSS 5 network version (%1) is not supported: the app does not recognise its code.</source>
        <translation>不支持此 DLSS 5 神经网络版本（%1）：应用无法识别其代码。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="113"/>
        <source>No nvngx_dlssnr.dll there.</source>
        <translation>该位置没有 nvngx_dlssnr.dll。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="115"/>
        <source>This file will not do: </source>
        <translation>此文件不可用： </translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="123"/>
        <source>Could not copy the DLL to </source>
        <translation>无法将 DLL 复制到 </translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="128"/>
        <source>DLSS 5 found (version %1).</source>
        <translation>已找到 DLSS 5（版本 %1）。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="226"/>
        <source>The latest release has no DLL or checksums.</source>
        <translation>最新的 release 没有 DLL 或校验和。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="258"/>
        <source>No space for the temporary download.</source>
        <translation>没有空间存放临时下载。</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="1047"/>
        <location filename="../src/NgxDll.cpp" line="288"/>
        <source>Checksum mismatch: the download was rejected.</source>
        <translation>校验和不符：下载已被拒绝。</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="291"/>
        <source>Could not unpack the release (no unzip nor bsdtar?).</source>
        <translation>无法解包 release（没有 unzip 或 bsdtar？）。</translation>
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
        <location filename="../src/SetupWizard.cpp" line="46"/>
        <source>Set up DLSS 5 Live Flow</source>
        <translation>设置 DLSS 5 Live Flow</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="133"/>
        <location filename="../src/SetupWizard.cpp" line="180"/>
        <source>Download</source>
        <translation>下载</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="146"/>
        <source>DLSS 5 folder</source>
        <translation>DLSS 5 文件夹</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="170"/>
        <source>No Wine/Proton found. Install Proton (Steam) or the wine package.</source>
        <translation>未找到 Wine/Proton。请安装 Proton（Steam）或 wine 软件包。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="66"/>
        <source>Test</source>
        <translation>测试</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="399"/>
        <source>Could not start the network process.</source>
        <translation>无法启动神经网络进程。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="63"/>
        <source>First time here? Four steps, done only once.</source>
        <translation>第一次使用？只需四步，且仅需一次。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="57"/>
        <source>The network did not answer within 60 s.</source>
        <translation>神经网络在 60 秒内未应答。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="66"/>
        <source>DLSS 5 network</source>
        <translation>DLSS 5 神经网络</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="66"/>
        <source>Wine or Proton</source>
        <translation>Wine 或 Proton</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="66"/>
        <location filename="../src/SetupWizard.cpp" line="237"/>
        <source>Super Resolution</source>
        <translation>Super Resolution</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="87"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="88"/>
        <source>Back</source>
        <translation>返回</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="89"/>
        <location filename="../src/SetupWizard.cpp" line="271"/>
        <source>Continue</source>
        <translation>继续</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="90"/>
        <source>Open Live Flow</source>
        <translation>打开 Live Flow</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="131"/>
        <source>The file nvngx_dlssnr.dll, which processes the game&apos;s image. It comes from the app&apos;s releases and is checked before it is installed.</source>
        <translation>即 nvngx_dlssnr.dll 文件，用于处理游戏画面。它来自本应用的发布页，安装前会进行校验。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="136"/>
        <source>Choose file</source>
        <translation>选择文件</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="136"/>
        <source>Choose folder</source>
        <translation>选择文件夹</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="137"/>
        <source>Already have the file on this computer?</source>
        <translation>电脑上已有该文件？</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="139"/>
        <source>DLSS Super Resolution is optional and has a step of its own, after Wine or Proton.</source>
        <translation>DLSS Super Resolution 是可选的，在 Wine 或 Proton 之后有单独的步骤。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="155"/>
        <source>Choose the Wine or Proton</source>
        <translation>选择 Wine 或 Proton</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="155"/>
        <source>NVIDIA&apos;s network runs inside it. The app prepares a prefix of its own and leaves your games alone.</source>
        <translation>NVIDIA 的网络在其中运行。应用会准备自己的前缀，不会影响你的游戏。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="159"/>
        <source>Can also run DLSS Super Resolution.</source>
        <translation>也可运行 DLSS Super Resolution。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="159"/>
        <source>Works, but without DLSS Super Resolution.</source>
        <translation>可用，但不支持 DLSS Super Resolution。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="159"/>
        <source>Nothing to install or prepare. Still being tested, and without DLSS Super Resolution.</source>
        <translation>无需安装或准备。仍在测试中，且不支持 DLSS 超级分辨率。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="178"/>
        <source>NVIDIA&apos;s file nvngx_dlss.dll, the one Streamline ships. With it the network runs at a lower resolution and the image comes back to the window&apos;s size.</source>
        <translation>即 NVIDIA 的 nvngx_dlss.dll 文件，与 Streamline 附带的相同。有了它，网络以较低分辨率运行，画面再恢复到窗口大小。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="181"/>
        <source>About 60 MB, from NVIDIA&apos;s public SDK on GitHub</source>
        <translation>约 60 MB，来自 NVIDIA 在 GitHub 上的公开 SDK</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="185"/>
        <source>Back to Wine or Proton</source>
        <translation>返回 Wine 或 Proton</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="186"/>
        <source>Super Resolution needs a Proton, and you chose one that cannot run it. Switch to a Proton or go on without Super Resolution.</source>
        <translation>Super Resolution 需要 Proton，而你选择的版本无法运行它。请改用 Proton，或不使用 Super Resolution 继续。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="188"/>
        <source>This step is optional. You can also download it later, in the app&apos;s Super Resolution stage.</source>
        <translation>此步骤可选。之后也可在应用的 Super Resolution 阶段下载。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="202"/>
        <source>Image: %1</source>
        <translation>图像:%1</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="206"/>
        <source>Test again</source>
        <translation>再次测试</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="221"/>
        <source>Version %1</source>
        <translation>版本 %1</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="225"/>
        <source>DLSS 5 network ready</source>
        <translation>DLSS 5 神经网络已就绪</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="225"/>
        <source>Download the DLSS 5 network</source>
        <translation>下载 DLSS 5 神经网络</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="228"/>
        <source>Checking and installing the DLSS 5 network</source>
        <translation>正在校验并安装 DLSS 5 神经网络</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="228"/>
        <source>Downloading the DLSS 5 network</source>
        <translation>正在下载 DLSS 5 神经网络</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="230"/>
        <source>Network installed</source>
        <translation>网络已安装</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="230"/>
        <source>nvngx_dlssnr.dll, version %1</source>
        <translation>nvngx_dlssnr.dll，版本 %1</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="234"/>
        <source>Preparing the Wine prefix. It may take a minute.</source>
        <translation>正在准备 Wine 前缀，可能需要一分钟。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="237"/>
        <source>Super Resolution ready</source>
        <translation>Super Resolution 已就绪</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="237"/>
        <source>Download Super Resolution</source>
        <translation>下载 Super Resolution</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="240"/>
        <source>Downloading DLSS Super Resolution</source>
        <translation>正在下载 DLSS Super Resolution</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="242"/>
        <source>Super Resolution installed</source>
        <translation>Super Resolution 已安装</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="242"/>
        <source>Version %1. Turn it on in the app&apos;s Super Resolution stage.</source>
        <translation>版本 %1。请在应用的 Super Resolution 阶段开启。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="246"/>
        <source>All set!</source>
        <translation>一切就绪！</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="246"/>
        <source>The test did not pass</source>
        <translation>测试未通过</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="246"/>
        <source>Testing on your GPU</source>
        <translation>正在你的 GPU 上测试</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="247"/>
        <source>Drag the divider to see what the network changes in the picture.</source>
        <translation>拖动分隔线，查看网络对画面的改变。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="248"/>
        <source>The scene goes through the network in real time, to confirm that everything works.</source>
        <translation>场景实时通过网络，以确认一切正常。</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="249"/>
        <source>%1 passes of the network on your GPU</source>
        <translation>网络在你的 GPU 上运行 %1 遍</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="252"/>
        <source>The test passed</source>
        <translation>测试通过</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="259"/>
        <location filename="../src/SetupWizard.cpp" line="261"/>
        <source>Downloading</source>
        <translation>下载中</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="259"/>
        <source>To download</source>
        <translation>待下载</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="260"/>
        <source>Preparing</source>
        <translation>准备中</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="260"/>
        <source>To choose</source>
        <translation>待选择</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="261"/>
        <source>Without it</source>
        <translation>不使用</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="261"/>
        <source>Optional</source>
        <translation>可选</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="262"/>
        <source>Passed</source>
        <translation>已通过</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="262"/>
        <source>Testing</source>
        <translation>测试中</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="262"/>
        <source>Failed</source>
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="262"/>
        <source>Comes last</source>
        <translation>最后一步</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="271"/>
        <source>Skip</source>
        <translation>跳过</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="278"/>
        <source>Live on your GPU: %1 passes, %2 ms per frame at best</source>
        <translation>在你的 GPU 上实时运行：%1 遍，每帧最快 %2 毫秒</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="337"/>
        <source>Could not download DLSS Super Resolution: </source>
        <translation>无法下载 DLSS Super Resolution：</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="398"/>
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
        <location filename="../src/VkCompute.cpp" line="20"/>
        <source>Vulkan is not available.</source>
        <translation>Vulkan 不可用。</translation>
    </message>
    <message>
        <location filename="../src/VkCompute.cpp" line="28"/>
        <source>No NVIDIA GPU found in Vulkan.</source>
        <translation>在 Vulkan 中未找到 NVIDIA GPU。</translation>
    </message>
    <message>
        <location filename="../src/VkCompute.cpp" line="33"/>
        <source>The GPU has no graphics queue.</source>
        <translation>该 GPU 没有图形队列。</translation>
    </message>
    <message>
        <location filename="../src/VkCompute.cpp" line="46"/>
        <source>Could not create the Vulkan device.</source>
        <translation>无法创建 Vulkan 设备。</translation>
    </message>
</context>
<context>
    <name>WineEnv</name>
    <message>
        <location filename="../src/WineEnv.cpp" line="23"/>
        <source>(system)</source>
        <translation>（系统）</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="35"/>
        <source>Wine</source>
        <translation>Wine</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="41"/>
        <source>Without Proton (experimental)</source>
        <translation>不使用 Proton（实验性）</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="63"/>
        <source>Running Wine failed (%1): %2</source>
        <translation>运行 Wine 失败（%1）：%2</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="85"/>
        <source>%1 not found (install the NVIDIA driver with Wine support).</source>
        <translation>未找到 %1（请安装带 Wine 支持的 NVIDIA 驱动）。</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="86"/>
        <source>Could not copy the NGX runtime into the prefix.</source>
        <translation>无法将 NGX 运行时复制到前缀中。</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="179"/>
        <source>Could not query the NVIDIA GPU (nvidia-smi).</source>
        <translation>无法查询 NVIDIA GPU（nvidia-smi）。</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="182"/>
        <source>This GPU is not supported by the DLSS 5 network (it needs an RTX 20 or newer).</source>
        <translation>DLSS 5 神经网络不支持此 GPU（需要 RTX 20 或更新）。</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="253"/>
        <source>DLSS Super Resolution needs a Proton (with DXVK-NVAPI); the chosen Wine has none.</source>
        <translation>DLSS 超级分辨率需要 Proton（带 DXVK-NVAPI）；所选的 Wine 没有。</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="256"/>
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
        <location filename="../src/WorkerClient.cpp" line="103"/>
        <source>The driver&apos;s NGX runtime (_nvngx.dll) is not in the Wine prefix.</source>
        <translation>驱动的 NGX 运行时（_nvngx.dll）不在 Wine 前缀中。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="104"/>
        <source>The driver&apos;s NGX runtime is incompatible with DLSS Super Resolution.</source>
        <translation>驱动的 NGX 运行时与 DLSS 超级分辨率不兼容。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="105"/>
        <source>DLSS Super Resolution did not start (the prefix needs DXVK-NVAPI from a Proton).</source>
        <translation>DLSS 超级分辨率未能启动（前缀需要来自 Proton 的 DXVK-NVAPI）。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="106"/>
        <source>DLSS Super Resolution could not create the upscaler. Turn it off under Super Resolution.</source>
        <translation>DLSS Super Resolution 无法创建放大器。请在 Super Resolution 中将其关闭。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="19"/>
        <source>Could not start the network process.</source>
        <translation>无法启动神经网络进程。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="107"/>
        <source>Vulkan is not available to the network process, or the driver lacks what the network needs.</source>
        <translation>神经网络进程无法使用 Vulkan，或驱动缺少神经网络所需的功能。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="108"/>
        <source>Could not load the DLSS 5 DLL.</source>
        <translation>无法加载 DLSS 5 DLL。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="109"/>
        <source>The chosen DLL is not the DLSS 5 network.</source>
        <translation>所选的 DLL 不是 DLSS 5 神经网络。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="110"/>
        <source>This DLSS 5 DLL version is not supported (the architecture patch was not found).</source>
        <translation>不支持此 DLSS 5 DLL 版本（未找到架构补丁）。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="111"/>
        <source>NVIDIA refused to start the network (NGX). Check the driver.</source>
        <translation>NVIDIA 拒绝启动神经网络（NGX）。请检查驱动。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="112"/>
        <source>The DLSS 5 network refused this image size.</source>
        <translation>DLSS 5 神经网络拒绝了此图像尺寸。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="113"/>
        <source>The DLSS 5 network failed on a frame.</source>
        <translation>DLSS 5 神经网络在某帧上失败。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="114"/>
        <source>The network process could not open the shared memory.</source>
        <translation>神经网络进程无法打开共享内存。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="115"/>
        <source>Error talking to the network process.</source>
        <translation>与神经网络进程通信时出错。</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="117"/>
        <source>Network process error: </source>
        <translation>神经网络进程错误： </translation>
    </message>
</context>
<context>
    <name>main</name>
    <message>
        <location filename="../src/main.cpp" line="43"/>
        <source>Starts Live Flow without a window (testing).</source>
        <translation>无窗口启动 Live Flow（用于测试）。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="44"/>
        <source>With --headless-on: whole screen instead of a window.</source>
        <translation>配合 --headless-on：使用整个屏幕而非窗口。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="45"/>
        <source>Path of nvngx_dlssnr.dll.</source>
        <translation>nvngx_dlssnr.dll 的路径。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="46"/>
        <source>With --headless-on: FLOW MFG with this multiplier (2-6).</source>
        <translation>配合 --headless-on：使用此倍率的 FLOW MFG（2-6）。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="47"/>
        <source>With --headless-on: frame generator, flow, dlss or fsr.</source>
        <translation>配合 --headless-on：帧生成器，取值 flow、dlss 或 fsr。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="48"/>
        <source>With --headless-on: network passes per frame (1-3).</source>
        <translation>配合 --headless-on：每帧的神经网络遍数（1-3）。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="49"/>
        <source>Look preset to apply (Faithful, Natural, Strong / Cinematic, Extreme / Overdrive).</source>
        <translation>要应用的画面预设（Faithful、Natural、Strong / Cinematic、Extreme / Overdrive）。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="50"/>
        <source>Game whose stored preset to apply (its window class or name).</source>
        <translation>要应用其已存预设的游戏（其窗口类名或名称）。</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="51"/>
        <source>Starts in the tray, without opening the window.</source>
        <translation>在托盘中启动,不打开窗口。</translation>
    </message>
</context>
</TS>

<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="pt_BR" sourcelanguage="en">
<context>
    <name>AboutDialog</name>
    <message>
        <location filename="../src/AboutDialog.cpp" line="11"/>
        <source>About DLSS 5 Live Flow</source>
        <translation>Sobre o DLSS 5 Live Flow</translation>
    </message>
    <message>
        <location filename="../src/AboutDialog.cpp" line="24"/>
        <source>Version %1</source>
        <translation>Versão %1</translation>
    </message>
    <message>
        <location filename="../src/AboutDialog.cpp" line="25"/>
        <source>Applies NVIDIA&apos;s DLSS 5 network live over a window or the whole screen on Linux (KDE Plasma on Wayland), with optional frame generation (FLOW MFG) and DLSS Super Resolution upscaling.</source>
        <translation>Aplica a rede do DLSS 5 da NVIDIA ao vivo sobre uma janela ou a tela inteira no Linux (KDE Plasma no Wayland), com geração de quadros (FLOW MFG) e upscaling com o DLSS Super Resolution opcionais.</translation>
    </message>
    <message>
        <location filename="../src/AboutDialog.cpp" line="28"/>
        <source>An independent project, not affiliated with NVIDIA or NODIX-TECH. Inspired by the Live Flow of NODIX-TECH&apos;s DLSS 5 Manager, with no code of it.</source>
        <translation>Projeto independente, sem ligação com a NVIDIA nem com o NODIX-TECH. Inspirado no Live Flow do DLSS 5 Manager do NODIX-TECH, sem código dele.</translation>
    </message>
    <message>
        <location filename="../src/AboutDialog.cpp" line="35"/>
        <source>License (MIT)</source>
        <translation>Licença (MIT)</translation>
    </message>
    <message>
        <location filename="../src/AboutDialog.cpp" line="38"/>
        <source>NVIDIA&apos;s DLSS DLLs and runtimes, and the NGX SDK library, are under NVIDIA&apos;s terms. dlssg-open (MIT). AMD FidelityFX SDK (MIT). Built with Qt (LGPLv3).</source>
        <translation>As DLLs e runtimes do DLSS e a biblioteca do SDK NGX da NVIDIA seguem os termos da NVIDIA. dlssg-open (MIT). AMD FidelityFX SDK (MIT). Feito com Qt (LGPLv3).</translation>
    </message>
    <message>
        <location filename="../src/AboutDialog.cpp" line="40"/>
        <source>Close</source>
        <translation>Fechar</translation>
    </message>
</context>
<context>
    <name>DlssFg</name>
    <message>
        <location filename="../src/DlssFg.cpp" line="167"/>
        <source>DLSS Frame Generation is not downloaded.</source>
        <translation>O DLSS Frame Generation não foi baixado.</translation>
    </message>
    <message>
        <location filename="../src/DlssFg.cpp" line="199"/>
        <source>DLSS Frame Generation needs an NVIDIA GPU.</source>
        <translation>O DLSS Frame Generation precisa de uma GPU NVIDIA.</translation>
    </message>
    <message>
        <location filename="../src/DlssFg.cpp" line="254"/>
        <source>This GPU or driver does not offer DLSS Frame Generation (on RTX 20/30 it needs dlssg-open, built with the app).</source>
        <translation>Esta GPU ou driver não oferece o DLSS Frame Generation (nas RTX 20/30 ele precisa do dlssg-open, que vem com o app).</translation>
    </message>
    <message>
        <location filename="../src/DlssFg.cpp" line="314"/>
        <source>This build has no DLSS Frame Generation.</source>
        <translation>Esta versão não tem DLSS Frame Generation.</translation>
    </message>
</context>
<context>
    <name>FsrFg</name>
    <message>
        <location filename="../src/FsrFg.cpp" line="25"/>
        <source>The motion estimate could not start.</source>
        <translation>A estimativa de movimento não pôde iniciar.</translation>
    </message>
    <message>
        <location filename="../src/FsrSynth.cpp" line="197"/>
        <source>Vulkan is not available.</source>
        <translation>O Vulkan não está disponível.</translation>
    </message>
    <message>
        <location filename="../src/FsrSynth.cpp" line="207"/>
        <source>No NVIDIA GPU with Vulkan 1.3 was found.</source>
        <translation>Nenhuma GPU NVIDIA com Vulkan 1.3 foi encontrada.</translation>
    </message>
    <message>
        <location filename="../src/FsrSynth.cpp" line="230"/>
        <source>The GPU could not be opened for FSR.</source>
        <translation>Não foi possível abrir a GPU para o FSR.</translation>
    </message>
</context>
<context>
    <name>LiveFlow</name>
    <message>
        <location filename="../src/LiveFlow.cpp" line="99"/>
        <source>The network stopped responding.</source>
        <translation>A rede parou de responder.</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="132"/>
        <location filename="../src/LiveFlow.cpp" line="343"/>
        <source>Screen sharing was interrupted.</source>
        <translation>O compartilhamento da tela foi interrompido.</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="132"/>
        <source>The captured window was closed.</source>
        <translation>A janela capturada foi fechada.</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="183"/>
        <source>%1 (%2) fps</source>
        <translation>%1 (%2) fps</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="184"/>
        <source>%1 fps</source>
        <translation>%1 fps</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="185"/>
        <source>%1 ms/frame</source>
        <translation>%1 ms/quadro</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="186"/>
        <source>DLSS %1 ms</source>
        <translation>DLSS %1 ms</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="187"/>
        <source>Input %1 ms</source>
        <translation>Entrada %1 ms</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="266"/>
        <source>DLSS 5 DLL: </source>
        <translation>DLL do DLSS 5: </translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="270"/>
        <source>No Wine/Proton found.</source>
        <translation>Nenhum Wine/Proton encontrado.</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="272"/>
        <source>The network process (nvngx.dll.exe) was not found next to the app.</source>
        <translation>O processo da rede (nvngx.dll.exe) não foi encontrado junto do app.</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="348"/>
        <location filename="../src/LiveFlow.cpp" line="359"/>
        <source>Could not open PipeWire.</source>
        <translation>Não foi possível abrir o PipeWire.</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="381"/>
        <source>DLSS Super Resolution&apos;s nvngx_dlss.dll was not downloaded. Turn it on again under DLSS 5 network.</source>
        <translation>A nvngx_dlss.dll do DLSS Super Resolution não foi baixada. Ligue-o de novo em Rede do DLSS 5.</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="386"/>
        <source>Could not prepare the network process for DLSS Super Resolution.</source>
        <translation>Não foi possível preparar o processo da rede para o DLSS Super Resolution.</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="391"/>
        <source>Could not start the network process.</source>
        <translation>Não foi possível iniciar o processo da rede.</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="409"/>
        <source>DLSS Frame Generation is unavailable: %1 FLOW MFG is used instead.</source>
        <translation>DLSS Frame Generation indisponível: %1 Usando o FLOW MFG no lugar.</translation>
    </message>
    <message>
        <location filename="../src/LiveFlow.cpp" line="422"/>
        <source>FSR 3.1 frame generation is unavailable: %1 FLOW MFG is used instead.</source>
        <translation>Geração de quadros FSR 3.1 indisponível: %1 Usando o FLOW MFG no lugar.</translation>
    </message>
    <message>
        <location filename="../src/KWinScreencast.cpp" line="112"/>
        <source>Monitor %1 is not connected.</source>
        <translation>O monitor %1 não está conectado.</translation>
    </message>
</context>
<context>
    <name>MainWindow</name>
    <message>
        <location filename="../src/MainWindow.cpp" line="40"/>
        <source>Custom</source>
        <translation>Personalizado</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="43"/>
        <source>Faithful</source>
        <translation>Fiel</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="44"/>
        <location filename="../src/MainWindow.cpp" line="178"/>
        <source>Natural</source>
        <translation>Natural</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="45"/>
        <source>Strong / Cinematic</source>
        <translation>Forte / Cinematográfico</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="46"/>
        <source>Extreme / Overdrive</source>
        <translation>Extremo / Overdrive</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="91"/>
        <location filename="../src/MainWindow.cpp" line="395"/>
        <source>Off</source>
        <translation>Desligado</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="92"/>
        <location filename="../src/MainWindow.cpp" line="391"/>
        <source>Turn on</source>
        <translation>Ligar</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="114"/>
        <source>Capture</source>
        <translation>Captura</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="118"/>
        <source>Single window</source>
        <translation>Janela específica</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="119"/>
        <source>Whole screen</source>
        <translation>Tela inteira</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="121"/>
        <source>Change window</source>
        <translation>Trocar janela</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="122"/>
        <source>Forgets the chosen window: KDE asks again on the next start.</source>
        <translation>Esquece a janela escolhida: o KDE pergunta de novo na próxima inicialização.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="125"/>
        <source>The monitor captured in whole-screen mode. Auto always takes the primary monitor.</source>
        <translation>O monitor capturado no modo tela inteira. Auto usa sempre o monitor primário.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="137"/>
        <source>Monitor</source>
        <translation>Monitor</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="144"/>
        <source>In whole-screen mode the effect does not show in recordings or streams (Sunshine/OBS).</source>
        <translation>No modo tela inteira o efeito não aparece em gravações nem no streaming (Sunshine/OBS).</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="169"/>
        <source>Effect</source>
        <translation>Efeito</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="175"/>
        <source>How many times the network runs on each frame. Each extra pass costs another full network run.</source>
        <translation>Quantas vezes a rede é aplicada sobre o quadro. Cada passada a mais custa outra execução inteira da rede.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="178"/>
        <source>Default</source>
        <translation>Padrão</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="178"/>
        <source>Cinematic</source>
        <translation>Cinematográfico</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="179"/>
        <source>Look</source>
        <translation>Visual</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="179"/>
        <source>Style</source>
        <translation>Estilo</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="182"/>
        <source>Intensity</source>
        <translation>Intensidade</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="182"/>
        <source>Local tone</source>
        <translation>Tom local</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="183"/>
        <source>Local structure</source>
        <translation>Estrutura local</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="183"/>
        <source>Skin structure</source>
        <translation>Estrutura da pele</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="194"/>
        <source>Back to the look</source>
        <translation>Voltar ao visual</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="209"/>
        <source>FLOW MFG is made for captured images; DLSS FG is NVIDIA&apos;s (downloaded on first use); FSR 3.1 FG is AMD&apos;s (x2 only).</source>
        <translation>O FLOW MFG é feito para imagens capturadas; o DLSS FG é o da NVIDIA (baixado no primeiro uso); o FSR 3.1 FG é o da AMD (só x2).</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="211"/>
        <source>Multiplier</source>
        <translation>Multiplicador</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="212"/>
        <source>Generator</source>
        <translation>Gerador</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="219"/>
        <source>DLSS 5 network</source>
        <translation>Rede do DLSS 5</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="223"/>
        <location filename="../src/MainWindow.cpp" line="582"/>
        <source>nvngx_dlssnr.dll  ·  version %1</source>
        <translation>nvngx_dlssnr.dll  ·  versão %1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="223"/>
        <source>No valid DLL chosen</source>
        <translation>Nenhuma DLL válida escolhida</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="224"/>
        <source>Change DLL</source>
        <translation>Trocar DLL</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="225"/>
        <source>Picks another nvngx_dlssnr.dll (or the folder holding it).</source>
        <translation>Escolhe outra nvngx_dlssnr.dll (ou a pasta que a contém).</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="228"/>
        <source>Fast</source>
        <translation>Rápido</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="228"/>
        <source>Quality</source>
        <translation>Qualidade</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="230"/>
        <source>The 310.9.16 DLL has two models. Quality costs about twice the network time per frame.</source>
        <translation>A DLL 310.9.16 traz dois modelos. O de qualidade custa cerca de 2x o tempo da rede por quadro.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="239"/>
        <source>Downloads nvngx_dlss.dll (~60 MB) from NVIDIA&apos;s public DLSS SDK on GitHub.</source>
        <translation>Baixa a nvngx_dlss.dll (~60 MB) do SDK público do DLSS da NVIDIA no GitHub.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="246"/>
        <source>The Wine or Proton the network runs in. DLSS Super Resolution needs a Proton.</source>
        <translation>O Wine ou Proton em que a rede roda. O DLSS Super Resolution precisa de um Proton.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="252"/>
        <source>Wine / Proton</source>
        <translation>Wine / Proton</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="254"/>
        <source>Model</source>
        <translation>Modelo</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="254"/>
        <source>Passes</source>
        <translation>Passadas</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="258"/>
        <source>Runs the network at a lower resolution and uses NVIDIA DLSS Super Resolution (downloaded the first time) to bring it back to the window&apos;s size.</source>
        <translation>Roda a rede numa resolução menor e usa o DLSS Super Resolution da NVIDIA (baixado na primeira vez) para voltar ao tamanho da janela.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="261"/>
        <source>Balanced (58%)</source>
        <translation>Equilibrado (58%)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="261"/>
        <source>Ultra Performance (33%)</source>
        <translation>Ultra Performance (33%)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="261"/>
        <source>Performance (50%)</source>
        <translation>Performance (50%)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="262"/>
        <source>Quality (67%)</source>
        <translation>Qualidade (67%)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="264"/>
        <source>Resolution</source>
        <translation>Resolução</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="264"/>
        <source>Upscaling</source>
        <translation>Upscaling</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="266"/>
        <source>DLSS SR model. Automatic follows NVIDIA: K at Quality and Balanced, M at Performance, L at Ultra Performance.</source>
        <translation>Modelo do DLSS SR. Automático segue a NVIDIA: K em Qualidade e Equilibrado, M em Performance, L em Ultra Performance.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="267"/>
        <source>Automatic</source>
        <translation>Automático</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="267"/>
        <location filename="../src/MainWindow.cpp" line="267"/>
        <location filename="../src/MainWindow.cpp" line="267"/>
        <location filename="../src/MainWindow.cpp" line="267"/>
        <source>Preset %1</source>
        <translation>Predefinição %1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="269"/>
        <source>SR model</source>
        <translation>Modelo SR</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="307"/>
        <source>Ctrl+Alt+L turns it on and off from anywhere. Closing the window keeps the app in the tray.</source>
        <translation>Ctrl+Alt+L liga e desliga de qualquer lugar. Fechar a janela deixa o app na bandeja.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="391"/>
        <source>Turn off</source>
        <translation>Desligar</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="394"/>
        <source>Starting…</source>
        <translation>Ligando…</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="424"/>
        <source>Save preset for this game</source>
        <translation>Salvar predefinição para este jogo</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="425"/>
        <source>Remove this game&apos;s preset</source>
        <translation>Remover a predefinição deste jogo</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="619"/>
        <source>Downloading %1…</source>
        <translation>Baixando %1…</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="627"/>
        <source>Downloading %1… %2%</source>
        <translation>Baixando %1… %2%</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="643"/>
        <source>NVIDIA DLSS Super Resolution (~60 MB)</source>
        <translation>NVIDIA DLSS Super Resolution (~60 MB)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="655"/>
        <source>AMD FSR 3.1 frame generation, on FLOW MFG&apos;s motion estimate. x2 only; the HUD comes out softer than with FLOW MFG.</source>
        <translation>Geração de quadros AMD FSR 3.1, sobre a estimativa de movimento do FLOW MFG. Só x2; o HUD sai mais borrado que no FLOW MFG.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="666"/>
        <source>NVIDIA DLSS Frame Generation (~7 MB)</source>
        <translation>NVIDIA DLSS Frame Generation (~7 MB)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="671"/>
        <source>Could not download DLSS Frame Generation: </source>
        <translation>Não foi possível baixar o DLSS Frame Generation: </translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="678"/>
        <source>Restarting the app to turn DLSS Frame Generation on for this GPU…</source>
        <translation>Reiniciando o app para ativar o DLSS Frame Generation nesta GPU…</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="370"/>
        <source>%1 fps · %2 ms per frame · %3×%4</source>
        <translation>%1 fps · %2 ms por quadro · %3×%4</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="149"/>
        <source>HUD / Overlay</source>
        <translation>HUD / Overlay</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="151"/>
        <source>FPS</source>
        <translation>FPS</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="151"/>
        <source>Frame time</source>
        <translation>Tempo de quadro</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="152"/>
        <source>DLSS time</source>
        <translation>Tempo DLSS</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="152"/>
        <source>Input latency</source>
        <translation>Latência de entrada</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="154"/>
        <source>Real frames per second, with the generated ones in parentheses.</source>
        <translation>Quadros por segundo reais, com os gerados entre parênteses.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="155"/>
        <source>Average time between real frames.</source>
        <translation>Tempo médio entre os quadros reais.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="156"/>
        <source>Time the DLSS network takes per frame.</source>
        <translation>Tempo que a rede DLSS leva por quadro.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="157"/>
        <source>Capture to processed frame: the game&apos;s own latency before capture is not counted.</source>
        <translation>Da captura até o quadro processado: a latência do próprio jogo antes da captura não é contada.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="198"/>
        <location filename="../src/MainWindow.cpp" line="211"/>
        <source>Frame generation</source>
        <translation>Geração de quadros</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="377"/>
        <source>Turn on/off</source>
        <translation>Ligar/Desligar</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="378"/>
        <source>Open</source>
        <translation>Abrir</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="379"/>
        <source>Quit</source>
        <translation>Sair</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="401"/>
        <source>Menu</source>
        <translation>Menu</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="410"/>
        <source>Language</source>
        <translation>Idioma</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="429"/>
        <source>About</source>
        <translation>Sobre</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="443"/>
        <source>Auto (primary: %1)</source>
        <translation>Auto (primário: %1)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="447"/>
        <source>%1 (not connected)</source>
        <translation>%1 (desconectado)</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="593"/>
        <source>Checking for a newer DLSS Super Resolution…</source>
        <translation>Procurando uma versão mais nova do DLSS Super Resolution…</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="603"/>
        <source>Could not check for updates: </source>
        <translation>Não consegui procurar atualizações: </translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="605"/>
        <source>DLSS Super Resolution is up to date.</source>
        <translation>O DLSS Super Resolution já está atualizado.</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="613"/>
        <source>DLSS Super Resolution  ·  version %1</source>
        <translation>DLSS Super Resolution  ·  versão %1</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="613"/>
        <source>DLSS Super Resolution  ·  not downloaded</source>
        <translation>DLSS Super Resolution  ·  não baixado</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="363"/>
        <location filename="../src/MainWindow.cpp" line="614"/>
        <source>Update</source>
        <translation>Atualizar</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="363"/>
        <location filename="../src/MainWindow.cpp" line="614"/>
        <source>Download</source>
        <translation>Baixar</translation>
    </message>
    <message>
        <location filename="../src/MainWindow.cpp" line="648"/>
        <source>Could not download DLSS Super Resolution: </source>
        <translation>Não consegui baixar o DLSS Super Resolution: </translation>
    </message>
</context>
<context>
    <name>NgxDll</name>
    <message>
        <location filename="../src/NgxDll.cpp" line="36"/>
        <source>The file does not exist.</source>
        <translation>O arquivo não existe.</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="37"/>
        <source>Could not open the file.</source>
        <translation>Não foi possível abrir o arquivo.</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="39"/>
        <source>The file is not a valid Windows DLL.</source>
        <translation>O arquivo não é uma DLL do Windows válida.</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="44"/>
        <source>The DLL is not 64-bit.</source>
        <translation>A DLL não é de 64 bits.</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="61"/>
        <source>The DLL has no NVSDK_NGX_VULKAN_Init_Ext (it is not the DLSS 5 network).</source>
        <translation>A DLL não contém NVSDK_NGX_VULKAN_Init_Ext (não é a rede do DLSS 5).</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="78"/>
        <source>This DLSS 5 network version (%1) is not supported: the app does not recognise its code.</source>
        <translation>Esta versão da rede do DLSS 5 (%1) não é suportada: o app não reconhece o código dela.</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="102"/>
        <source>No nvngx_dlssnr.dll there.</source>
        <translation>Não encontrei a nvngx_dlssnr.dll aí.</translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="104"/>
        <source>This file will not do: </source>
        <translation>Este arquivo não serve: </translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="112"/>
        <source>Could not copy the DLL to </source>
        <translation>Não consegui copiar a DLL para </translation>
    </message>
    <message>
        <location filename="../src/NgxDll.cpp" line="117"/>
        <source>DLSS 5 found (version %1).</source>
        <translation>DLSS 5 encontrado (versão %1).</translation>
    </message>
</context>
<context>
    <name>ScreenCast</name>
    <message>
        <location filename="../src/ScreenCast.cpp" line="64"/>
        <source>KDE&apos;s capture portal did not answer: </source>
        <translation>O portal de captura do KDE não respondeu: </translation>
    </message>
    <message>
        <location filename="../src/ScreenCast.cpp" line="81"/>
        <location filename="../src/ScreenCast.cpp" line="92"/>
        <source>The capture was cancelled.</source>
        <translation>A captura foi cancelada.</translation>
    </message>
    <message>
        <location filename="../src/ScreenCast.cpp" line="99"/>
        <source>You did not allow the capture.</source>
        <translation>Você não permitiu a captura.</translation>
    </message>
    <message>
        <location filename="../src/ScreenCast.cpp" line="100"/>
        <source>The portal delivered no image.</source>
        <translation>O portal não entregou nenhuma imagem.</translation>
    </message>
    <message>
        <location filename="../src/ScreenCast.cpp" line="104"/>
        <source>Could not open PipeWire.</source>
        <translation>Não foi possível abrir o PipeWire.</translation>
    </message>
</context>
<context>
    <name>SetupWizard</name>
    <message>
        <location filename="../src/SetupWizard.cpp" line="35"/>
        <source>Set up DLSS 5 Live Flow</source>
        <translation>Configurar o DLSS 5 Live Flow</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="37"/>
        <source>The DLSS 5 network</source>
        <translation>A rede do DLSS 5</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="38"/>
        <source>Pick nvngx_dlssnr.dll (or the folder holding it).</source>
        <translation>Escolha a nvngx_dlssnr.dll (ou a pasta que a contém).</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="41"/>
        <source>Choose file…</source>
        <translation>Escolher arquivo…</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="41"/>
        <source>Choose folder…</source>
        <translation>Escolher pasta…</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="51"/>
        <source>DLSS 5 folder</source>
        <translation>Pasta do DLSS 5</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="57"/>
        <source>NVIDIA&apos;s network runs inside Wine. Pick which one to use; the app prepares its own prefix.</source>
        <translation>A rede da NVIDIA roda dentro do Wine. Escolha qual usar; o app prepara um prefixo próprio.</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="62"/>
        <source>No Wine/Proton found. Install Proton (Steam) or the wine package.</source>
        <translation>Nenhum Wine/Proton encontrado. Instale o Proton (Steam) ou o pacote wine.</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="69"/>
        <source>Test</source>
        <translation>Teste</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="70"/>
        <source>An image goes through the network to confirm everything works.</source>
        <translation>Uma imagem passa pela rede para confirmar que tudo funciona.</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="73"/>
        <source>Test again</source>
        <translation>Testar de novo</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="93"/>
        <source>Preparing the Wine prefix (may take a minute)…</source>
        <translation>Preparando o prefixo do Wine (pode levar um minuto)…</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="99"/>
        <source>Prefix ready.</source>
        <translation>Prefixo pronto.</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="109"/>
        <source>The network process (nvngx.dll.exe) was not found next to the app.</source>
        <translation>O processo da rede (nvngx.dll.exe) não foi encontrado junto do app.</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="121"/>
        <source>Testing…</source>
        <translation>Testando…</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="130"/>
        <source>Wine did not answer within 60 s.</source>
        <translation>O Wine não respondeu em 60 s.</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="132"/>
        <source>Done!</source>
        <translation>Pronto!</translation>
    </message>
    <message>
        <location filename="../src/SetupWizard.cpp" line="132"/>
        <source>The test failed: </source>
        <translation>O teste falhou: </translation>
    </message>
</context>
<context>
    <name>Shortcuts</name>
    <message>
        <location filename="../src/Shortcuts.cpp" line="45"/>
        <source>Turn Live Flow on/off</source>
        <translation>Ligar/desligar o Live Flow</translation>
    </message>
</context>
<context>
    <name>Toggle</name>
    <message>
        <location filename="../src/Style.cpp" line="77"/>
        <source>Off</source>
        <translation>Off</translation>
    </message>
    <message>
        <location filename="../src/Style.cpp" line="78"/>
        <source>On</source>
        <translation>On</translation>
    </message>
</context>
<context>
    <name>VkCompute</name>
    <message>
        <location filename="../src/VkCompute.cpp" line="20"/>
        <source>Vulkan is not available.</source>
        <translation>O Vulkan não está disponível.</translation>
    </message>
    <message>
        <location filename="../src/VkCompute.cpp" line="28"/>
        <source>No NVIDIA GPU found in Vulkan.</source>
        <translation>Nenhuma GPU NVIDIA encontrada no Vulkan.</translation>
    </message>
    <message>
        <location filename="../src/VkCompute.cpp" line="33"/>
        <source>The GPU has no graphics queue.</source>
        <translation>A GPU não tem fila gráfica.</translation>
    </message>
    <message>
        <location filename="../src/VkCompute.cpp" line="46"/>
        <source>Could not create the Vulkan device.</source>
        <translation>Não foi possível criar o dispositivo Vulkan.</translation>
    </message>
</context>
<context>
    <name>WineEnv</name>
    <message>
        <location filename="../src/WineEnv.cpp" line="19"/>
        <source>(system)</source>
        <translation>(sistema)</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="31"/>
        <source>Wine</source>
        <translation>Wine</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="43"/>
        <source>Running Wine failed (%1): %2</source>
        <translation>Falha ao executar o Wine (%1): %2</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="57"/>
        <source>%1 not found (install the NVIDIA driver with Wine support).</source>
        <translation>Não encontrei %1 (instale o driver NVIDIA com suporte a Wine).</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="59"/>
        <source>Could not copy the NGX runtime into the prefix.</source>
        <translation>Não foi possível copiar o runtime NGX para o prefixo.</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="79"/>
        <source>Could not query the NVIDIA GPU (nvidia-smi).</source>
        <translation>Não foi possível consultar a GPU NVIDIA (nvidia-smi).</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="81"/>
        <source>This GPU is not supported by the DLSS 5 network (it needs an RTX 20 or newer).</source>
        <translation>Esta GPU não é suportada pela rede do DLSS 5 (precisa de uma RTX 20 ou mais nova).</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="121"/>
        <source>DLSS Super Resolution needs a Proton (with DXVK-NVAPI); the chosen Wine has none.</source>
        <translation>O DLSS Super Resolution precisa de um Proton (com DXVK-NVAPI); o Wine escolhido não tem.</translation>
    </message>
    <message>
        <location filename="../src/WineEnv.cpp" line="126"/>
        <source>Could not copy DXVK-NVAPI into the prefix.</source>
        <translation>Não foi possível copiar o DXVK-NVAPI para o prefixo.</translation>
    </message>
</context>
<context>
    <name>WorkerClient</name>
    <message>
        <location filename="../src/WorkerClient.cpp" line="13"/>
        <source>The network process did not start in time.</source>
        <translation>O processo da rede não iniciou a tempo.</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="16"/>
        <source>The network process ended unexpectedly (code %1).</source>
        <translation>O processo da rede terminou inesperadamente (código %1).</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="19"/>
        <source>Could not start Wine.</source>
        <translation>Não foi possível iniciar o Wine.</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="102"/>
        <source>The driver&apos;s NGX runtime (_nvngx.dll) is not in the Wine prefix.</source>
        <translation>O runtime NGX do driver (_nvngx.dll) não está no prefixo do Wine.</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="103"/>
        <source>The driver&apos;s NGX runtime is incompatible with DLSS Super Resolution.</source>
        <translation>O runtime NGX do driver é incompatível com o DLSS Super Resolution.</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="104"/>
        <source>DLSS Super Resolution did not start (the prefix needs DXVK-NVAPI from a Proton).</source>
        <translation>O DLSS Super Resolution não iniciou (o prefixo precisa do DXVK-NVAPI de um Proton).</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="105"/>
        <source>DLSS Super Resolution could not create the upscaler. Turn it off under DLSS 5 network.</source>
        <translation>O DLSS Super Resolution não conseguiu criar o upscaler. Desligue-o em Rede do DLSS 5.</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="106"/>
        <source>Vulkan is not available in Wine.</source>
        <translation>O Vulkan não está disponível no Wine.</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="107"/>
        <source>Could not load the DLSS 5 DLL.</source>
        <translation>Não foi possível carregar a DLL do DLSS 5.</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="108"/>
        <source>The chosen DLL is not the DLSS 5 network.</source>
        <translation>A DLL escolhida não é a rede do DLSS 5.</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="109"/>
        <source>This DLSS 5 DLL version is not supported (the architecture patch was not found).</source>
        <translation>Esta versão da DLL do DLSS 5 não é suportada (o ajuste de arquitetura não foi encontrado).</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="110"/>
        <source>NVIDIA refused to start the network (NGX). Check the driver.</source>
        <translation>A NVIDIA recusou iniciar a rede (NGX). Verifique o driver.</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="111"/>
        <source>The DLSS 5 network refused this image size.</source>
        <translation>A rede do DLSS 5 recusou este tamanho de imagem.</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="112"/>
        <source>The DLSS 5 network failed on a frame.</source>
        <translation>A rede do DLSS 5 falhou ao processar um quadro.</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="113"/>
        <source>The network process could not open the shared memory.</source>
        <translation>O processo da rede não conseguiu abrir a memória compartilhada.</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="114"/>
        <source>Error talking to the network process.</source>
        <translation>Erro de comunicação com o processo da rede.</translation>
    </message>
    <message>
        <location filename="../src/WorkerClient.cpp" line="116"/>
        <source>Network process error: </source>
        <translation>Erro no processo da rede: </translation>
    </message>
</context>
<context>
    <name>main</name>
    <message>
        <location filename="../src/main.cpp" line="32"/>
        <source>Starts Live Flow without a window (testing).</source>
        <translation>Liga o Live Flow sem janela (teste).</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="33"/>
        <source>With --headless-on: whole screen instead of a window.</source>
        <translation>Com --headless-on: tela inteira em vez de janela.</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="34"/>
        <source>Path of nvngx_dlssnr.dll.</source>
        <translation>Caminho da nvngx_dlssnr.dll.</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="35"/>
        <source>With --headless-on: FLOW MFG with this multiplier (2-6).</source>
        <translation>Com --headless-on: FLOW MFG com este multiplicador (2-6).</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="36"/>
        <source>With --headless-on: frame generator, flow, dlss or fsr.</source>
        <translation>Com --headless-on: gerador de quadros, flow, dlss ou fsr.</translation>
    </message>
    <message>
        <location filename="../src/main.cpp" line="37"/>
        <source>With --headless-on: network passes per frame (1-3).</source>
        <translation>Com --headless-on: passadas da rede por quadro (1-3).</translation>
    </message>
</context>
</TS>

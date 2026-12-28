# DLSS 5 Live Flow para Linux

[English](README.md) · **Português (Brasil)** · [中文](README.zh-CN.md)

> A interface está em inglês, português do Brasil e chinês simplificado: troque no Menu, no canto inferior esquerdo (Idioma). Em Sobre ficam a versão, o link do projeto e as licenças.

Aplica a rede do DLSS 5 da NVIDIA (`nvngx_dlssnr.dll`) ao vivo sobre uma janela ou a tela inteira no Linux,
com geração de quadros opcional (FLOW MFG, x2–x6) e upscaling com DLSS Super Resolution.

Projeto independente e não oficial. Sem ligação com a NVIDIA nem com a NODIX-TECH. Inspirado no Live Flow do
DLSS 5 MANAGER da NODIX-TECH; nenhum código dele é usado.

## Requisitos

KDE Plasma 6 no Wayland e uma placa NVIDIA RTX com o driver proprietário.

### Para rodar

```sh
sudo pacman -S --needed qt6-base qt6-svg layer-shell-qt pipewire wireplumber vulkan-icd-loader \
    nvidia-utils xdg-desktop-portal-kde wine
```

- `nvidia-utils` traz o driver Vulkan, o `nvidia-smi` e o runtime NGX para Wine (`/usr/lib/nvidia/wine`).
- `xdg-desktop-portal-kde` mostra o diálogo de escolha da janela ou da tela.
- `wine` pode ser trocado por um Proton do Steam (por exemplo, o Proton-CachyOS); o app procura os dois.

### Para compilar

```sh
sudo pacman -S --needed base-devel cmake pkgconf vulkan-headers mingw-w64-gcc shaderc qt6-tools
```

- `mingw-w64-gcc` compila o processo que roda a rede dentro do Wine.
- `shaderc` compila os shaders.

## A DLL da rede

A `nvngx_dlssnr.dll` não faz parte do código-fonte.

- **Distribuída com o app:** a 310.9.16 (com `sm_75`, `sm_86` e `sm_120`, roda em RTX 20, 30, 40 e 50) está
  anexada às [releases](../../releases). Numa RTX 3080 Ti: ~3,9 ms por quadro a 640x360. Ela traz dois modelos,
  escolhidos em **Rede do DLSS 5 → Modelo**: o rápido (~3,7 ms) e o de qualidade (~7,9 ms).
- **Sua própria DLL:** qualquer versão pode ser escolhida no primeiro uso ou depois em
  **Rede do DLSS 5 → Trocar DLL**. Há versões no [rhi-repo](https://github.com/RankFTW/rhi-repo/releases)
  (a `310.8.SF-v2` roda numa RTX 30, ~2,5x mais lenta).
- **Não serve numa RTX 30/20:** a 310.9.16 oficial assinada pela NVIDIA só traz `sm_120` (RTX 50).

## Upscaling (DLSS Super Resolution)

Em **Super Resolution → Upscaling**. Desligado: a rede roda no tamanho da janela. Ligado: ela roda em Ultra
Performance (33%), Performance (50%), Equilibrado (58%), Qualidade (67%) ou DLAA (100%, o Super Resolution só
como antialiasing), e o DLSS Super Resolution devolve o tamanho da janela. Na primeira vez o app baixa a
`nvngx_dlss.dll` do SDK público da NVIDIA (~60 MB, github.com/NVIDIA/DLSS). Precisa de um Proton (usa o
DXVK-NVAPI dele).

**Modelo SR:** Automático segue a NVIDIA (K em Qualidade e Equilibrado, M em Performance, L em Ultra
Performance); dá para fixar J, K, L ou M.

Como num jogo, cada quadro é reduzido num ponto diferente dentro do pixel (jitter Halton) e o SR junta os
quadros para reconstruir o detalhe. Contra o DLSS 5 em resolução cheia (1280x720, 40 quadros):

| Resolução | Esticado | DLSS SR |
|---|---|---|
| 50% | 29,6 dB | 35,4 dB |
| 58% | 30,1 dB | 33,3 dB |
| 67% | 31,7 dB | 35,3 dB |

## Geração de quadros (FLOW MFG)

Por par de quadros reais:

1. **Movimento** (`shaders/flow_est.comp`): pirâmide de até 800x450, busca de candidatos em cada nível
   (vizinhos, o par anterior, desvios), refinamento sub-pixel, e os dois sentidos com teste de ida e volta.
   Onde a ida e volta falha (algo sendo coberto ou descoberto), o movimento vem da área parecida mais próxima
   que passa no teste. O resultado sobe para o tamanho do quadro guiado pelas bordas da imagem.
2. **Quadros intermediários** (`shaders/mfg.comp`): o movimento dos dois quadros é espalhado até o instante t;
   onde dois pontos caem no mesmo pixel ganha o de melhor correspondência. Uma superfície vista nos dois quadros
   é tirada dos dois; uma vista só em um (coberta ou descoberta) é tirada só desse, nunca misturando as duas,
   que é o que cria o rastro duplo. Pixels parados há vários quadros (HUD) ficam como no quadro real.

Qualidade (PSNR do quadro gerado contra o quadro real do meio, 7 trechos de um vídeo de 60 FPS reduzido a 30):
x2 43,9 dB, x4 41,7 dB; objeto sintético rápido com HUD 42,9 dB (HUD 78 dB). Custo do x2
(`build/manual_fg_bench`, RTX 3080 Ti): 2560x1440 ~17 ms, 3840x2160 ~39 ms.

### NVIDIA DLSS FG (opcional)

A lista Gerador também oferece o DLSS Frame Generation da NVIDIA (o runtime nativo para Linux, baixado do SDK
do DLSS da NVIDIA no primeiro uso, ~7 MB). Aqui ele não recebe dados de movimento do jogo (só a imagem
capturada) e depende do próprio fluxo óptico: nos mesmos trechos x2 43,8 dB, x4 41,0 dB, mas o objeto sintético
rápido 30,1 dB e o HUD 45 dB — o FLOW MFG continua sendo o padrão.

RTX 40/50 rodam como a NVIDIA entrega. Nas RTX 20/30 ele usa o [dlssg-open](https://github.com/dniminenn/dlssg-open)
(MIT, `third_party/dlssg-open`): o app se reinicia uma vez com o ajuste de NVML e a camada Vulkan dele, o que também
libera até x6. A compilação precisa de internet uma vez: o CMake baixa os headers e a `libnvsdk_ngx.a` do SDK NGX da
NVIDIA num commit fixo (`-DLF_DLSS_FG=OFF` compila sem o DLSS FG).

### AMD FSR 3.1 FG (opcional)

Também na lista Gerador, só x2: a interpolação de quadros do FSR 3.1 da AMD, do FidelityFX SDK v1.1.4
(`third_party/fidelityfx`, MIT, com alguns ajustes para compilar no Linux; os shaders vêm pré-compilados). Recebendo só a
imagem, o FSR apenas mistura os dois quadros (vídeo 40,7 dB, objeto rápido 21,3 dB), então ele recebe a estimativa de
movimento do FLOW MFG e faz a síntese: vídeo 43,4 dB, objeto rápido 35,3 dB, HUD 38 dB.

## Compilar

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build          # testes
build/dlss5-liveflow            # roda direto do build
```

Pacote do Arch: `cd packaging && makepkg -si`, depois abra "DLSS 5 Live Flow" pelo menu.

## Primeira execução

1. Baixe a `nvngx_dlssnr.dll`, ou escolha o seu arquivo ou a pasta dele; ela vai para `~/.local/share/dlss5-liveflow/ngx`.
2. Escolha o Wine/Proton; o app prepara um prefixo próprio em `~/.local/share/dlss5-liveflow/prefix`.
3. Opcional: baixe o DLSS Super Resolution (precisa de um Proton). Também dá para fazer depois.
4. Uma imagem de teste passa pela rede ao vivo na sua GPU, com 2 passadas: arraste a divisória para comparar o antes e o depois.

Depois: **Ligar**, escolha a janela no diálogo do KDE (só da primeira vez) e ajuste o visual ao vivo.
`Ctrl+Alt+L` liga e desliga de qualquer lugar. Fechar a janela deixa o app na bandeja.

- **Janela específica** (padrão): o efeito acompanha a janela e aparece no Sunshine/OBS.
- **Tela inteira**: o efeito cobre a tela, mas não aparece em gravações nem no streaming.

Registros: `~/.cache/dlss5-liveflow/liveflow.log` e `worker.log`.

## Licença

[MIT](LICENSE) para o código deste projeto. As DLLs da NVIDIA, o runtime do DLSS FG e a biblioteca do SDK NGX ligada
para o DLSS FG seguem os termos da NVIDIA. `third_party/dlssg-open` e `third_party/fidelityfx` (AMD) são MIT (LICENSE próprios).
A imagem de teste da configuração é um quadro de Charge, (CC) Blender Foundation, studio.blender.org, [CC BY 4.0](assets/setup/CREDITS.md).
A fonte da interface é a [Saira](assets/fonts/OFL.txt) (SIL OFL 1.1).

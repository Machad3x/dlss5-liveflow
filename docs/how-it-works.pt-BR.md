# Como funciona

[English](how-it-works.md) · **Português (Brasil)** · [中文](how-it-works.zh-CN.md)

[← Voltar ao README](../README.pt-BR.md)

O que acontece dentro do app e o que foi medido. Para usar o app, basta o README.

## Super Resolution

Como num jogo, cada quadro é reduzido num ponto diferente dentro do pixel (jitter Halton) e o SR junta os
quadros para reconstruir o detalhe. Contra o DLSS 5 em resolução cheia (1280x720, 40 quadros):

| Resolução | Esticado | DLSS SR |
|---|---|---|
| 50% | 29,6 dB | 35,4 dB |
| 58% | 30,1 dB | 33,3 dB |
| 67% | 31,7 dB | 35,3 dB |

## Geração de quadros (FLOW MFG)

Por par de quadros reais:

1. **Movimento** ([`shaders/flow_est.comp`](../shaders/flow_est.comp)): pirâmide de até 800x450, busca de candidatos em cada nível
   (vizinhos, o par anterior, desvios), refinamento sub-pixel, e os dois sentidos com teste de ida e volta.
   Onde a ida e volta falha (algo sendo coberto ou descoberto), o movimento vem da área parecida mais próxima
   que passa no teste. O resultado sobe para o tamanho do quadro guiado pelas bordas da imagem.
2. **Quadros intermediários** ([`shaders/mfg.comp`](../shaders/mfg.comp)): o movimento dos dois quadros é espalhado até o instante t;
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
(MIT, [`third_party/dlssg-open`](../third_party/dlssg-open)): o app se reinicia uma vez com o ajuste de NVML e a camada Vulkan dele, o que também
libera até x6. A compilação precisa de internet uma vez: o CMake baixa os headers e a `libnvsdk_ngx.a` do SDK NGX da
NVIDIA num commit fixo (`-DLF_DLSS_FG=OFF` compila sem o DLSS FG).

### AMD FSR 3.1 FG (opcional)

Também na lista Gerador, só x2: a interpolação de quadros do FSR 3.1 da AMD, do FidelityFX SDK v1.1.4
([`third_party/fidelityfx`](../third_party/fidelityfx), MIT, com alguns ajustes para compilar no Linux; os shaders vêm pré-compilados). Recebendo só a
imagem, o FSR apenas mistura os dois quadros (vídeo 40,7 dB, objeto rápido 21,3 dB), então ele recebe a estimativa de
movimento do FLOW MFG e faz a síntese: vídeo 43,4 dB, objeto rápido 35,3 dB, HUD 38 dB.

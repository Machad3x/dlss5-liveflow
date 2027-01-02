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

Em 100% não há jitter: não há o que reconstruir, e ler entre os pixels só suavizaria o quadro.

Com intensidade acima de 1, o app amplifica o que a rede mudou, comparando no tamanho da rede. Se comparasse com a
captura em tamanho cheio, amplificaria também o detalhe que o SR perdeu.

O **Detalhe original** ([`shaders/compose.comp`](../shaders/compose.comp)) dispensa o SR: a rede roda no quadro menor, e a
diferença entre o resultado e a entrada dela é esticada e somada à captura. Numa simulação sem a rede (1280x720, 67%,
intensidade 1,8), deu 48,6 dB contra 32,3 dB do resultado esticado. É o melhor caso: supõe que a rede muda um quadro
pequeno do mesmo jeito que muda um cheio.

## Geração de quadros (FLOW MFG)

Por par de quadros reais:

1. **Movimento** ([`shaders/flow_est.comp`](../shaders/flow_est.comp)): pirâmide de até 800x450 (960x540 para quadros em 1080p, com uma passada leve no fim), busca de candidatos em cada nível
   (vizinhos, o par anterior, desvios), refinamento sub-pixel, e os dois sentidos com teste de ida e volta.
   Onde a ida e volta falha (algo sendo coberto ou descoberto), o movimento vem da área parecida mais próxima
   que passa no teste. O resultado sobe para o tamanho do quadro guiado pelas bordas da imagem.
   Uma só estimativa por par serve à rede e aos quadros intermediários.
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

## ANR: Super Resolution e Frame Generation (experimental)

O [Apex Neural Rendering](https://github.com/apex-compute/ANR) 0.2.1 tem uma biblioteca nativa para Linux. O app a carrega em um dispositivo Vulkan
próprio ([`src/AnrDevice.cpp`](../src/AnrDevice.cpp)) e troca os quadros com ela na placa, ou pela memória quando o driver não permite. Os
autores não publicam licença, então nada dela está neste repositório: o app baixa a release fixada e confere o SHA256.

- O **ANR SR** roda no app, sobre o resultado da rede, então é igual com e sem Proton. Recebe o mesmo jitter e o mesmo
  movimento que o DLSS SR.
- O **ANR FG** recebe a estimativa de movimento do FLOW MFG e profundidade plana. Sem o movimento ele não serve
  (15,0 dB contra 32,1 dB).

Medido com `build/manual_anr` em uma cena sintética em movimento (RTX 3080 Ti, NVIDIA 620.85.02), então não dá para
comparar com os trechos acima; ainda sem jogo:

| Tamanho | SR a partir de | SR (só esticada) | FG x2, mediana |
|---|---|---|---|
| 1280x720 | 67% | 2,6 ms, 39,8 dB (36,6) | 12,7 ms, 36,7 dB |
| 1920x1080 | 67% | 4,6 ms, 42,4 dB (38,9) | 13,0 ms, 39,2 dB |
| 2560x1440 | 67% | 6,9 ms, 44,4 dB (40,4) | 16,7 ms, 41,1 dB |
| 3840x2160 | 50% | 11,9 ms, 44,2 dB (42,0) | 33,1 ms, 44,0 dB |

Trazendo os quadros de volta para a memória, como faz o `build/manual_fg_bench`, o FG x2 leva 25,7 ms em 2560x1440 e
51,5 ms em 3840x2160, contra 20,3 e 42,4 ms do FLOW MFG.

## Sem Wine nem Proton (experimental)

A NVIDIA só distribui a rede do DLSS 5 como DLL do Windows. Em **Configurações**, a opção **Sem Proton** roda essa
DLL em um processo Linux, o `dlss5-net` ([`worker/pe_loader.c`](../worker/pe_loader.c)): ele carrega a `nvngx_dlssnr.dll`, responde às
poucas funções do Windows que ela chama e entrega ao driver as chamadas de Vulkan. O trabalho da placa é o mesmo, então isso poupa a
instalação do Wine e o prefixo, não tempo de GPU.

- Se a rede ou o Super Resolution não iniciar assim, o app usa o último Proton ou Wine escolhido, ou o primeiro que encontrar.
- O DLSS Super Resolution roda no mesmo processo, pela biblioteca para Linux do SDK público da NVIDIA (outro download, de ~60 MB).
  Ele precisa da `libnvidia-ngx.so.1` do driver (do pacote `nvidia-utils`, no Arch).
- Uma versão nova da DLL pode chamar funções do Windows que o carregador não tem; `~/.cache/dlss5-liveflow/worker.log` diz quais.

## Driver NVK do Mesa (experimental)

A rede, o DLSS Super Resolution e o DLSS FG também rodam no NVK, o driver de código aberto, com um Mesa corrigido. Testado
só em uma RTX 3080 Ti com o Mesa 26.3.3, em sessões curtas.

O NVK tem suporte experimental a DLSS desde o Mesa 26.2 (`NVK_EXPERIMENTAL=dlss`, que o app liga sozinho).
[`packaging/mesa-nvk-dlss5.patch`](../packaging/mesa-nvk-dlss5.patch) acrescenta o que ainda falta:

1. **zstd:** o código da placa vem comprimido na DLL, e o NVK não descomprime.
2. **Pilha e janelas de memória:** os programas da rede leem esses endereços de campos que o NVK deixa em zero.
3. **Constantes:** alguns programas do Super Resolution e do FG leem as suas em um banco que o NVK não liga.
4. **Funções externas:** 11 programas da biblioteca do Super Resolution para Linux (modelo K) citam uma função que só existe no CUDA,
   para erros internos. O NVK recusava esses programas, e as bordas saíam com um padrão de grade.

O pacote do driver da NVIDIA (`nvidia-utils`, no Arch) continua instalado, por causa dos arquivos do NGX; o módulo de kernel da NVIDIA não é usado. O DLSS FG
também precisa do `ptxas` da NVIDIA (do pacote `cuda`, no Arch, ou do CUDA Toolkit da NVIDIA, nas outras; ou indique o caminho em `LF_PTXAS`): parte do FG só traz código para
RTX 40, e o NVK não compila o restante. A primeira abertura gera esse código e o guarda no cache do app.

O app faz isso sozinho: em uma placa RTX que usa o NVK sem o patch, ou com uma versão antiga dele, um aviso leva à página
**Driver NVK** (a configuração inicial ganha um passo próprio). Ela confere os programas de compilação, baixa o código do Mesa
(conferido pelo SHA512), compila só o NVK e roda a rede no resultado, com progresso e log. O driver fica em
`~/.local/share/dlss5-liveflow/nvk/` e só o app o usa; o Mesa do sistema não muda. Um driver escolhido com `VK_DRIVER_FILES`
tem prioridade.

Se faltar algo para compilar, o app mostra o comando que instala, nas famílias Arch, Fedora e Debian; a compilação só foi testada no Arch,
e o `apt` também precisa dos repositórios de código-fonte (`deb-src`) ativados. O teste cobre a rede, não o Super Resolution nem o FG.

A mesma compilação à mão:

```sh
packaging/nvk-build.sh packaging/mesa-nvk-dlss5.patch /tmp/nvk-build "$HOME/.local/share/mesa-nvk-dlss5"
VK_DRIVER_FILES="$HOME/.local/share/mesa-nvk-dlss5/share/vulkan/icd.d/nouveau_icd.x86_64.json" dlss5-liveflow
```

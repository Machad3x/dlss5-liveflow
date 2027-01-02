<div align="center">

<img src="packaging/icons/dlss5-liveflow.svg" width="96" alt="">

# DLSS 5 Live Flow para Linux

A rede do DLSS 5 da NVIDIA, ao vivo sobre qualquer janela ou a tela inteira.

[English](README.md) · **Português (Brasil)** · [中文](README.zh-CN.md)

<img src="docs/images/home-pt-BR.png" width="820" alt="Tela inicial: o botão Ligar, as cinco etapas à esquerda e o visual, os quadros gerados e o HUD à direita">

</div>

Aplica a rede do DLSS 5 (`nvngx_dlssnr.dll`) à imagem de um jogo ou de qualquer outra janela enquanto você usa. Também
gera quadros (x2 a x6) e faz upscaling com o DLSS Super Resolution.

Projeto independente e não oficial, sem ligação com a NVIDIA nem com a NODIX-TECH. Inspirado no Live Flow do
DLSS 5 MANAGER da NODIX-TECH; nenhum código dele é usado.

[Veja o efeito](#veja-o-efeito) · [Requisitos](#requisitos) · [Instalar](#instalar) · [Primeira execução](#primeira-execução) ·
[Como usar](#como-usar) · [A DLL da rede](#a-dll-da-rede) · [Compilar do código-fonte](#compilar-do-código-fonte) ·
[Como funciona](docs/how-it-works.pt-BR.md)

## Veja o efeito

<div align="center">

<img src="docs/images/compare-pt-BR.png" width="820" alt="O teste da configuração: a mesma imagem antes da rede, à esquerda da divisória, e depois dela, à direita">

</div>

O último passo da configuração passa esta imagem pela rede ao vivo na sua GPU. Arraste a divisória para comparar o
antes e o depois. Captura feita numa RTX 3080 Ti, com o visual Natural e 2 passadas.

<sub>Imagem: um quadro de [Charge](https://studio.blender.org/films/charge/), (CC) Blender Foundation, studio.blender.org, [CC BY 4.0](assets/setup/CREDITS.md), processado pela rede no lado "depois".</sub>

## Requisitos

- **Sistema:** KDE Plasma 6 no Wayland. Os passos abaixo são para o Arch Linux e derivados, como o CachyOS, e para o Fedora (testado no Fedora 45).
- **Placa de vídeo:** NVIDIA RTX 20, 30, 40 ou 50 com o driver proprietário. O NVK do Mesa também funciona, de forma experimental, [com um patch que o app compila para si](docs/how-it-works.pt-BR.md#driver-nvk-do-mesa-experimental).
- **Wine ou um Proton do Steam:** a rede roda dentro dele. Nesse caso, o DLSS Super Resolution precisa de um Proton, por exemplo o Proton-CachyOS. Um modo experimental [dispensa os dois](docs/how-it-works.pt-BR.md#sem-wine-nem-proton-experimental).

## Instalar

### Arch Linux e derivados

```sh
sudo pacman -S --needed git base-devel
git clone https://github.com/Machad3x/dlss5-liveflow.git
cd dlss5-liveflow/packaging
makepkg -si
```

O `makepkg` instala as dependências, compila o app e o instala. Depois, abra o **DLSS 5 Live Flow** pelo menu.

Para atualizar, rode `git pull` e `makepkg -si` de novo na mesma pasta.

### Fedora

```sh
sudo dnf install git
git clone https://github.com/Machad3x/dlss5-liveflow.git
dlss5-liveflow/packaging/fedora-install.sh
```

O script instala as dependências, compila o pacote do app e o instala. Depois, abra o **DLSS 5 Live Flow** pelo menu.
Para atualizar, rode `git pull` na pasta e o script de novo.

O driver da NVIDIA não está nos repositórios do próprio Fedora. Se você ainda não o tem, ative o [RPM Fusion](https://rpmfusion.org/Configuration)
e instale o `akmod-nvidia` e o `xorg-x11-drv-nvidia-cuda`, que traz o `nvidia-smi`. Se o seu driver veio de outro repositório, como o
negativo17, fique com ele: os dois conflitam.

## Primeira execução

A configuração tem quatro passos, feitos uma vez só:

1. **Rede do DLSS 5:** baixe a `nvngx_dlssnr.dll`, ou escolha o seu arquivo ou a pasta dele.
2. **Wine ou Proton:** escolha um. O app prepara um prefixo próprio e não mexe nos seus jogos.
3. **Super Resolution (opcional):** baixe o arquivo da NVIDIA. Também dá para fazer depois.
4. **Teste:** uma imagem passa pela rede ao vivo, para confirmar que tudo funciona.

Depois, abra o jogo, clique em **Ligar** e escolha a janela no diálogo do KDE (só da primeira vez).

`Ctrl+Alt+L` liga e desliga de qualquer lugar. Fechar a janela deixa o app na bandeja.

## Como usar

O **Início** tem os ajustes do dia a dia. As barras à esquerda seguem o caminho do quadro e abrem os ajustes de cada etapa:

| Etapa | O que faz |
|---|---|
| **Captura** | Uma janela ou a tela inteira, e qual monitor. |
| **Rede do DLSS 5** | O visual (Fiel, Natural, Forte / Cinematográfico, Extremo / Overdrive), controles para refinar, o modelo (Rápido ou Qualidade), 1 a 3 passadas e a DLL. |
| **Super Resolution** | Roda a rede em resolução menor e devolve a imagem ao tamanho da janela. |
| **Geração de quadros** | Cria de x2 a x6 quadros com FLOW MFG, NVIDIA DLSS FG, AMD FSR 3.1 FG (só x2) ou ANR FG. |
| **Tela** | O HUD sobre o vídeo: FPS, Tempo de quadro, Tempo DLSS, Latência de entrada, com um interruptor geral. |

**Configurações**, no pé da barra lateral, tem o que é do computador: rodar a rede com Proton ou Wine (e qual) ou sem
eles, o idioma (inglês, português do Brasil ou chinês simplificado), abrir com o sistema, a bandeja, o atalho de teclado,
as predefinições salvas por jogo, e os registros e informações do sistema para um relato de erro.

O **Menu**, no canto inferior esquerdo, tem o Sobre e **Salvar predefinição para este jogo**, que traz seus ajustes de volta sempre que esse jogo for capturado.

### Janela ou tela inteira

- **Janela específica** (padrão): o efeito acompanha a janela e aparece no Sunshine/OBS.
- **Tela inteira**: o efeito cobre a tela, mas não aparece em gravações nem no streaming.

Enquanto a janela escolhida não está na frente, o efeito some e a rede pausa, deixando a placa livre.

### Super Resolution

| Resolução | Parte do tamanho da janela |
|---|---|
| Ultra Performance | 33% |
| Performance | 50% |
| Equilibrado | 58% |
| Qualidade | 67% |
| DLAA | 100%, só como antialiasing |

Com o **Upscaling** desligado, a rede roda no tamanho da janela. **Upscaler** escolhe o que devolve a imagem ao tamanho:

- **NVIDIA DLSS SR** (padrão): na primeira vez, o app baixa o arquivo da NVIDIA (~60 MB) do
  [SDK público da NVIDIA](https://github.com/NVIDIA/DLSS).
- **ANR SR** (experimental): do [Apex Neural Rendering](https://github.com/apex-compute/ANR). Na primeira vez, o app baixa o SDK dele (~56 MB)
  ou usa o `anr-sdk-linux-x64-0.2.1.tar.gz` da sua pasta Downloads. Os autores só permitem jogos de um jogador e offline.
- **Detalhe original** (experimental): mantém a imagem do próprio jogo e soma só o que a rede mudou, então nada do original
  perde nitidez. Não baixa nada.

- **Auto (GPU)**, ligado por padrão, escolhe o modelo da rede, a resolução e o modelo SR para a geração da sua placa.
  Escolher qualquer um deles à mão o desliga.
- **Modelo SR** (só no DLSS SR): Automático segue a NVIDIA (K em Qualidade e Equilibrado, M em Performance, L em Ultra Performance). Dá
  para fixar J, K, L ou M.

### Geração de quadros

| Gerador | Quando usar |
|---|---|
| **FLOW MFG** (padrão) | Feito para imagens capturadas; o melhor resultado com movimento rápido e HUD. x2 a x6. |
| **NVIDIA DLSS FG** | Baixado no primeiro uso (~7 MB). Nas RTX 20/30 o app se reinicia uma vez para ativá-lo. |
| **AMD FSR 3.1 FG** | Só x2. |
| **ANR FG** (experimental) | Vem no mesmo SDK do ANR SR. Até x6, para imagens de pelo menos 640x360. Só para jogos de um jogador e offline. |

As medições por trás disso estão em [Como funciona](docs/how-it-works.pt-BR.md).

### OptiScaler, dentro do jogo

A página **OptiScaler** instala o [OptiScaler](https://github.com/optiscaler/OptiScaler) num jogo, para o DLSS 5 rodar dentro dele,
sem capturar a tela. Ela lista seus jogos da Steam com os banners; **Escolher a pasta de um jogo** serve para os outros.

- **[OptiScaler F5](https://github.com/janblade/OptiScaler-F5-DLSSNR-Multipass)**: Stable ou Nightly, com outros pesos do modelo, se você
  quiser. Ele não traz a `nvngx_dlssnr.dll`, então o app baixa a que você escolher ou usa a cópia dele.
- **[DLSS Unlocked](https://github.com/ShyVortex/dlss-unlocked)**: a versão mais recente, que já vem com a DLL.

Os conjuntos de kernels INT8, FP8 e NVFP4 dele ficam de fora: precisam de funções da NvAPI que o Proton ainda não tem.

Depois, a página mostra o que colocar nas opções de inicialização do jogo. **Remover** tira tudo e devolve os arquivos originais.
Não use em jogos com anti-cheat: sua conta pode ser banida.

### Onde ficam os arquivos

| O quê | Onde |
|---|---|
| Configurações | `~/.config/dlss5-liveflow/settings.json` |
| DLL da rede | `~/.local/share/dlss5-liveflow/ngx` |
| Prefixo do Wine | `~/.local/share/dlss5-liveflow/prefix` |
| Downloads do OptiScaler | `~/.cache/dlss5-liveflow/optiscaler` |
| Registros | `~/.cache/dlss5-liveflow/liveflow.log` e `worker.log` |

## A DLL da rede

A `nvngx_dlssnr.dll` é da NVIDIA e não faz parte do código-fonte.

- **Baixada pelo app:** a versão 310.9.16, das [releases](../../releases) deste projeto, conferida antes de instalar.
  Roda em RTX 20, 30, 40 e 50 (`sm_75`, `sm_86` e `sm_120`) e traz dois modelos. Numa RTX 3080 Ti a 640x360, o Rápido
  leva ~3,7 ms por quadro e o Qualidade, ~7,9 ms.
- **Sua própria DLL:** escolha na primeira execução ou depois em **Rede do DLSS 5 → Trocar DLL**. Há versões no
  [rhi-repo](https://github.com/RankFTW/rhi-repo/releases) (a `310.8.SF-v2` roda numa RTX 30, ~2,5x mais lenta).
- **Não serve em RTX 20/30:** a 310.9.16 oficial assinada pela NVIDIA, que só traz `sm_120` (RTX 50).

## Compilar do código-fonte

Para rodar o app sem instalar. O que ele precisa para rodar:

```sh
sudo pacman -S --needed qt6-base qt6-svg layer-shell-qt pipewire wireplumber wayland vulkan-icd-loader \
    nvidia-utils xdg-desktop-portal-kde wine   # Arch
```

```sh
sudo dnf install qt6-qtbase qt6-qtsvg layer-shell-qt pipewire wireplumber vulkan-loader xdg-desktop-portal-kde unzip wine
```

O que ele precisa para compilar:

```sh
sudo pacman -S --needed git base-devel cmake vulkan-headers mingw-w64-gcc shaderc qt6-tools   # Arch
```

```sh
sudo dnf install git cmake gcc gcc-c++ libstdc++-static qt6-qtbase-devel qt6-qtsvg-devel qt6-qttools-devel layer-shell-qt-devel \
    pipewire-devel wayland-devel vulkan-headers vulkan-loader-devel glslc mingw64-gcc mingw64-winpthreads-static
```

Depois, na pasta do repositório:

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build          # testes
build/dlss5-liveflow            # roda direto do build
```

- O `wine` pode ficar de fora se você tiver um Proton do Steam.
- `nvidia-utils` traz o driver Vulkan, o `nvidia-smi` e o runtime NGX para Wine. No Fedora, eles vêm com [o driver](#fedora).
- `mingw-w64-gcc` (`mingw64-gcc` no Fedora) compila o processo que roda a rede dentro do Wine.
- A primeira configuração precisa de internet: o CMake baixa o SDK NGX da NVIDIA para o DLSS FG.
  `-DLF_DLSS_FG=OFF` compila sem ele.

## Licença

O código deste projeto é [MIT](LICENSE). O que vem de terceiros mantém a própria licença:

| Parte | Licença |
|---|---|
| DLLs da NVIDIA, runtime do DLSS FG e biblioteca do SDK NGX | Termos da NVIDIA |
| [SDK do ANR](https://github.com/apex-compute/ANR), baixado e não incluído | Sem licença publicada pelos autores |
| [`third_party/dlssg-open`](third_party/dlssg-open) | [MIT](third_party/dlssg-open/LICENSE) |
| [`third_party/fidelityfx`](third_party/fidelityfx) (AMD) | [MIT](third_party/fidelityfx/LICENSE.txt) |
| [Protocolo de captura do KWin](third_party/zkde-screencast-unstable-v1.xml) (KDE) | LGPL 2.1 ou posterior |
| [Saira](assets/fonts/OFL.txt), a fonte da interface | SIL OFL 1.1 |
| A imagem de teste, um quadro de Charge, (CC) Blender Foundation, studio.blender.org | [CC BY 4.0](assets/setup/CREDITS.md) |

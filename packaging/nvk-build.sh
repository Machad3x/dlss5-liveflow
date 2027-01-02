#!/usr/bin/env bash
# Builds Mesa's NVK driver with mesa-nvk-dlss5.patch, into a folder of its own; the system's Mesa is not touched and
# nothing here needs root. The app runs this (src/NvkDriver.cpp), and it also works by hand:
#   packaging/nvk-build.sh packaging/mesa-nvk-dlss5.patch <work folder, deleted> <destination folder>
#   packaging/nvk-build.sh --check     only says what is missing to build it
# Lines starting with "::" are for the app: "::step <name>", and "::missing <command that installs what is missing>".
set -euo pipefail
export LC_ALL=C.UTF-8

version=26.3.3
sha512=cdf57f90f9bec7e9d6480cbce6f449652916c48ff5279cea79ebda1c0e373f5e83044c73fe54555ef36e4a5bfa37ba8864b91726e10d3005a30003c7b6b7760d
url=https://archive.mesa3d.org/mesa-$version.tar.xz

[ "${1:-}" = --check ] || patch=$(realpath "$1") work=$(realpath -m "$2") dest=$(realpath -m "$3")

echo "::step check"
missing=() arch=() fedora=()
need() { missing+=("$1"); arch+=("$2"); fedora+=("$3"); } # what, Arch's package, Fedora's
while read -r cmd a f; do
    command -v "$cmd" >/dev/null || need "$cmd" "$a" "$f"
done <<'TOOLS'
curl curl curl
patch patch patch
tar tar tar
xz xz xz
cc gcc gcc
c++ gcc gcc-c++
clang clang clang
llvm-config llvm llvm-devel
pkg-config pkgconf pkgconf-pkg-config
meson meson meson
ninja ninja ninja-build
flex flex flex
bison bison bison
python3 python python3
rustc rust rust
bindgen rust-bindgen bindgen-cli
cbindgen cbindgen cbindgen
glslangValidator glslang glslang
wayland-scanner wayland wayland-devel
TOOLS
while read -r m a f; do
    python3 -c "import $m" 2>/dev/null || need "python3 $m" "$a" "$f"
done <<'MODULES'
mako python-mako python3-mako
yaml python-yaml python3-pyyaml
packaging python-packaging python3-packaging
MODULES
if command -v pkg-config >/dev/null; then
    while read -r m a f; do
        pkg-config --exists "$m" || need "$m" "$a" "$f"
    done <<'LIBRARIES'
libdrm libdrm libdrm-devel
libzstd zstd libzstd-devel
libelf libelf elfutils-libelf-devel
expat expat expat-devel
zlib zlib zlib-ng-compat-devel
SPIRV-Tools spirv-tools spirv-tools-devel
LLVMSPIRVLib spirv-llvm-translator spirv-llvm-translator-devel
wayland-client wayland wayland-devel
wayland-protocols wayland-protocols wayland-protocols-devel
x11 libx11 libX11-devel
x11-xcb libx11 libX11-devel
xcb libxcb libxcb-devel
xrandr libxrandr libXrandr-devel
xshmfence libxshmfence libxshmfence-devel
xcb-keysyms xcb-util-keysyms xcb-util-keysyms-devel
LIBRARIES
    pkg-config --exists mesa-libclc || pkg-config --exists libclc || need libclc libclc '"pkgconfig(libclc)"' # Fedora names the package after an LLVM version
    # Arch has clang's headers in clang itself
    [ -e "$(llvm-config --includedir 2>/dev/null)/clang/Basic/Version.h" ] || need "clang headers" clang clang-devel
fi
list() { printf '%s\n' "$@" | sort -u | paste -sd' '; }
if [ ${#missing[@]} -gt 0 ]; then
    echo "Missing to build Mesa:"; printf '  %s\n' "${missing[@]}"
    echo "::needs $(printf '%s, ' "${missing[@]}" | sed 's/, $//')"
    ids=$(. /etc/os-release 2>/dev/null; echo " ${ID:-} ${ID_LIKE:-} ")
    case "$ids" in
        *" arch "*) echo "::missing sudo pacman -S --needed $(list "${arch[@]}")" ;;
        *" fedora "*) echo "::missing sudo dnf install $(list "${fedora[@]}")" ;;
        *" debian "* | *" ubuntu "*) echo "::missing sudo apt build-dep mesa" ;;
        *) echo "::missing" ;;
    esac
    exit 3
fi
[ "${1:-}" != --check ] || exit 0

echo "::step download"
rm -rf "$work"; mkdir -p "$work"; cd "$work"
trap 'cd /; rm -rf "$work"' EXIT # more than 1 GB, also when it fails or is cancelled
echo "$url"
curl -fL --retry 3 --proto '=https' --progress-bar -o mesa.tar.xz "$url"
echo "$sha512  mesa.tar.xz" | sha512sum -c -
tar xf mesa.tar.xz
cd "mesa-$version"
patch -p1 < "$patch"

echo "::step configure"
meson setup build --prefix="$dest" --libdir=lib -Dbuildtype=release -Dvulkan-drivers=nouveau -Dvulkan-layers= \
    -Dgallium-drivers= -Dplatforms=wayland,x11 -Dopengl=false -Dglx=disabled -Degl=disabled -Dgbm=disabled \
    -Dgles1=disabled -Dgles2=disabled -Dllvm=enabled -Dzstd=enabled || { tail -n 40 build/meson-logs/meson-log.txt; exit 1; }

echo "::step compile"
nice -n 10 ninja -C build

echo "::step install"
rm -rf "$dest"
meson install -C build --no-rebuild

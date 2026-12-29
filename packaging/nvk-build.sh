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
missing=() packages=()
need() { missing+=("$1"); packages+=("$2"); } # what, Arch's package
tool() { command -v "$1" >/dev/null || need "$1" "$2"; }
tool curl curl; tool patch patch; tool tar tar; tool xz xz
tool cc gcc; tool c++ gcc; tool clang clang; tool llvm-config llvm; tool pkg-config pkgconf
tool meson meson; tool ninja ninja; tool flex flex; tool bison bison; tool python3 python
tool rustc rust; tool bindgen rust-bindgen; tool cbindgen cbindgen; tool glslangValidator glslang; tool wayland-scanner wayland
for m in mako:python-mako yaml:python-yaml packaging:python-packaging; do
    python3 -c "import ${m%%:*}" 2>/dev/null || need "python3 ${m%%:*}" "${m#*:}"
done
if command -v pkg-config >/dev/null; then
    for m in libdrm:libdrm libzstd:zstd libelf:libelf expat:expat zlib:zlib SPIRV-Tools:spirv-tools \
             LLVMSPIRVLib:spirv-llvm-translator wayland-client:wayland wayland-protocols:wayland-protocols x11:libx11 \
             x11-xcb:libx11 xcb:libxcb xrandr:libxrandr xshmfence:libxshmfence xcb-keysyms:xcb-util-keysyms; do
        pkg-config --exists "${m%%:*}" || need "${m%%:*}" "${m#*:}"
    done
    pkg-config --exists mesa-libclc || pkg-config --exists libclc || need libclc libclc
fi
if [ ${#missing[@]} -gt 0 ]; then
    echo "Missing to build Mesa:"; printf '  %s\n' "${missing[@]}"
    echo "::needs $(printf '%s, ' "${missing[@]}" | sed 's/, $//')"
    ids=$(. /etc/os-release 2>/dev/null; echo " ${ID:-} ${ID_LIKE:-} ")
    case "$ids" in
        *" arch "*) echo "::missing sudo pacman -S --needed $(printf '%s\n' "${packages[@]}" | sort -u | paste -sd' ')" ;;
        *" fedora "*) echo "::missing sudo dnf builddep mesa" ;;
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

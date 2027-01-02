#!/usr/bin/env bash
# Fedora: installs what the app needs to compile, builds its package and installs it. Run it again after a git pull.
# It asks for the password (sudo) only to install packages; the build runs as you.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); repo=$(dirname "$here")
[ "$(id -u)" != 0 ] || { echo "Run it as your user, not as root."; exit 1; }
command -v dnf >/dev/null || { echo "This script is for Fedora. On Arch, use makepkg -si."; exit 1; }

sudo dnf install git-core rpm-build 'dnf-command(builddep)'
sudo dnf builddep "$here/dlss5-liveflow.spec"

if [ ! -e /usr/lib64/libnvidia-ml.so.1 ]; then
    echo "NVIDIA's libnvidia-ml.so.1 is not installed: DLSS FG will not work on RTX 20 and 30."
    echo "It comes with the driver's packages (RPM Fusion: xorg-x11-drv-nvidia-cuda). Install it and run this again."
fi

# version from git, so every commit makes a new package (else dnf keeps the one already installed)
version=0.1.0.r$(git -C "$repo" rev-list --count HEAD).g$(git -C "$repo" rev-parse --short HEAD)
out=$repo/build-fedora
cd "$repo"
rpmbuild -bb --build-in-place --define "lf_version $version" --define "_vpath_builddir build-fedora/cmake" \
    --define "_topdir $out/rpm" packaging/dlss5-liveflow.spec
sudo dnf install "$out/rpm/RPMS/x86_64/dlss5-liveflow-$version-"*.rpm

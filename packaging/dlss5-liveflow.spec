# Fedora package of this repository (personal use). packaging/fedora-install.sh builds and installs it.
%global debug_package %{nil}
# NVIDIA's static library and the network's loader are built as on Arch: without LTO
%global _lto_cflags %{nil}
# dlssg-open answers to NVML's name for the app alone, and names the driver's own by its full path: neither is for RPM
%global __provides_exclude_from ^%{_prefix}/lib/%{name}/.*$
%global __requires_exclude ^(/.*)?libnvidia-ml\\.so.*$

Name:           dlss5-liveflow
Version:        %{?lf_version}%{!?lf_version:0.1.0}
Release:        1%{?dist}
Summary:        NVIDIA's DLSS 5 network live over a window or the whole screen
# the app; NVIDIA's NGX library linked into it for DLSS FG
License:        MIT AND LicenseRef-NVIDIA-RTX-SDK
URL:            https://github.com/Machad3x/dlss5-liveflow
ExclusiveArch:  x86_64

BuildRequires:  git-core cmake gcc gcc-c++ libstdc++-static
BuildRequires:  cmake(Qt6Widgets) >= 6.8
BuildRequires:  cmake(Qt6Svg) cmake(Qt6LinguistTools) cmake(LayerShellQt)
BuildRequires:  pkgconfig(libpipewire-0.3) pkgconfig(wayland-client) pkgconfig(vulkan)
BuildRequires:  vulkan-headers glslc mingw64-gcc mingw64-winpthreads-static

Requires:       qt6-qtsvg%{?_isa} layer-shell-qt%{?_isa}
Requires:       pipewire wireplumber xdg-desktop-portal-kde unzip
# a Proton from Steam serves as well
Recommends:     wine

%description
Applies the DLSS 5 network live over a window or the whole screen, on KDE Plasma (Wayland), through Wine, a Proton or a
Linux process of its own. The NVIDIA driver is not in Fedora: RPM Fusion
and negativo17 have it.

%build
cmake -S . -B %{_vpath_builddir} -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=%{_prefix}
cmake --build %{_vpath_builddir} %{?_smp_mflags}

%install
DESTDIR=%{buildroot} cmake --install %{_vpath_builddir}
for ngx in %{_vpath_builddir}/_deps/nvidia-ngx-*/LICENSE.txt; do # absent in a build without DLSS FG
    [ ! -f "$ngx" ] || install -Dm644 "$ngx" %{buildroot}%{_licensedir}/%{name}/NVIDIA-RTX-SDK.txt
done
install -Dm644 LICENSE %{buildroot}%{_licensedir}/%{name}/LICENSE

%files
%{_licensedir}/%{name}/
%{_bindir}/%{name}
%{_prefix}/lib/%{name}/
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/scalable/apps/%{name}.svg

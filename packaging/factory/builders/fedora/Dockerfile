FROM fedora:latest

ENV LANG=C.UTF-8

RUN dnf -y upgrade --refresh \
    && dnf -y install \
        cmake gcc-c++ extra-cmake-modules kwin-devel \
        qt6-qtbase-devel qt6-qttools-devel qt6-qtdeclarative-devel \
        kf6-kconfig-devel kf6-kcoreaddons-devel kf6-kwindowsystem-devel \
        libevdev-devel libxkbcommon-devel wayland-devel \
        pkgconf-pkg-config libepoxy-devel libdrm-devel libpciaccess-devel \
        qt6-linguist gettext rpm-build \
    && dnf clean all

WORKDIR /work

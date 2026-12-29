FROM opensuse/tumbleweed:latest

ENV LANG=C.UTF-8

RUN zypper --non-interactive refresh \
    && zypper --non-interactive dup \
    && zypper --non-interactive install --no-recommends \
        cmake gcc-c++ extra-cmake-modules kwin6-devel \
        qt6-base-devel qt6-tools-devel qt6-linguist-devel \
        qt6-declarative-devel kf6-kconfig-devel \
        kf6-kcoreaddons-devel kf6-kwindowsystem-devel \
        libevdev-devel libxkbcommon-devel wayland-devel \
        libdrm-devel libepoxy-devel libpciaccess-devel \
        gettext-tools pkgconf-pkg-config rpm-build

WORKDIR /work

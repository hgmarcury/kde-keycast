FROM ubuntu:26.04

ENV DEBIAN_FRONTEND=noninteractive
ENV LANG=C.UTF-8

RUN apt-get update \
    && apt-get upgrade -y \
    && apt-get install -y --no-install-recommends \
        build-essential \
        ca-certificates \
        cmake \
        debhelper \
        devscripts \
        extra-cmake-modules \
        fakeroot \
        gettext \
        kwin-dev \
        libdrm-dev \
        libevdev-dev \
        libwayland-dev \
        libxkbcommon-dev \
        pkgconf \
        qt6-base-dev \
        qt6-declarative-dev \
        qt6-tools-dev \
        qt6-tools-dev-tools

RUN groupmod --new-name builder ubuntu \
    && usermod --login builder --move-home --home /home/builder --gid builder ubuntu \
    && mkdir -p /work \
    && chown builder:builder /work

WORKDIR /work
USER builder

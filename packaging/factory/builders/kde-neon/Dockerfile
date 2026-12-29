FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
ENV LANG=C.UTF-8

RUN apt-get update \
    && apt-get install -y --no-install-recommends ca-certificates wget gnupg \
    && install -d -m 0755 /etc/apt/keyrings \
    && wget -qO- https://archive.neon.kde.org/public.key | gpg --dearmor -o /etc/apt/keyrings/neon-archive-keyring.gpg \
    && chmod 0644 /etc/apt/keyrings/neon-archive-keyring.gpg \
    && echo "deb [signed-by=/etc/apt/keyrings/neon-archive-keyring.gpg] https://archive.neon.kde.org/user noble main" > /etc/apt/sources.list.d/neon.list \
    && apt-get update \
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

RUN useradd --create-home --uid 1000 --shell /bin/bash builder \
    && mkdir -p /work \
    && chown builder:builder /work

WORKDIR /work
USER builder

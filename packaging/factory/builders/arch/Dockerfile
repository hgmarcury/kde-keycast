FROM archlinux:latest

ENV LANG=C.UTF-8

RUN pacman -Syu --noconfirm \
    && pacman -S --needed --noconfirm base-devel sudo \
    && useradd --create-home --uid 1000 --shell /bin/bash builder \
    && printf 'builder ALL=(ALL:ALL) NOPASSWD: /usr/bin/pacman\n' \
        > /etc/sudoers.d/builder \
    && chmod 0440 /etc/sudoers.d/builder \
    && visudo -cf /etc/sudoers.d/builder

RUN mkdir -p /work && chown builder:builder /work

WORKDIR /work
USER builder

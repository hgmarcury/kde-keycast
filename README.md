<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="resources/icons/keycast-light.svg">
    <source media="(prefers-color-scheme: light)" srcset="resources/icons/keycast-dark.svg">
    <img src="resources/icons/keycast-dark.svg" width="180" alt="KDE KeyCast">
  </picture>
</p>

<h1 align="center">KDE KeyCast</h1>

<p align="center">
  Visual keyboard and mouse indicator for Linux/KDE, designed especially for presentations, tutorials, and screencasts.
</p>

<p align="center">
  <a href="https://github.com/hgmarcury/kde-keycast/releases/latest">
    <strong>Download KDE KeyCast – Latest Release</strong>
  </a>
</p>

<p align="center">
  <a href="https://hgmarcury.github.io/kde-keycast-site/">
    Official Website
  </a>
</p>

<p align="center">
  <img src="resources/screenshots/kde-keycast-demo.gif" alt="KDE KeyCast demonstration" width="800">
</p>

<p align="center">
  <img src="resources/screenshots/kde-keycast.png" alt="KDE KeyCast screenshot" width="800">
</p>

KDE KeyCast displays pressed keys, key combinations, and mouse activity visually. It uses XKB to interpret keyboard input according to the active keyboard layout and a native KWin effect to receive keyboard and mouse events.

## Features

- Captures keyboard and mouse events through the native KWin input backend.
- Uses XKB to resolve keys according to the active system keyboard layout.
- Displays characters produced by `Shift`.
- Displays combinations involving `Ctrl`, `Alt`, `AltGr`, `Meta`, and `Shift` when appropriate.
- Represents special keys using appropriate names or symbols.
- Detects mouse buttons and wheel scrolling.
- Supports modifier combinations with mouse buttons and the mouse wheel, including scroll direction and repetition counts.
- Automatically detects the system language, with Spanish translation and English fallback.
- Includes a compact mode for displaying only relevant key combinations.
- Provides KDE/Plasma integration through a system tray icon.
- Includes a native KWin cursor effect with configurable visual feedback.

## Project status

KDE KeyCast is actively developed and distributed through GitHub.

The project is distributed through native packages for Debian/Ubuntu, Fedora, and openSUSE. Arch Linux users can build a native package using the provided PKGBUILD.

Release information and available package artifacts are published through [GitHub Releases](https://github.com/hgmarcury/kde-keycast/releases).

## Architecture

KWin is the mandatory native input event source for KDE KeyCast.

The architecture consists of two main components:

- **KWin effect:** receives keyboard and mouse events through KWin's native input event observation API and sends them to the application over session D-Bus.
- **KDE KeyCast application:** listens for those events and handles keyboard interpretation, mouse activity, and on-screen visualization.

The KWin effect is required for input capture. The visual cursor and click effect is optional and can be enabled or disabled from the application's **Show mouse** setting. Disabling visual rendering does not disable input event capture.

KDE KeyCast does not read `/dev/input` devices directly and does not require membership in the `input` group or a dedicated input-device permission configuration.

## Dependencies

### Build dependencies

KDE KeyCast requires:

- CMake
- A C/C++ compiler with C++17 support (the KWin effect uses C++20)
- Extra CMake Modules (ECM)
- pkg-config or pkgconf
- Qt 6: Widgets, DBus, Core, QML, and LinguistTools
- KWin development files
- libxkbcommon
- Wayland client development files
- libevdev development files

KWin is mandatory because its native effect provides the application's input event source.

### Runtime dependencies

The runtime environment must provide:

- KDE Plasma with KWin
- Qt 6
- KWin and its effect infrastructure
- libxkbcommon
- Wayland
- libevdev
- KDE configuration and D-Bus utilities used by the integration scripts

Native packages declare their required runtime dependencies and install the KWin integration automatically.

## Building

The project uses CMake.

Clone the repository:

```bash
git clone https://github.com/hgmarcury/kde-keycast.git
cd kde-keycast
```

Configure and build:

```bash
cmake -S . -B build
cmake --build build -j$(nproc)
```

The build includes both the KDE KeyCast application and the mandatory KWin cursor effect plugin.

### Debian / Ubuntu / Kubuntu

Install the required development dependencies:

```bash
sudo apt update
sudo apt install \
    build-essential \
    cmake \
    extra-cmake-modules \
    pkgconf \
    qt6-base-dev \
    qt6-tools-dev \
    qt6-tools-dev-tools \
    qt6-declarative-dev \
    gettext \
    kwin-dev \
    libxkbcommon-dev \
    libwayland-dev \
    libevdev-dev
```

Then configure and build:

```bash
cmake -S . -B build
cmake --build build -j$(nproc)
```

A KDE Plasma development environment providing the KWin CMake package and headers is required.

### Fedora

KDE KeyCast has been tested successfully on Fedora KDE Plasma (Wayland).

Install the build dependencies:

```bash
sudo dnf install \
    gcc \
    gcc-c++ \
    cmake \
    extra-cmake-modules \
    pkgconf-pkg-config \
    qt6-qtbase-devel \
    qt6-qttools-devel \
    qt6-qtdeclarative-devel \
    kwin-devel \
    kf6-kconfig-devel \
    kf6-kcoreaddons-devel \
    kf6-kwindowsystem-devel \
    libxkbcommon-devel \
    wayland-devel \
    libevdev-devel
```

Then clone and build:

```bash
git clone https://github.com/hgmarcury/kde-keycast.git
cd kde-keycast
cmake -S . -B build
cmake --build build -j$(nproc)
```

Package names and development dependencies may vary between Fedora releases.

### Arch Linux and EndeavourOS

KDE KeyCast has been tested successfully on EndeavourOS KDE Plasma (Wayland).

Install the required packages:

```bash
sudo pacman -S \
    base-devel \
    cmake \
    extra-cmake-modules \
    pkgconf \
    qt6-base \
    qt6-tools \
    kwin \
    libxkbcommon \
    wayland \
    libevdev
```

Then clone and build:

```bash
git clone https://github.com/hgmarcury/kde-keycast.git
cd kde-keycast
cmake -S . -B build
cmake --build build -j$(nproc)
```

Arch Linux itself has not yet been tested on a clean installation. Package names and system configuration may vary between Arch-based distributions.

## Installing from CMake

After building, KDE KeyCast can be installed system-wide or into a user-selected prefix.

For a system-wide installation under `/usr/local`:

```bash
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build build -j$(nproc)
sudo cmake --install build
```

For a user-local installation:

```bash
cmake -S . -B build -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build -j$(nproc)
cmake --install build
```

The installation includes:

- KDE KeyCast application
- Native KWin cursor effect plugin
- KWin script
- Desktop entry and application icons
- Application metadata and translations
- KWin configuration and reconfiguration helpers
- Uninstallation helpers

When installation is performed outside a package staging environment, CMake requests KWin reconfiguration. Native distribution packages handle KWin integration during installation and updates.

The visual cursor effect can be enabled or disabled through the application's **Show mouse** setting. Input capture continues independently of that visual preference.

## Running

Launch KDE KeyCast from the application menu or a terminal:

```bash
kde-keycast
```

A running KDE Plasma session with KWin and the installed KDE KeyCast effect is required.

## Uninstalling

A CMake installation can be removed using the installed `uninstall-kde-keycast` script.

For an installation under `/usr/local`:

```bash
sudo /usr/local/bin/uninstall-kde-keycast
```

For a user-local installation:

```bash
~/.local/bin/uninstall-kde-keycast
```

The `uninstall-kde-keycast` script removes KDE KeyCast files and its KWin integration when present.

The dedicated `uninstall-kwin-kde-keycast` helper removes only the KWin integration.

User configuration is preserved. For native packages, use your distribution's package manager.

## KWin integration

KWin is a required part of KDE KeyCast's input architecture.

The application installation includes the native KWin effect and the KWin script. Native packages configure the integration automatically during installation and updates.

The KWin effect remains responsible for receiving keyboard and mouse events even when visual cursor rendering is disabled.

The visual mouse cursor effect is disabled by default and can be enabled or disabled using **Show mouse** in the KDE KeyCast context menu.

## Tested environments

KDE KeyCast has currently been tested successfully on:

- **KDE neon** — KDE Plasma on Wayland
- **Kubuntu 26.04.1 LTS** — KDE Plasma 6.6.6 on Wayland (DEB package)
- **openSUSE Tumbleweed** — KDE Plasma on Wayland (RPM package)
- **Fedora 45 KDE** — KDE Plasma on Wayland (RPM package)
- **EndeavourOS KDE** — KDE Plasma on Wayland (Arch package)

Additional distributions will be added as they are tested on clean installations.

## License

KDE KeyCast is distributed under the:

**GNU General Public License v3.0 or later (GPL-3.0-or-later)**

The full license text is available in:

```text
LICENSE
```

Third-party libraries and components retain their respective licenses.

See `THIRD-PARTY-NOTICES` for additional information.

## Copyright

Copyright © 2026 Marc G.

KDE KeyCast is not an official KDE project and is not affiliated with KDE e.V.

## Contributing

KDE KeyCast is an open-source project, and contributions from the community are welcome!

- **Report a bug:** [Open a bug report](https://github.com/hgmarcury/kde-keycast/issues/new/choose).
- **Suggest an improvement:** [Submit a feature request](https://github.com/hgmarcury/kde-keycast/issues/new/choose).
- **Ask questions and share ideas:** Join [GitHub Discussions](https://github.com/hgmarcury/kde-keycast/discussions).
- **Contribute code:** Read our [Contributing Guidelines](CONTRIBUTING.md).

For significant changes, opening a discussion or issue before implementation is recommended.

Every contribution, suggestion, and report is appreciated. Thank you for helping improve KDE KeyCast!

## Support the Project

If you find KDE KeyCast useful, you can support its continued development with a voluntary contribution on [Buy Me a Coffee](https://buymeacoffee.com/hgmarcury).

Your support is greatly appreciated and helps keep the project going. Thank you!

## Project

KDE KeyCast is developed as an independent project for Linux/KDE.

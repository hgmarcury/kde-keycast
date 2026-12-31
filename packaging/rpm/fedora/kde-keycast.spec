Name:           kde-keycast
Version:        1.5.0
%global commit 4e0552728bf1f1d8127693862282f698d2c7cb6b
Release:        1%{?dist}
Summary:        Keyboard and mouse visualizer for KDE Plasma
License:        GPL-3.0-or-later
URL:            https://github.com/hgmarcury/kde-keycast
Source0:        https://github.com/hgmarcury/kde-keycast/archive/%{commit}.tar.gz

BuildRequires:  cmake
BuildRequires:  gcc-c++
BuildRequires:  extra-cmake-modules
BuildRequires:  kwin-devel
BuildRequires:  qt6-qtbase-devel
BuildRequires:  qt6-qttools-devel
BuildRequires:  qt6-qtdeclarative-devel
BuildRequires:  kf6-kconfig-devel
BuildRequires:  kf6-kcoreaddons-devel
BuildRequires:  kf6-kwindowsystem-devel
BuildRequires:  libevdev-devel
BuildRequires:  libxkbcommon-devel
BuildRequires:  wayland-devel
BuildRequires:  pkgconf-pkg-config
BuildRequires:  libepoxy-devel
BuildRequires:  libdrm-devel
BuildRequires:  libpciaccess-devel
BuildRequires:  qt6-linguist
BuildRequires:  gettext

Requires:       kwin-wayland
Requires:       qt6-qttools
Requires:       kf6-kconfig
Requires:       util-linux
Requires:       sed
Requires:       coreutils
Requires:       glibc-common
Requires:       polkit

%description
KDE KeyCast displays keyboard and mouse input events on screen.
It includes native KWin integration for KDE Plasma on Wayland,
with a KWin script and a cursor-tracking effect.

%prep
%autosetup -n kde-keycast-%{commit}

%build
%cmake \
    -DCMAKE_INSTALL_PREFIX=%{_prefix} \
    -DKDE_INSTALL_USE_QT_SYS_PATHS=ON

%cmake_build

%install
%cmake_install

# The package manager owns installation and removal.
rm -f %{buildroot}%{_bindir}/uninstall-kde-keycast

%post
if [ "$1" -eq 1 ]; then
    /usr/bin/reconfigure-kde-keycast --enable || :
else
    /usr/bin/reconfigure-kde-keycast --enable-if-unset || :
fi

%files
%license LICENSE
%license THIRD-PARTY-NOTICES
%doc README.md
%doc CONTRIBUTING.md

%{_bindir}/kde-keycast
%{_bindir}/reconfigure-kde-keycast


%dir %{_datadir}/kwin/scripts/kde-keycast
%dir %{_datadir}/kwin/scripts/kde-keycast/contents
%dir %{_datadir}/kwin/scripts/kde-keycast/contents/locale
%dir %{_datadir}/kwin/scripts/kde-keycast/contents/locale/es
%dir %{_datadir}/kwin/scripts/kde-keycast/contents/locale/es/LC_MESSAGES
%dir %{_datadir}/kwin/scripts/kde-keycast/contents/ui

%{_datadir}/kwin/scripts/kde-keycast/metadata.json
%{_datadir}/kwin/scripts/kde-keycast/contents/ui/main.qml
%{_datadir}/kwin/scripts/kde-keycast/contents/locale/es/LC_MESSAGES/kde-keycast.po
%lang(es) %{_datadir}/kwin/scripts/kde-keycast/contents/locale/es/LC_MESSAGES/kde-keycast.mo

%{_libdir}/qt6/plugins/kwin/effects/plugins/kde-keycast-cursor.so
%{_libdir}/qt6/plugins/kwin/effects/plugins/kde-keycast-cursor.installed


%{_datadir}/applications/kde-keycast.desktop

%{_datadir}/icons/hicolor/scalable/apps/keycast-light.svg
%{_datadir}/icons/hicolor/scalable/apps/keycast-dark.svg

%{_libdir}/qt6/qml/org/kde/keycast/*
%{_datadir}/plasma/plasmoids/com.github.hgmarcury.kde-keycast/
%{_datadir}/icons/hicolor/scalable/apps/keycast-symbolic.svg

%{_datadir}/metainfo/com.github.hgmarcury.kde-keycast.metainfo.xml

%{_datadir}/kde-keycast/translations/kde-keycast_es.qm

%changelog
* Thu Dec 31 2026 Marc G. <hgmarcury@gmail.com> - 1.5.0-1
- Add Spotlight effect for keyboard shortcut combinations.
- Add spring animation and adaptive glow in light and dark modes.
- Add persistent Spotlight controls to the application menu and Plasma applet.

* Tue Dec 22 2026 Marc G. <hgmarcury@gmail.com> - 1.4.0-1
- Add native Plasma system tray applet and configuration controls.
- Improve QML module installation and packaging support.
- Improve installation and KWin reconfiguration handling.

* Fri Dec 11 2026 Marc G. <hgmarcury@gmail.com> - 1.3.0-1
- Replace ShowMeTheKey with the native KWin input backend.
- Remove AppImage support and obsolete input permission management.
- Require KWin development files to build the application.

* Fri Dec 04 2026 Marc G. <hgmarcury@gmail.com> - 1.2.0-2
- Rebuild cursor effect for KWin 6.8.4 on Fedora 45.
- Keep the KWin cursor effect mandatory during compilation.

* Fri Nov 27 2026 Marc G. <hgmarcury@gmail.com> - 1.1.0-1
- Initial Fedora RPM packaging

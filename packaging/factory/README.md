# KDE KeyCast Packaging Factory

The packaging factory builds native KDE KeyCast packages for five targets
from one versioned source archive. It preserves build runs, records
provenance and checksums, and can install and verify packages in dedicated
VirtualBox test machines.

The factory builds and tests packages. It does not publish GitHub releases.

## Build targets

| Target | Build environment | Output |
|---|---|---|
| KDE neon | Native KDE neon host | DEB |
| Kubuntu Resolute | Docker | DEB |
| Fedora | Docker | RPM |
| openSUSE Tumbleweed | Docker | RPM |
| EndeavourOS | Docker using Arch Linux | PKG |

The Arch builder uses Arch Linux as its package-building environment.
The resulting package is intended for Arch-based systems such as EndeavourOS.

## Requirements

### Build host

- Bash
- Git
- CMake project dependencies required by the native KDE neon build
- Docker Engine, running and accessible to the current user
- sha256sum, awk, date, find, sort and standard GNU utilities

The native KDE neon target uses the host's installed development environment.
The other four targets use the Dockerfiles under builders/.

Docker images are refreshed and upgraded when built. Builder image tags such
as latest therefore follow distribution repositories at build time and do
not guarantee bit-for-bit reproducibility across different dates.

### Virtual machine tests

The optional VM test stage additionally requires:

- VirtualBox and VBoxManage
- SSH access to four registered test VMs
- SSH aliases configured in ~/.ssh/config:
  keycast-kubuntu, keycast-fedora, keycast-opensuse,
  keycast-endeavouros
- The dedicated SSH key expected by test-vms.sh
- The root-owned /usr/local/sbin/kde-keycast-vm-install helper on each
  guest, with narrowly scoped passwordless sudo permission for that helper

VM preparation is a separate, one-time administrative task. The factory does
not install SSH, configure guest firewalls, create sudoers rules, or prepare
VirtualBox machines automatically.

The VM test script expects all four test VMs to be powered off before it
starts. It starts them headlessly and tests them sequentially. It will not
start another test VM until the current one is confirmed powered off. A
flock lock prevents concurrent instances of the test script.

## Building packages

Run the build plan first:

    packaging/factory/build-all.sh --plan

If the plan is valid, start the build:

    packaging/factory/build-all.sh --build

The script prints a run ID. Keep that ID: it identifies the exact build
outputs and is required for the VM test stage.

To choose a run ID explicitly:

    FACTORY_RUN_ID=YYYYMMDD-HHMMSS packaging/factory/build-all.sh --build

A run ID must not already exist. Existing runs are preserved and are never
overwritten by the factory.

## Build outputs and provenance

By default, output is stored under:

    ~/paquetes-kde-keycast/<version>/factory/runs/<run-id>/

Each target directory contains:

- Native package artifacts, including debug packages where produced
- SHA256SUMS, covering generated package artifacts
- BUILD-INFO, recording target, version, source commit, source archive
  name and checksum, builder identity, build date and artifact list

The same source archive is used for all five targets in a build run.
Verify checksums before distributing artifacts:

    cd ~/paquetes-kde-keycast/<version>/factory/runs/<run-id>/<target>
    sha256sum --check SHA256SUMS

Build reports identify Docker images by tag, not immutable image digest.
For stronger long-term reproducibility, record and retain image digests
alongside the build reports.

## Installing and testing packages in VMs

First validate the run and VM configuration:

    FACTORY_RUN_ID=YYYYMMDD-HHMMSS packaging/factory/test-vms.sh --plan

Then install and verify the packages:

    FACTORY_RUN_ID=YYYYMMDD-HHMMSS packaging/factory/test-vms.sh --run

The VM test stage covers Kubuntu, Fedora, openSUSE Tumbleweed and EndeavourOS.
KDE neon is built natively on the host and is not part of this four-VM cycle.

For each VM, the script:

1. Confirms all test VMs are powered off.
2. Starts the selected VM headlessly and waits for SSH.
3. Checks guest distribution identity and limited installer permission.
4. Transfers the selected package to the guest.
5. Invokes the root-owned helper, which checks the expected package SHA256
   before calling the distribution package manager.
6. Verifies that the package is installed.
7. Requests graceful shutdown and confirms the VM is powered off before
   proceeding to the next VM.

Logs are stored in the run's vm-tests/ directory. Repeated attempts use
separate attempt-NN directories; previous logs are retained.

### Package trust

The guest installer reads the target, version, package filename and SHA256
checksum from the transferred PACKAGE-MANIFEST. It validates the manifest and
package before invoking the distribution package manager. No version-specific
filenames or hashes need to be maintained in the installer.

The openSUSE helper uses zypper --allow-unsigned-rpm for the locally built,
unsigned RPM. This is scoped to the helper's local-package installation;
repository signature verification is not disabled globally.

A matching checksum verifies that the transferred file matches the expected
artifact. It does not replace review and trust of the package contents or
maintainer scripts, which run with administrative privileges.

## Release procedure

The factory does not create tags, push commits, upload assets or publish
GitHub Releases. Review source changes, build reports, checksums and VM test
logs first. Publishing remains an explicit, manual release decision.

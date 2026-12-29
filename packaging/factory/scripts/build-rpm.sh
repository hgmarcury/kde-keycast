#!/usr/bin/env bash
set -Eeuo pipefail

SCRIPT_PATH="$(readlink -f -- "${BASH_SOURCE[0]}")"

container_build() {
    : "${PROJECT_VERSION:?PROJECT_VERSION is required}"
    : "${BUILD_TARGET:?BUILD_TARGET is required}"

    for command in tar python3 rpmbuild find cp wc; do
        command -v "${command}" >/dev/null 2>&1 || {
            printf 'ERROR: Required container command not found: %s\n' "${command}" >&2
            exit 1
        }
    done

    [[ -f "${SOURCE_ARCHIVE}" && -d /output ]] || {
        printf 'ERROR: Source archive or output mount is missing.\n' >&2
        exit 1
    }

    local source_root="/work/source/kde-keycast-${PROJECT_VERSION}"
    local topdir="/work/rpmbuild"

    mkdir -p /work/source "${topdir}"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS}
    tar -xzf "${SOURCE_ARCHIVE}" -C /work/source

    [[ -f "${source_root}/CMakeLists.txt" ]] || {
        printf 'ERROR: Expected source tree not found: %s\n' "${source_root}" >&2
        exit 1
    }

    cp "${SOURCE_ARCHIVE}" "${topdir}/SOURCES/kde-keycast-local.tar.gz"

    case "${BUILD_TARGET}" in
        fedora)
            spec_source="/work/spec/kde-keycast.spec"
            ;;
        opensuse)
            spec_source="/work/spec/kde-keycast.spec"
            ;;
        *)
            printf 'ERROR: Unsupported RPM target: %s\n' "${BUILD_TARGET}" >&2
            exit 2
            ;;
    esac

    mkdir -p /work/spec
    cp "${ORIGINAL_SPEC}" "${spec_source}"

    python3 - "${spec_source}" "${PROJECT_VERSION}" "${BUILD_TARGET}" <<'PYTHON'
from pathlib import Path
import sys

path = Path(sys.argv[1])
version = sys.argv[2]
target = sys.argv[3]
content = path.read_text()

source_lines = [line for line in content.splitlines()
                if line.startswith("Source0:")]
if len(source_lines) != 1:
    raise SystemExit("ERROR: Expected exactly one Source0 entry in RPM spec.")

content = content.replace(
    source_lines[0],
    "Source0:        kde-keycast-local.tar.gz",
    1,
)

autosetup = "%autosetup -n kde-keycast-%{commit}"
replacement = f"%autosetup -n kde-keycast-{version}"
if target == "opensuse":
    replacement += " -p1"

if content.count(autosetup) != 1:
    raise SystemExit("ERROR: Could not identify the expected %autosetup line.")

content = content.replace(autosetup, replacement, 1)
path.write_text(content)
PYTHON

    cp "${spec_source}" "${topdir}/SPECS/kde-keycast.spec"

    printf 'Building %s RPM packages for KDE KeyCast %s...\n' \
        "${BUILD_TARGET}" "${PROJECT_VERSION}"

    rpmbuild -ba \
        --define "_topdir ${topdir}" \
        "${topdir}/SPECS/kde-keycast.spec"

    local package_count
    package_count="$(
        find "${topdir}/RPMS" "${topdir}/SRPMS" \
            -type f -name '*.rpm' | wc -l
    )"

    [[ "${package_count}" -gt 0 ]] || {
        printf 'ERROR: rpmbuild produced no RPM artifacts.\n' >&2
        exit 1
    }

    find "${topdir}/RPMS" "${topdir}/SRPMS" \
        -type f -name '*.rpm' -exec cp -t /output -- {} +

    printf 'Collected %s RPM artifact(s) in /output.\n' "${package_count}"
}

if [[ "${1:-}" == "--container" ]]; then
    container_build
    exit 0
fi

SCRIPT_DIR="$(cd -- "$(dirname -- "${SCRIPT_PATH}")" && pwd)"
FACTORY_DIR="$(cd -- "${SCRIPT_DIR}/.." && pwd)"
source "${FACTORY_DIR}/config.sh"

case "${1:-}" in
    fedora)
        BUILD_TARGET="fedora"
        DOCKERFILE="${FACTORY_DIR}/builders/fedora/Dockerfile"
        ;;
    opensuse)
        BUILD_TARGET="opensuse"
        DOCKERFILE="${FACTORY_DIR}/builders/opensuse/Dockerfile"
        ;;
    *)
        printf 'Usage: %s {fedora|opensuse}\n' "$0" >&2
        exit 2
        ;;
esac

SOURCE_DIR="${FACTORY_OUTPUT_ROOT}/sources"
ARCHIVE_ROOT="kde-keycast-${PROJECT_VERSION}"
SHORT_COMMIT="${PROJECT_COMMIT:0:8}"
ARCHIVE_NAME="${ARCHIVE_ROOT}-${SHORT_COMMIT}.tar.gz"
ARCHIVE_PATH="${SOURCE_DIR}/${ARCHIVE_NAME}"
CHECKSUM_PATH="${ARCHIVE_PATH}.sha256"
IMAGE_NAME="kde-keycast-${BUILD_TARGET}-builder:${PROJECT_VERSION}"
SPEC_PATH="${FACTORY_DIR}/../rpm/${BUILD_TARGET}/kde-keycast.spec"
RPM_OUTPUT_DIR="${FACTORY_RUN_DIR}/${BUILD_TARGET}"

for command in docker sha256sum readlink awk; do
    command -v "${command}" >/dev/null 2>&1 || {
        printf 'ERROR: Required host command not found: %s\n' "${command}" >&2
        exit 1
    }
done

[[ -f "${DOCKERFILE}" && -f "${SPEC_PATH}" ]] || {
    printf 'ERROR: Dockerfile or RPM spec not found.\n' >&2
    exit 1
}
[[ -f "${ARCHIVE_PATH}" && -f "${CHECKSUM_PATH}" ]] || {
    printf 'ERROR: Prepared source archive or checksum is missing. Run prepare-source.sh first.\n' >&2
    exit 1
}

(
    cd "${SOURCE_DIR}"
    sha256sum --check "$(basename -- "${CHECKSUM_PATH}")"
)

if [[ -e "${RPM_OUTPUT_DIR}" ]]; then
    printf 'ERROR: Output directory already exists; refusing to overwrite: %s\n' \
        "${RPM_OUTPUT_DIR}" >&2
    exit 1
fi

mkdir -p "${RPM_OUTPUT_DIR}"

printf 'Building RPM builder image: %s\n' "${IMAGE_NAME}"
docker build \
    --tag "${IMAGE_NAME}" \
    --file "${DOCKERFILE}" \
    "${FACTORY_DIR}"

printf '\nStarting isolated %s package build...\n' "${BUILD_TARGET}"
docker run --rm \
    --volume "${ARCHIVE_PATH}:/input/source.tar.gz:ro" \
    --volume "${SPEC_PATH}:/input/original.spec:ro" \
    --volume "${RPM_OUTPUT_DIR}:/output" \
    --volume "${SCRIPT_PATH}:/usr/local/bin/build-rpm.sh:ro" \
    --env "SOURCE_ARCHIVE=/input/source.tar.gz" \
    --env "ORIGINAL_SPEC=/input/original.spec" \
    --env "PROJECT_VERSION=${PROJECT_VERSION}" \
    --env "BUILD_TARGET=${BUILD_TARGET}" \
    "${IMAGE_NAME}" \
    /usr/bin/bash /usr/local/bin/build-rpm.sh --container

"${SCRIPT_DIR}/write-build-info.sh" \
    "${RPM_OUTPUT_DIR}" \
    "${BUILD_TARGET}" \
    "${PROJECT_VERSION}" \
    "${PROJECT_COMMIT}" \
    "${ARCHIVE_NAME}" \
    "$(awk '{print $1}' "${CHECKSUM_PATH}")" \
    "${IMAGE_NAME}"

printf '\nRPM build finished.\nArtifacts: %s\n' "${RPM_OUTPUT_DIR}"
printf 'Checksums: %s/SHA256SUMS\n' "${RPM_OUTPUT_DIR}"
printf 'Build info: %s/BUILD-INFO.txt\n' "${RPM_OUTPUT_DIR}"

#!/usr/bin/env bash
set -Eeuo pipefail

SCRIPT_PATH="$(readlink -f -- "${BASH_SOURCE[0]}")"

container_build() {
    : "${PROJECT_VERSION:?PROJECT_VERSION is required}"
    : "${BUILD_TARGET:?BUILD_TARGET is required}"
    : "${CHANGELOG_SUITE:?CHANGELOG_SUITE is required}"
    : "${EXPECTED_VERSION:?EXPECTED_VERSION is required}"
    : "${BUILD_WORK_ROOT:=/work}"
    : "${BUILD_OUTPUT_DIR:=/output}"

    for command in tar awk dpkg-parsechangelog dpkg-buildpackage find cp wc; do
        command -v "${command}" >/dev/null 2>&1 || {
            printf 'ERROR: Required build command not found: %s\n' "${command}" >&2
            exit 1
        }
    done

    local archive_root="kde-keycast-${PROJECT_VERSION}"
    local source_root="${BUILD_WORK_ROOT}/source/${archive_root}"

    [[ -f "${SOURCE_ARCHIVE}" && -d "${BUILD_OUTPUT_DIR}" ]] || {
        printf 'ERROR: Source archive or output directory is missing.\n' >&2
        exit 1
    }

    mkdir -p "${BUILD_WORK_ROOT}/source"
    tar -xzf "${SOURCE_ARCHIVE}" -C "${BUILD_WORK_ROOT}/source"

    [[ -f "${source_root}/debian/changelog" && -f "${source_root}/debian/control" ]] || {
        printf 'ERROR: Debian packaging files are missing from source archive.\n' >&2
        exit 1
    }

    cd "${source_root}"

    local changelog_tmp
    changelog_tmp="$(mktemp)"
    awk -v suite="${CHANGELOG_SUITE}" '
        /^kde-keycast \(/ {
            if (selected) exit
            selected = index($0, ") " suite ";") > 0
        }
        selected { print }
    ' debian/changelog > "${changelog_tmp}"

    [[ -s "${changelog_tmp}" ]] || {
        rm -f -- "${changelog_tmp}"
        printf 'ERROR: No changelog entry found for suite %s.\n' "${CHANGELOG_SUITE}" >&2
        exit 1
    }

    cp "${changelog_tmp}" debian/changelog
    rm -f -- "${changelog_tmp}"

    local actual_version
    actual_version="$(dpkg-parsechangelog -l debian/changelog -SVersion)"

    [[ "${actual_version}" == "${EXPECTED_VERSION}" ]] || {
        printf 'ERROR: Expected version %s, got %s.\n' \
            "${EXPECTED_VERSION}" "${actual_version}" >&2
        exit 1
    }

    printf 'Building %s package version %s...\n' "${BUILD_TARGET}" "${actual_version}"
    dpkg-buildpackage -us -uc -b -rfakeroot

    local package_count
    package_count="$(
        find "${BUILD_WORK_ROOT}" -maxdepth 2 -type f \
            \( -name '*.deb' -o -name '*.ddeb' \) | wc -l
    )"

    [[ "${package_count}" -gt 0 ]] || {
        printf 'ERROR: dpkg-buildpackage produced no package artifacts.\n' >&2
        exit 1
    }

    find "${BUILD_WORK_ROOT}" -maxdepth 2 -type f \
        \( -name '*.deb' -o -name '*.ddeb' \) \
        -exec cp -t "${BUILD_OUTPUT_DIR}" -- {} +

    printf 'Collected %s Debian package artifact(s) in %s.\n' \
        "${package_count}" "${BUILD_OUTPUT_DIR}"
}

if [[ "${1:-}" == "--container" ]]; then
    container_build
    exit 0
fi

SCRIPT_DIR="$(cd -- "$(dirname -- "${SCRIPT_PATH}")" && pwd)"
FACTORY_DIR="$(cd -- "${SCRIPT_DIR}/.." && pwd)"
source "${FACTORY_DIR}/config.sh"

NATIVE_BUILD=0

case "${1:-}" in
    kde-neon)
        BUILD_TARGET="kde-neon"
        CHANGELOG_SUITE="noble"
        EXPECTED_VERSION="${PROJECT_VERSION}-1+noble1"
        BUILD_INFO_IMAGE="KDE neon (native host)"
        NATIVE_BUILD=1
        ;;
    kubuntu-resolute)
        BUILD_TARGET="kubuntu-resolute"
        CHANGELOG_SUITE="resolute"
        EXPECTED_VERSION="${PROJECT_VERSION}-1+resolute1"
        DOCKERFILE="${FACTORY_DIR}/builders/kubuntu-resolute/Dockerfile"
        BUILD_INFO_IMAGE="kde-keycast-${BUILD_TARGET}-builder:${PROJECT_VERSION}"
        ;;
    *)
        printf 'Usage: %s {kde-neon|kubuntu-resolute}\n' "$0" >&2
        exit 2
        ;;
esac

SOURCE_DIR="${FACTORY_OUTPUT_ROOT}/sources"
ARCHIVE_ROOT="kde-keycast-${PROJECT_VERSION}"
SHORT_COMMIT="${PROJECT_COMMIT:0:8}"
ARCHIVE_NAME="${ARCHIVE_ROOT}-${SHORT_COMMIT}.tar.gz"
ARCHIVE_PATH="${SOURCE_DIR}/${ARCHIVE_NAME}"
CHECKSUM_PATH="${ARCHIVE_PATH}.sha256"
DEB_OUTPUT_DIR="${FACTORY_RUN_DIR}/${BUILD_TARGET}"

for command in sha256sum readlink awk; do
    command -v "${command}" >/dev/null 2>&1 || {
        printf 'ERROR: Required host command not found: %s\n' "${command}" >&2
        exit 1
    }
done

if [[ "${NATIVE_BUILD}" -eq 1 ]]; then
    for command in tar dpkg-parsechangelog dpkg-buildpackage find cp wc; do
        command -v "${command}" >/dev/null 2>&1 || {
            printf 'ERROR: KDE neon native build requires: %s\n' "${command}" >&2
            exit 1
        }
    done
else
    command -v docker >/dev/null 2>&1 || {
        printf 'ERROR: Required host command not found: docker\n' >&2
        exit 1
    }
    [[ -f "${DOCKERFILE}" ]] || {
        printf 'ERROR: Dockerfile not found: %s\n' "${DOCKERFILE}" >&2
        exit 1
    }
fi

[[ -f "${ARCHIVE_PATH}" && -f "${CHECKSUM_PATH}" ]] || {
    printf 'ERROR: Prepared source archive or checksum is missing. Run prepare-source.sh first.\n' >&2
    exit 1
}

(
    cd "${SOURCE_DIR}"
    sha256sum --check "$(basename -- "${CHECKSUM_PATH}")"
)

if [[ -e "${DEB_OUTPUT_DIR}" ]]; then
    printf 'ERROR: Output directory already exists; refusing to overwrite: %s\n' \
        "${DEB_OUTPUT_DIR}" >&2
    exit 1
fi

mkdir -p "${DEB_OUTPUT_DIR}"

if [[ "${NATIVE_BUILD}" -eq 1 ]]; then
    TEMP_BUILD_ROOT="$(mktemp -d "${TMPDIR:-/tmp}/kde-keycast-neon-build.XXXXXX")"
    trap 'rm -rf -- "${TEMP_BUILD_ROOT}"' EXIT
    mkdir -p "${TEMP_BUILD_ROOT}/work" "${DEB_OUTPUT_DIR}"

    printf 'Starting native KDE neon package build...\n'
    SOURCE_ARCHIVE="${ARCHIVE_PATH}" \
    PROJECT_VERSION="${PROJECT_VERSION}" \
    BUILD_TARGET="${BUILD_TARGET}" \
    CHANGELOG_SUITE="${CHANGELOG_SUITE}" \
    EXPECTED_VERSION="${EXPECTED_VERSION}" \
    BUILD_WORK_ROOT="${TEMP_BUILD_ROOT}/work" \
    BUILD_OUTPUT_DIR="${DEB_OUTPUT_DIR}" \
        container_build
else
    IMAGE_NAME="${BUILD_INFO_IMAGE}"
    printf 'Building Debian builder image: %s\n' "${IMAGE_NAME}"
    docker build \
        --tag "${IMAGE_NAME}" \
        --file "${DOCKERFILE}" \
        "${FACTORY_DIR}"

    printf '\nStarting isolated %s package build...\n' "${BUILD_TARGET}"
    docker run --rm \
        --volume "${ARCHIVE_PATH}:/input/source.tar.gz:ro" \
        --volume "${DEB_OUTPUT_DIR}:/output" \
        --volume "${SCRIPT_PATH}:/usr/local/bin/build-deb.sh:ro" \
        --env "SOURCE_ARCHIVE=/input/source.tar.gz" \
        --env "PROJECT_VERSION=${PROJECT_VERSION}" \
        --env "BUILD_TARGET=${BUILD_TARGET}" \
        --env "CHANGELOG_SUITE=${CHANGELOG_SUITE}" \
        --env "EXPECTED_VERSION=${EXPECTED_VERSION}" \
        "${IMAGE_NAME}" \
        /usr/bin/bash /usr/local/bin/build-deb.sh --container
fi

"${SCRIPT_DIR}/write-build-info.sh" \
    "${DEB_OUTPUT_DIR}" \
    "${BUILD_TARGET}" \
    "${PROJECT_VERSION}" \
    "${PROJECT_COMMIT}" \
    "${ARCHIVE_NAME}" \
    "$(awk '{print $1}' "${CHECKSUM_PATH}")" \
    "${BUILD_INFO_IMAGE}"

printf '\nDebian build finished.\nArtifacts: %s\n' "${DEB_OUTPUT_DIR}"
printf 'Checksums: %s/SHA256SUMS\n' "${DEB_OUTPUT_DIR}"
printf 'Build info: %s/BUILD-INFO.txt\n' "${DEB_OUTPUT_DIR}"

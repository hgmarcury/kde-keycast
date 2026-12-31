#!/usr/bin/env bash
set -Eeuo pipefail

SCRIPT_PATH="$(readlink -f -- "${BASH_SOURCE[0]}")"

container_build() {
    local archive_root="kde-keycast-${PROJECT_VERSION}"
    local source_root="/work/source/${archive_root}"
    local local_source="/work/local-source/kde-keycast"
    local build_dir="/work/build"

    for command in tar sed grep cp find makepkg wc mkdir; do
        command -v "${command}" >/dev/null 2>&1 || {
            printf 'ERROR: Required container command not found: %s\n' "${command}" >&2
            exit 1
        }
    done

    [[ -f "${SOURCE_ARCHIVE}" && -d /output ]] || {
        printf 'ERROR: Source archive or output mount is missing.\n' >&2
        exit 1
    }

    mkdir -p /work/source "${local_source}" "${build_dir}"
    tar -xzf "${SOURCE_ARCHIVE}" -C /work/source

    [[ -f "${source_root}/packaging/arch/PKGBUILD" ]] || {
        printf 'ERROR: PKGBUILD is missing from source archive.\n' >&2
        exit 1
    }
    [[ -f "${source_root}/packaging/arch/kde-keycast.install" ]] || {
        printf 'ERROR: Arch install script is missing from source archive.\n' >&2
        exit 1
    }

    cp -a "${source_root}/." "${local_source}/"
    tar -czf /work/kde-keycast-local.tar.gz -C /work/local-source kde-keycast

    cp "${source_root}/packaging/arch/PKGBUILD" "${build_dir}/PKGBUILD"
    cp "${source_root}/packaging/arch/kde-keycast.install" "${build_dir}/kde-keycast.install"

    [[ "$(grep -c '^source=' "${build_dir}/PKGBUILD")" -eq 1 ]] || {
        printf 'ERROR: Expected exactly one source declaration in PKGBUILD.\n' >&2
        exit 1
    }

    sed -i \
        's|^source=.*|source=("kde-keycast.tar.gz::file:///work/kde-keycast-local.tar.gz")|' \
        "${build_dir}/PKGBUILD"

    cd "${build_dir}"
    printf 'Refreshing Arch Linux before dependency resolution...\n'
    sudo pacman -Syu --noconfirm

    printf 'Building EndeavourOS/Arch package from verified local sources...\n'
    makepkg --syncdeps --noconfirm

    local package_count
    package_count="$(find . -maxdepth 1 -type f -name '*.pkg.tar.zst' | wc -l)"
    [[ "${package_count}" -gt 0 ]] || {
        printf 'ERROR: makepkg produced no package archives.\n' >&2
        exit 1
    }

    find . -maxdepth 1 -type f -name '*.pkg.tar.zst' -exec cp -t /output -- {} +
    printf 'Collected %s package archive(s) in /output.\n' "${package_count}"
}

if [[ "${1:-}" == "--container" ]]; then
    : "${PROJECT_VERSION:?PROJECT_VERSION is required in container mode}"
    container_build
    exit 0
fi

SCRIPT_DIR="$(cd -- "$(dirname -- "${SCRIPT_PATH}")" && pwd)"
FACTORY_DIR="$(cd -- "${SCRIPT_DIR}/.." && pwd)"
source "${FACTORY_DIR}/config.sh"

ARCH_DOCKERFILE="${FACTORY_DIR}/builders/arch/Dockerfile"
SOURCE_DIR="${FACTORY_OUTPUT_ROOT}/sources"
ARCHIVE_ROOT="kde-keycast-${PROJECT_VERSION}"
SHORT_COMMIT="${PROJECT_COMMIT:0:8}"
ARCHIVE_NAME="${ARCHIVE_ROOT}-${SHORT_COMMIT}.tar.gz"
ARCHIVE_PATH="${SOURCE_DIR}/${ARCHIVE_NAME}"
CHECKSUM_PATH="${ARCHIVE_PATH}.sha256"
IMAGE_NAME="kde-keycast-arch-builder:${PROJECT_VERSION}"
ARCH_OUTPUT_DIR="${FACTORY_RUN_DIR}/endeavouros"

for command in docker sha256sum readlink; do
    command -v "${command}" >/dev/null 2>&1 || {
        printf 'ERROR: Required host command not found: %s\n' "${command}" >&2
        exit 1
    }
done

[[ -f "${ARCH_DOCKERFILE}" ]] || {
    printf 'ERROR: Arch Dockerfile not found: %s\n' "${ARCH_DOCKERFILE}" >&2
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

if [[ -e "${ARCH_OUTPUT_DIR}" ]]; then
    if [[ ! -d "${ARCH_OUTPUT_DIR}" ]]; then
        printf 'ERROR: Output path exists but is not a directory: %s\n' "${ARCH_OUTPUT_DIR}" >&2
        exit 1
    fi

    if find "${ARCH_OUTPUT_DIR}" -mindepth 1 -maxdepth 1 -print -quit | grep -q .; then
        printf 'ERROR: Output directory is not empty; refusing to overwrite: %s\n' "${ARCH_OUTPUT_DIR}" >&2
        exit 1
    fi
else
    mkdir -p "${ARCH_OUTPUT_DIR}"
fi

printf 'Building Arch builder image: %s\n' "${IMAGE_NAME}"
docker build \
    --tag "${IMAGE_NAME}" \
    --file "${ARCH_DOCKERFILE}" \
    "${FACTORY_DIR}"

printf '\nStarting isolated Arch package build...\n'
docker run --rm \
    --volume "${ARCHIVE_PATH}:/input/source.tar.gz:ro" \
    --volume "${ARCH_OUTPUT_DIR}:/output" \
    --volume "${SCRIPT_PATH}:/usr/local/bin/build-arch.sh:ro" \
    --env "SOURCE_ARCHIVE=/input/source.tar.gz" \
    --env "PROJECT_VERSION=${PROJECT_VERSION}" \
    "${IMAGE_NAME}" \
    /usr/bin/bash /usr/local/bin/build-arch.sh --container

"${SCRIPT_DIR}/write-build-info.sh" \
    "${ARCH_OUTPUT_DIR}" \
    "endeavouros" \
    "${PROJECT_VERSION}" \
    "${PROJECT_COMMIT}" \
    "${ARCHIVE_NAME}" \
    "$(awk '{print $1}' "${CHECKSUM_PATH}")" \
    "${IMAGE_NAME}"

printf '\nArch build finished.\nArtifacts: %s\n' "${ARCH_OUTPUT_DIR}"
printf 'Checksums: %s/SHA256SUMS\n' "${ARCH_OUTPUT_DIR}"
printf 'Build info: %s/BUILD-INFO.txt\n' "${ARCH_OUTPUT_DIR}"

#!/usr/bin/env bash
set -Eeuo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
FACTORY_DIR="$(cd -- "${SCRIPT_DIR}/.." && pwd)"
source "${FACTORY_DIR}/config.sh"

for command in git tar gzip sha256sum awk grep mktemp mkdir mv rm; do
    command -v "${command}" >/dev/null 2>&1 || {
        printf 'ERROR: Required command not found: %s\n' "${command}" >&2
        exit 1
    }
done

if [[ -n "$(git -C "${PROJECT_ROOT}" status --porcelain --untracked-files=no)" ]]; then
    printf 'ERROR: Tracked files have pending changes.\n' >&2
    exit 1
fi

git -C "${PROJECT_ROOT}" cat-file -e "${PROJECT_COMMIT}^{commit}" || {
    printf 'ERROR: Source commit is unavailable.\n' >&2
    exit 1
}

SHORT_COMMIT="${PROJECT_COMMIT:0:8}"
ARCHIVE_ROOT="kde-keycast-${PROJECT_VERSION}"
ARCHIVE_NAME="${ARCHIVE_ROOT}-${SHORT_COMMIT}.tar.gz"
CHECKSUM_NAME="${ARCHIVE_NAME}.sha256"
SOURCE_DIR="${FACTORY_OUTPUT_ROOT}/sources"
ARCHIVE_PATH="${SOURCE_DIR}/${ARCHIVE_NAME}"
CHECKSUM_PATH="${SOURCE_DIR}/${CHECKSUM_NAME}"

if [[ -e "${ARCHIVE_PATH}" || -e "${CHECKSUM_PATH}" ]]; then
    printf 'ERROR: Archive or checksum already exists; refusing to overwrite.\n' >&2
    exit 1
fi

mkdir -p -- "${SOURCE_DIR}"
TEMP_DIR="$(mktemp -d "${SOURCE_DIR}/.prepare-${PROJECT_VERSION}-XXXXXX")"
trap 'rm -rf -- "${TEMP_DIR}"' EXIT

printf 'Preparing sources from commit %s...\n' "${PROJECT_COMMIT}"

git -C "${PROJECT_ROOT}" archive \
    --format=tar \
    --prefix="${ARCHIVE_ROOT}/" \
    "${PROJECT_COMMIT}" |
    gzip -n > "${TEMP_DIR}/${ARCHIVE_NAME}"

for required_path in \
    "${ARCHIVE_ROOT}/CMakeLists.txt" \
    "${ARCHIVE_ROOT}/debian/control" \
    "${ARCHIVE_ROOT}/packaging/arch/PKGBUILD" \
    "${ARCHIVE_ROOT}/packaging/rpm/fedora/kde-keycast.spec" \
    "${ARCHIVE_ROOT}/packaging/rpm/opensuse/kde-keycast.spec" \
    "${ARCHIVE_ROOT}/src/plasmoid/package/metadata.json"; do
    if ! tar -tzf "${TEMP_DIR}/${ARCHIVE_NAME}" | grep -Fx -- "${required_path}" >/dev/null; then
        printf 'ERROR: Missing archive entry: %s\n' "${required_path}" >&2
        exit 1
    fi
done

(
    cd -- "${TEMP_DIR}"
    sha256sum "${ARCHIVE_NAME}" > "${CHECKSUM_NAME}"
)

mv -- "${TEMP_DIR}/${ARCHIVE_NAME}" "${ARCHIVE_PATH}"
mv -- "${TEMP_DIR}/${CHECKSUM_NAME}" "${CHECKSUM_PATH}"

printf '\nSource archive prepared successfully.\n'
printf 'Archive:  %s\n' "${ARCHIVE_PATH}"
printf 'Checksum: %s\n' "${CHECKSUM_PATH}"
printf 'SHA256:   %s\n' "$(awk '{print $1}' "${CHECKSUM_PATH}")"

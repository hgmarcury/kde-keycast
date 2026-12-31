#!/usr/bin/env bash
set -Eeuo pipefail

if [[ "$#" -ne 7 ]]; then
    printf 'Usage: %s OUTPUT_DIR TARGET VERSION SOURCE_COMMIT SOURCE_ARCHIVE SOURCE_SHA256 BUILDER_IMAGE\n' "$0" >&2
    exit 2
fi

OUTPUT_DIR="$1"
TARGET="$2"
VERSION="$3"
SOURCE_COMMIT="$4"
SOURCE_ARCHIVE="$5"
SOURCE_SHA256="$6"
BUILDER_IMAGE="$7"

for field in TARGET VERSION; do
    value="${!field}"
    [[ -n "${value}" ]] || {
        printf 'ERROR: %s must not be empty.\n' "${field}" >&2
        exit 1
    }

    case "${value}" in
        *$'\t'*|*$'\n'*|*$'\r'*)
            printf 'ERROR: %s contains an invalid control character.\n' "${field}" >&2
            exit 1
            ;;
    esac
done

[[ "${VERSION}" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || {
    printf 'ERROR: VERSION must use MAJOR.MINOR.PATCH format.\n' >&2
    exit 1
}

for command in find sort sha256sum date; do
    command -v "${command}" >/dev/null 2>&1 || {
        printf 'ERROR: Required command not found: %s\n' "${command}" >&2
        exit 1
    }
done

[[ -d "${OUTPUT_DIR}" ]] || {
    printf 'ERROR: Output directory does not exist: %s\n' "${OUTPUT_DIR}" >&2
    exit 1
}

for file in SHA256SUMS BUILD-INFO.txt PACKAGE-MANIFEST; do
    if [[ -e "${OUTPUT_DIR}/${file}" ]]; then
        printf 'ERROR: Refusing to overwrite existing file: %s\n' "${OUTPUT_DIR}/${file}" >&2
        exit 1
    fi
done

mapfile -t PACKAGE_FILES < <(
    find "${OUTPUT_DIR}" -maxdepth 1 -type f \
        \( -name '*.pkg.tar.zst' -o -name '*.deb' -o -name '*.ddeb' -o -name '*.rpm' \) \
        -printf '%f\n' | sort
)

if [[ "${#PACKAGE_FILES[@]}" -eq 0 ]]; then
    printf 'ERROR: No supported package artifacts found in %s\n' "${OUTPUT_DIR}" >&2
    exit 1
fi

(
    cd -- "${OUTPUT_DIR}"
    sha256sum -- "${PACKAGE_FILES[@]}" > SHA256SUMS
)

{
    printf 'KDE KeyCast package build\n'
    printf '%s\n' '========================='
    printf 'Target:          %s\n' "${TARGET}"
    printf 'Version:         %s\n' "${VERSION}"
    printf 'Source commit:   %s\n' "${SOURCE_COMMIT}"
    printf 'Source archive:  %s\n' "${SOURCE_ARCHIVE}"
    printf 'Source SHA256:   %s\n' "${SOURCE_SHA256}"
    printf 'Builder image:   %s\n' "${BUILDER_IMAGE}"
    printf 'Build date:      %s\n' "$(date --iso-8601=seconds)"
    printf 'Package count:   %s\n' "${#PACKAGE_FILES[@]}"
    printf '\nArtifacts:\n'
    printf '  %s\n' "${PACKAGE_FILES[@]}"
} > "${OUTPUT_DIR}/BUILD-INFO.txt"

(
    cd -- "${OUTPUT_DIR}"
    sha256sum --check SHA256SUMS
)

{
    printf 'KDE-KEYCAST-MANIFEST\t1\n'
    printf 'target\t%s\n' "${TARGET}"
    printf 'version\t%s\n' "${VERSION}"

    for filename in "${PACKAGE_FILES[@]}"; do
        checksum="$(sha256sum -- "${OUTPUT_DIR}/${filename}")"
        checksum="${checksum%% *}"
        printf 'artifact\t%s\t%s\n' "${checksum}" "${filename}"
    done
} > "${OUTPUT_DIR}/PACKAGE-MANIFEST"

printf 'Build records and package manifest created successfully in %s\n' "${OUTPUT_DIR}"

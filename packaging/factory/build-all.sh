#!/usr/bin/env bash
set -Eeuo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
source "${SCRIPT_DIR}/config.sh"

usage() {
    cat <<'EOF'
KDE KeyCast package factory

Usage:
  build-all.sh [--plan | --build | --help]

Options:
  --plan    Check the environment and display the planned build targets.
  --build   Build packages for all supported distributions.
  --help    Display this help.

Builds run sequentially and stop on the first failure.
Previous runs and partial results are never overwritten or removed.
EOF
}

check_environment() {
    local missing=0

    for command in git awk date; do
        if ! command -v "${command}" >/dev/null 2>&1; then
            printf 'ERROR: Required command not found: %s\n' "${command}" >&2
            missing=1
        fi
    done

    if [[ ! -f "${PROJECT_ROOT}/CMakeLists.txt" ]]; then
        printf 'ERROR: CMakeLists.txt not found in project root.\n' >&2
        missing=1
    fi

    if ! git -C "${PROJECT_ROOT}" rev-parse --verify HEAD >/dev/null 2>&1; then
        printf 'ERROR: Git repository or HEAD commit is not valid.\n' >&2
        missing=1
    fi

    if [[ -n "$(git -C "${PROJECT_ROOT}" status --porcelain --untracked-files=no 2>/dev/null)" ]]; then
        printf 'ERROR: Tracked files have pending changes. Review them first.\n' >&2
        missing=1
    fi

    return "${missing}"
}

show_plan() {
    printf '\nKDE KeyCast package factory\n'
    printf '%s\n' '==========================='
    printf 'Project:    %s\n' "${PROJECT_ROOT}"
    printf 'Version:    %s\n' "${PROJECT_VERSION}"
    printf 'Commit:     %s\n' "${PROJECT_COMMIT}"
    printf 'Run ID:     %s\n' "${FACTORY_RUN_ID}"
    printf 'Output:     %s\n' "${FACTORY_RUN_DIR}"
    printf '\nPlanned targets:\n'

    local target
    for target in "${FACTORY_TARGETS[@]}"; do
        printf '  - %s\n' "${target}"
    done

    printf '\nPlanning mode only: no builds, downloads, cleanup or file changes.\n'
}

prepare_sources() {
    local source_dir="${FACTORY_OUTPUT_ROOT}/sources"
    local archive_name="kde-keycast-${PROJECT_VERSION}-${PROJECT_COMMIT:0:8}.tar.gz"
    local archive_path="${source_dir}/${archive_name}"
    local checksum_path="${archive_path}.sha256"

    if [[ -e "${archive_path}" || -e "${checksum_path}" ]]; then
        if [[ ! -f "${archive_path}" || ! -f "${checksum_path}" ]]; then
            printf 'ERROR: Incomplete source archive/checksum pair. Inspect manually:\n%s\n' \
                "${source_dir}" >&2
            return 1
        fi

        printf '\nVerifying existing source archive...\n'
        (
            cd "${source_dir}"
            sha256sum --check "$(basename -- "${checksum_path}")"
        )
    else
        printf '\nPreparing source archive...\n'
        "${SCRIPT_DIR}/scripts/prepare-source.sh"
    fi

    [[ -f "${archive_path}" && -f "${checksum_path}" ]] || {
        printf 'ERROR: Source archive preparation did not produce both files.\n' >&2
        return 1
    }
}

run_target() {
    local description="$1"
    shift

    printf '\n'
    printf '%s\n' '============================================================'
    printf 'Starting: %s\n' "${description}"
    printf 'Run ID:   %s\n' "${FACTORY_RUN_ID}"
    printf '%s\n' '============================================================'

    "$@"

    printf '\nCompleted: %s\n' "${description}"
}

build_all() {
    check_environment

    for file in \
        "${SCRIPT_DIR}/scripts/prepare-source.sh" \
        "${SCRIPT_DIR}/scripts/build-deb.sh" \
        "${SCRIPT_DIR}/scripts/build-rpm.sh" \
        "${SCRIPT_DIR}/scripts/build-arch.sh" \
        "${SCRIPT_DIR}/scripts/write-build-info.sh"; do
        [[ -x "${file}" ]] || {
            printf 'ERROR: Missing or non-executable factory script: %s\n' "${file}" >&2
            return 1
        }
    done

    for command in sha256sum; do
        command -v "${command}" >/dev/null 2>&1 || {
            printf 'ERROR: Required command not found: %s\n' "${command}" >&2
            return 1
        }
    done

    if command -v docker >/dev/null 2>&1; then
        :
    else
        printf 'ERROR: Docker is required for four of the five build targets.\n' >&2
        return 1
    fi

    if [[ -e "${FACTORY_RUN_DIR}" ]]; then
        printf 'ERROR: Run directory already exists; refusing to overwrite:\n%s\n' \
            "${FACTORY_RUN_DIR}" >&2
        return 1
    fi

    printf '\nKDE KeyCast package factory — BUILD MODE\n'
    printf 'Version: %s\nCommit:  %s\nRun ID:  %s\n' \
        "${PROJECT_VERSION}" "${PROJECT_COMMIT}" "${FACTORY_RUN_ID}"
    printf 'Output:  %s\n' "${FACTORY_RUN_DIR}"

    prepare_sources

    run_target "KDE neon (native)" \
        "${SCRIPT_DIR}/scripts/build-deb.sh" kde-neon

    run_target "Kubuntu Resolute (Docker)" \
        "${SCRIPT_DIR}/scripts/build-deb.sh" kubuntu-resolute

    run_target "Fedora 45 (Docker)" \
        "${SCRIPT_DIR}/scripts/build-rpm.sh" fedora

    run_target "openSUSE Tumbleweed (Docker)" \
        "${SCRIPT_DIR}/scripts/build-rpm.sh" opensuse

    run_target "EndeavourOS / Arch Linux (Docker)" \
        "${SCRIPT_DIR}/scripts/build-arch.sh"

    printf '\n'
    printf '%s\n' '============================================================'
    printf '%s\n' 'ALL PACKAGE BUILDS COMPLETED SUCCESSFULLY'
    printf '%s\n' '============================================================'
    printf 'Version: %s\nRun ID:  %s\n' "${PROJECT_VERSION}" "${FACTORY_RUN_ID}"
    printf '\nResults:\n'
    for target in kde-neon kubuntu-resolute fedora opensuse endeavouros; do
        printf '  %s\n' "${FACTORY_RUN_DIR}/${target}"
    done
}

main() {
    case "${1:---plan}" in
        --help|-h)
            usage
            ;;
        --plan)
            check_environment
            show_plan
            ;;
        --build)
            build_all
            ;;
        *)
            printf 'ERROR: Unknown option: %s\n\n' "$1" >&2
            usage >&2
            return 2
            ;;
    esac
}

main "$@"

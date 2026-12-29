#!/usr/bin/env bash

# KDE KeyCast package factory configuration.

FACTORY_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd -- "${FACTORY_DIR}/../.." && pwd)"

PROJECT_VERSION="$(
    awk '
        /^project\(/ { in_project = 1 }
        in_project && /^[[:space:]]*VERSION[[:space:]]+/ {
            print $2
            exit
        }
        in_project && /^\)/ { exit }
    ' "${PROJECT_ROOT}/CMakeLists.txt"
)"

if [[ -z "${PROJECT_VERSION}" ]]; then
    printf 'ERROR: Could not determine project version from CMakeLists.txt\n' >&2
    return 1 2>/dev/null || exit 1
fi

PROJECT_COMMIT="$(git -C "${PROJECT_ROOT}" rev-parse HEAD)"

PACKAGES_ROOT="${PACKAGES_ROOT:-${HOME}/paquetes-kde-keycast}"
FACTORY_OUTPUT_ROOT="${PACKAGES_ROOT}/${PROJECT_VERSION}/factory"
FACTORY_RUN_ID="${FACTORY_RUN_ID:-$(date '+%Y%m%d-%H%M%S')}"
export FACTORY_RUN_ID
FACTORY_RUN_DIR="${FACTORY_OUTPUT_ROOT}/runs/${FACTORY_RUN_ID}"

# Build targets, in execution order.
FACTORY_TARGETS=(
    kde-neon
    kubuntu-resolute
    fedora-45
    opensuse-tumbleweed
    endeavouros
)

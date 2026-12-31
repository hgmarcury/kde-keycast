#!/usr/bin/env bash
set -Eeuo pipefail

SCRIPT_PATH="$(readlink -f -- "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(cd -- "$(dirname -- "${SCRIPT_PATH}")" && pwd)"
FACTORY_DIR="$(cd -- "${SCRIPT_DIR}/.." && pwd)"
source "${SCRIPT_DIR}/config.sh"

MODE="${1:---help}"
LOCK_FILE="${TMPDIR:-/tmp}/kde-keycast-vm-tests.lock"
SSH_TIMEOUT=180
SHUTDOWN_TIMEOUT=180
CURRENT_VM=""
LOG_DIR="${FACTORY_RUN_DIR}/vm-tests"

usage() {
    cat <<'EOF'
Usage:
  FACTORY_RUN_ID=RUN_ID test-vms.sh --plan
  FACTORY_RUN_ID=RUN_ID test-vms.sh --run

Modes:
  --plan   Validate packages, VM registration, SSH aliases and VM states.
  --run    Install and verify packages sequentially in the four test VMs.

The run ID must identify an existing Factory build.
Only one test VM may run at any time.
EOF
}

case "${MODE}" in
    --plan|--run) ;;
    --help|-h) usage; exit 0 ;;
    *) usage >&2; exit 2 ;;
esac

for command in VBoxManage ssh scp flock sha256sum find sort readlink; do
    command -v "${command}" >/dev/null 2>&1 || {
        printf 'ERROR: Required command not found: %s\n' "${command}" >&2
        exit 1
    }
done

exec 9>"${LOCK_FILE}"
flock -n 9 || {
    printf 'ERROR: Another KDE KeyCast VM test process holds the lock.\n' >&2
    exit 1
}

# VM name, SSH alias, package directory, package pattern, verifier.
VM_NAMES=( "kubuntu" "fedora" "open Suse" "EndeavourOs" )
SSH_ALIASES=( "keycast-kubuntu" "keycast-fedora" "keycast-opensuse" "keycast-endeavouros" )
EXPECTED_PORTS=( "2221" "2223" "2224" "2222" )
EXPECTED_OS_IDS=( "ubuntu" "fedora" "opensuse-tumbleweed" "endeavouros" )
EXPECTED_VERSION_IDS=( "" "45" "" "" )
EXPECTED_CODENAMES=( "resolute" "" "" "" )
TARGET_DIRS=( "kubuntu-resolute" "fedora" "opensuse" "endeavouros" )
PACKAGE_PATTERNS=(
    'kde-keycast_*.deb'
    'kde-keycast-[0-9]*.x86_64.rpm'
    'kde-keycast-[0-9]*.x86_64.rpm'
    "kde-keycast-${PROJECT_VERSION}-*.pkg.tar.zst"
)
VERIFY_COMMANDS=(
    "dpkg-query -W -f='\${Status} \${Version}\n' kde-keycast | grep -q '^install ok installed '"
    "rpm -q kde-keycast"
    "rpm -q kde-keycast"
    "pacman -Q kde-keycast"
)
vm_state() {
    local info
    info="$(VBoxManage showvminfo "$1" --machinereadable 2>/dev/null)" || return 1
    sed -n 's/^VMState="\([^"]*\)"/\1/p' <<<"${info}"
}

assert_all_test_vms_off() {
    local i state
    for i in "${!VM_NAMES[@]}"; do
        state="$(vm_state "${VM_NAMES[$i]}")" || {
            printf 'ERROR: Cannot read state of VM: %s\n' "${VM_NAMES[$i]}" >&2
            return 1
        }
        if [[ "${state}" != "poweroff" ]]; then
            printf 'ERROR: VM %s is not powered off (state: %s).\n' \
                "${VM_NAMES[$i]}" "${state}" >&2
            return 1
        fi
    done
}

wait_for_ssh() {
    local alias="$1" elapsed=0
    printf 'Waiting for SSH on %s' "${alias}"
    while (( elapsed < SSH_TIMEOUT )); do
        if ssh -o BatchMode=yes -o ConnectTimeout=3 \
            -o StrictHostKeyChecking=yes "${alias}" true 2>/dev/null; then
            printf '\nSSH is ready.\n'
            return 0
        fi
        if [[ "$(vm_state "${CURRENT_VM}")" != "running" ]]; then
            printf '\nERROR: VM stopped before SSH became available.\n' >&2
            return 1
        fi
        printf '.'
        sleep 3
        elapsed=$((elapsed + 3))
    done
    printf '\nERROR: SSH timeout for %s.\n' "${alias}" >&2
    return 1
}

wait_for_poweroff() {
    local vm="$1" elapsed=0 state
    while (( elapsed < SHUTDOWN_TIMEOUT )); do
        if state="$(vm_state "${vm}")"; then
            if [[ "${state}" == "poweroff" ]]; then
                return 0
            fi
        else
            printf 'WARNING: Could not read VM state for %s; retrying.\n' \
                "${vm}" >&2
        fi
        sleep 3
        elapsed=$((elapsed + 3))
    done
    printf 'ERROR: VM %s did not power off within %s seconds.\n' \
        "${vm}" "${SHUTDOWN_TIMEOUT}" >&2
    return 1
}

stop_current_vm() {
    [[ -n "${CURRENT_VM}" ]] || return 0

    local state
    state="$(vm_state "${CURRENT_VM}")" || return 1
    if [[ "${state}" == "poweroff" ]]; then
        CURRENT_VM=""
        return 0
    fi

    printf 'Requesting ACPI shutdown: %s\n' "${CURRENT_VM}"
    VBoxManage controlvm "${CURRENT_VM}" acpipowerbutton || return 1
    wait_for_poweroff "${CURRENT_VM}" || return 1
    printf 'Confirmed poweroff: %s\n' "${CURRENT_VM}"
    CURRENT_VM=""
}

cleanup() {
    local status=$?
    if [[ -n "${CURRENT_VM}" ]]; then
        printf '\nCleanup: attempting graceful shutdown of %s.\n' "${CURRENT_VM}" >&2
        stop_current_vm || {
            printf 'CRITICAL: %s may still be running. No other VM will be started.\n' \
                "${CURRENT_VM}" >&2
            status=1
        }
    fi
    exit "${status}"
}

select_package() {
    local target="$1" pattern="$2"
    local directory="${FACTORY_RUN_DIR}/${target}"
    local manifest="${directory}/PACKAGE-MANIFEST"
    local -a matches=()
    local selected filename manifest_hash actual_hash

    [[ -d "${directory}" ]] || {
        printf 'ERROR: Missing build directory: %s\n' "${directory}" >&2
        return 1
    }
    [[ -f "${directory}/SHA256SUMS" ]] || {
        printf 'ERROR: Missing SHA256SUMS in %s\n' "${directory}" >&2
        return 1
    }
    [[ -f "${manifest}" ]] || {
        printf 'ERROR: Missing PACKAGE-MANIFEST in %s\n' "${directory}" >&2
        return 1
    }

    ( cd "${directory}" && sha256sum --check SHA256SUMS >&2 ) || {
        printf 'ERROR: Package checksum validation failed: %s\n' "${target}" >&2
        return 1
    }

    [[ "$(head -n 1 "${manifest}")" == $'KDE-KEYCAST-MANIFEST\t1' ]] || {
        printf 'ERROR: Unsupported or invalid package manifest: %s\n' "${manifest}" >&2
        return 1
    }

    mapfile -t matches < <(
        find "${directory}" -maxdepth 1 -type f -name "${pattern}" -printf '%p\n' | sort
    )

    if [[ "${#matches[@]}" -ne 1 ]]; then
        printf 'ERROR: Expected exactly one installable package for %s; found %s.\n' \
            "${target}" "${#matches[@]}" >&2
        printf 'Pattern: %s\n' "${pattern}" >&2
        return 1
    fi

    selected="${matches[0]}"
    filename="$(basename "${selected}")"

    manifest_hash="$(
        awk -F '\t' -v target="${target}" -v version="${PROJECT_VERSION}" -v filename="${filename}" '
            NR == 2 && ($1 != "target" || $2 != target) { invalid = 1 }
            NR == 3 && ($1 != "version" || $2 != version) { invalid = 1 }
            $1 == "artifact" && $3 == filename {
                count++
                hash = $2
            }
            END {
                if (NR < 3 || invalid || count != 1 ||
                    length(hash) != 64 || hash !~ /^[[:xdigit:]]+$/)
                    exit 1
                print hash
            }
        ' "${manifest}"
    )" || {
        printf 'ERROR: Manifest metadata or selected artifact is invalid: %s\n' "${filename}" >&2
        return 1
    }

    actual_hash="$(sha256sum -- "${selected}")"
    actual_hash="${actual_hash%% *}"

    [[ "${manifest_hash}" == "${actual_hash}" ]] || {
        printf 'ERROR: Manifest SHA256 mismatch for %s\n' "${filename}" >&2
        return 1
    }

    printf '%s\n' "${selected}"
}
preflight() {
    local i alias vm package
    printf 'KDE KeyCast VM test preflight\n'
    printf 'Version: %s\nRun ID: %s\n' "${PROJECT_VERSION}" "${FACTORY_RUN_ID}"
    printf 'Build directory: %s\n\n' "${FACTORY_RUN_DIR}"

    [[ -d "${FACTORY_RUN_DIR}" ]] || {
        printf 'ERROR: Factory run does not exist: %s\n' "${FACTORY_RUN_DIR}" >&2
        return 1
    }

    assert_all_test_vms_off || return 1

    for i in "${!VM_NAMES[@]}"; do
        vm="${VM_NAMES[$i]}"
        alias="${SSH_ALIASES[$i]}"
        package="$(select_package "${TARGET_DIRS[$i]}" "${PACKAGE_PATTERNS[$i]}")" || return 1

        VBoxManage showvminfo "${vm}" >/dev/null 2>&1 || {
            printf 'ERROR: VirtualBox VM is not registered: %s\n' "${vm}" >&2
            return 1
        }

        local ssh_config
        ssh_config="$(ssh -G "${alias}" 2>/dev/null)" || {
            printf 'ERROR: Cannot resolve SSH alias: %s\n' "${alias}" >&2
            return 1
        }

        for expected in \
            "user marc" \
            "hostname 127.0.0.1" \
            "port ${EXPECTED_PORTS[$i]}" \
            "identitiesonly yes" \
            "identityfile ~/.ssh/kde-keycast-vbox"; do
            grep -Fxq -- "${expected}" <<<"${ssh_config}" || {
                printf 'ERROR: SSH alias %s has unexpected configuration: %s\n' \
                    "${alias}" "${expected}" >&2
                return 1
            }
        done

        printf 'OK  %-14s VM=%-12s SSH=%-20s Package=%s\n' \
            "${TARGET_DIRS[$i]}" "${vm}" "${alias}" "$(basename "${package}")"
    done

    printf '\nAll packages, checksums, VM registrations and SSH aliases validated.\n'
    printf 'All four test VMs are powered off.\n'
}

run_one_vm() {
    local index="$1"
    local vm="${VM_NAMES[$index]}"
    local alias="${SSH_ALIASES[$index]}"
    local target="${TARGET_DIRS[$index]}"
    local package remote_package remote_manifest verify_command log_file
    local remote_os_info remote_os_id remote_version_id remote_codename

    package="$(select_package "${target}" "${PACKAGE_PATTERNS[$index]}")" || return 1
    remote_package="/tmp/kde-keycast-vm-package"
    remote_manifest="/tmp/kde-keycast-package-manifest"
    verify_command="${VERIFY_COMMANDS[$index]}"
    log_file="${LOG_DIR}/${target}.log"

    assert_all_test_vms_off || return 1

    printf '\n===== Starting %s =====\n' "${target}"
    {
        printf 'Target: %s\nVM: %s\nPackage: %s\n' \
            "${target}" "${vm}" "$(basename "${package}")"
        printf 'Factory run: %s\n\n' "${FACTORY_RUN_ID}"
    } | tee "${log_file}"

    CURRENT_VM="${vm}"
    VBoxManage startvm "${vm}" --type headless || return 1

    wait_for_ssh "${alias}" || return 1

    printf 'Checking remote distribution identity...\n'
    remote_os_info="$(ssh -o BatchMode=yes "${alias}" \
        '. /etc/os-release; printf "%s|%s|%s\n" "$ID" "${VERSION_ID:-}" "${VERSION_CODENAME:-${UBUNTU_CODENAME:-}}"')" || return 1
    IFS='|' read -r remote_os_id remote_version_id remote_codename <<< "${remote_os_info}"

    if [[ "${remote_os_id}" != "${EXPECTED_OS_IDS[$index]}" ]]; then
        printf 'ERROR: Expected OS ID %s but %s reports %s.\n' \
            "${EXPECTED_OS_IDS[$index]}" "${vm}" "${remote_os_id}" >&2
        return 1
    fi

    if [[ -n "${EXPECTED_VERSION_IDS[$index]}" && \
          "${remote_version_id}" != "${EXPECTED_VERSION_IDS[$index]}" ]]; then
        printf 'ERROR: Expected VERSION_ID %s but %s reports %s.\n' \
            "${EXPECTED_VERSION_IDS[$index]}" "${vm}" "${remote_version_id}" >&2
        return 1
    fi

    if [[ -n "${EXPECTED_CODENAMES[$index]}" && \
          "${remote_codename}" != "${EXPECTED_CODENAMES[$index]}" ]]; then
        printf 'ERROR: Expected codename %s but %s reports %s.\n' \
            "${EXPECTED_CODENAMES[$index]}" "${vm}" "${remote_codename}" >&2
        return 1
    fi

    printf 'OS identity verified: ID=%s VERSION_ID=%s CODENAME=%s\n' \
        "${remote_os_id}" "${remote_version_id:-unknown}" "${remote_codename:-unknown}" \
        | tee -a "${log_file}"

    printf 'Checking authorized installer...\n'
    ssh -o BatchMode=yes "${alias}" \
        'test -x /usr/local/sbin/kde-keycast-vm-install && sudo -n -l /usr/local/sbin/kde-keycast-vm-install' \
        2>&1 | tee -a "${log_file}" || {
            printf 'ERROR: Limited installer permission is not configured on %s.\n' "${vm}" >&2
            return 1
        }

    printf 'Transferring %s...\n' "$(basename "${package}")"
    ssh -o BatchMode=yes "${alias}" "cat > '${remote_package}'" < "${package}" || return 1
    ssh -o BatchMode=yes "${alias}" "cat > '${remote_manifest}'" < "${FACTORY_RUN_DIR}/${target}/PACKAGE-MANIFEST" || return 1

    printf 'Installing package with the verified helper...\n'
    ssh -o BatchMode=yes "${alias}" \
        'sudo -n /usr/local/sbin/kde-keycast-vm-install' 2>&1 | tee -a "${log_file}" || return 1

    printf 'Verifying installed package...\n' | tee -a "${log_file}"
    ssh -o BatchMode=yes "${alias}" "${verify_command}" 2>&1 | tee -a "${log_file}" || return 1

    printf 'Installed and verified successfully.\n' | tee -a "${log_file}"

    printf 'Requesting graceful VM shutdown...\n'
    stop_current_vm || return 1
    assert_all_test_vms_off || return 1
    printf '===== %s PASSED =====\n' "${target}"
}

if [[ "${MODE}" == "--plan" ]]; then
    preflight
    exit $?
fi

preflight || exit 1

if [[ -e "${LOG_DIR}" ]]; then
    attempt=2
    while [[ -e "${LOG_DIR}/attempt-$(printf '%02d' "${attempt}")" ]]; do
        attempt=$((attempt + 1))
    done
    LOG_DIR="${LOG_DIR}/attempt-$(printf '%02d' "${attempt}")"
fi

mkdir -p "${LOG_DIR}"
printf 'Test logs: %s\n' "${LOG_DIR}"
trap cleanup EXIT

for index in "${!VM_NAMES[@]}"; do
    run_one_vm "${index}" || {
        printf '\nERROR: Test sequence stopped at %s.\n' "${TARGET_DIRS[$index]}" >&2
        exit 1
    }
done

printf '\nALL FOUR VM PACKAGE INSTALLATION TESTS PASSED.\n'
printf 'Reports: %s\n' "${LOG_DIR}"

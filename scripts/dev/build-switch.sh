#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
IMAGE="$(tr -d '[:space:]' < "${ROOT}/docker/switch-image.txt")"
sha256_short() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$@" | cut -c1-12
    else
        shasum -a 256 "$@" | cut -c1-12
    fi
}
DEV_IMAGE="open-desktop-adventures-switch-sdk:$(printf '%s' "${IMAGE}" | sha256_short)-$(sha256_short "${ROOT}/docker/Dockerfile.switch")"

if ! command -v docker >/dev/null 2>&1; then
    echo "Docker is required to build the Nintendo Switch port." >&2
    exit 1
fi

mkdir -p "${ROOT}/build_logs"
LOG="${ROOT}/build_logs/switch-build-$(date +%Y%m%d-%H%M%S).log"

{
    if ! docker image inspect "${DEV_IMAGE}" >/dev/null 2>&1; then
        docker build \
            --platform linux/amd64 \
            --build-arg "SWITCH_SDK_IMAGE=${IMAGE}" \
            -f "${ROOT}/docker/Dockerfile.switch" \
            -t "${DEV_IMAGE}" \
            "${ROOT}/docker"
    fi

    docker run --rm --platform linux/amd64 \
        -u "$(id -u):$(id -g)" \
        -v "${ROOT}:/src" \
        -w /src \
        "${DEV_IMAGE}" \
        bash -euo pipefail -c '
            /opt/devkitpro/portlibs/switch/bin/aarch64-none-elf-cmake -S /src -B /src/out/build/switch \
                -DCMAKE_BUILD_TYPE=Release
            cmake --build /src/out/build/switch --parallel

            rm -rf /src/out/switch
            mkdir -p /src/out/switch/switch/open-desktop-adventures /src/out/switch/debug
            cp /src/out/build/switch/open-desktop-adventures.nro /src/out/switch/switch/open-desktop-adventures/open-desktop-adventures.nro
            cp /src/out/build/switch/open-desktop-adventures.elf /src/out/switch/debug/open-desktop-adventures.elf
        '
} 2>&1 | tee "${LOG}"

echo "Switch build ready: ${ROOT}/out/switch/switch/open-desktop-adventures/open-desktop-adventures.nro"
echo "Build log: ${LOG}"

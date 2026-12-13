#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 0 ]]; then
    echo "Usage: bash scripts/dev/build-vita.sh" >&2
    exit 2
fi

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
IMAGE="$(tr -d '[:space:]' < "${ROOT}/docker/vita-image.txt")"
sha256_short() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$@" | cut -c1-12
    else
        shasum -a 256 "$@" | cut -c1-12
    fi
}
DEV_IMAGE="open-desktop-adventures-vita-sdk:$(printf '%s' "${IMAGE}" | sha256_short)-$(sha256_short "${ROOT}/docker/Dockerfile.vita")"

if ! command -v docker >/dev/null 2>&1; then
    echo "Docker is required to build the PS Vita port." >&2
    exit 1
fi

mkdir -p "${ROOT}/build_logs"
LOG="${ROOT}/build_logs/vita-build-$(date +%Y%m%d-%H%M%S).log"

{
    if ! docker image inspect "${DEV_IMAGE}" >/dev/null 2>&1; then
        docker build \
            --platform linux/amd64 \
            --build-arg "VITA_SDK_IMAGE=${IMAGE}" \
            -f "${ROOT}/docker/Dockerfile.vita" \
            -t "${DEV_IMAGE}" \
            "${ROOT}/docker"
    fi

    docker run --rm --platform linux/amd64 \
        -u "$(id -u):$(id -g)" \
        -v "${ROOT}:/src" \
        -w /src \
        "${DEV_IMAGE}" \
        bash -euo pipefail -c '
            export PKG_CONFIG_LIBDIR="${VITASDK}/arm-vita-eabi/lib/pkgconfig"
            cmake -S /src -B /src/out/build/vita \
                -DCMAKE_TOOLCHAIN_FILE="${VITASDK}/share/vita.toolchain.cmake" \
                -DCMAKE_BUILD_TYPE=Release
            cmake --build /src/out/build/vita --parallel

            rm -rf /src/out/vita
            mkdir -p /src/out/vita/debug
            cp /src/out/build/vita/open-desktop-adventures.vpk /src/out/vita/open-desktop-adventures.vpk
            cp /src/out/build/vita/eboot.bin /src/out/vita/eboot.bin
            cp /src/out/build/vita/open-desktop-adventures /src/out/vita/debug/open-desktop-adventures.elf
            printf "%s\n" "ODAA00001" > /src/out/vita/title-id.txt
        '
} 2>&1 | tee "${LOG}"

echo "Vita build ready: ${ROOT}/out/vita/open-desktop-adventures.vpk"
echo "Vita eboot ready: ${ROOT}/out/vita/eboot.bin"
echo "Build log: ${LOG}"

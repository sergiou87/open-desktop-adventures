#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
IMAGE="$(tr -d '[:space:]' < "${ROOT}/docker/psp-image.txt")"
sha256_short() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$@" | cut -c1-12
    else
        shasum -a 256 "$@" | cut -c1-12
    fi
}
DEV_IMAGE="open-desktop-adventures-psp-sdk:$(printf '%s' "${IMAGE}" | sha256_short)-$(sha256_short "${ROOT}/docker/Dockerfile.psp")"

if ! command -v docker >/dev/null 2>&1; then
    echo "Docker is required to build the PlayStation Portable port." >&2
    exit 1
fi

mkdir -p "${ROOT}/build_logs"
LOG="${ROOT}/build_logs/psp-build-$(date +%Y%m%d-%H%M%S).log"

{
    if ! docker image inspect "${DEV_IMAGE}" >/dev/null 2>&1; then
        docker build \
            --platform linux/amd64 \
            --build-arg "PSP_SDK_IMAGE=${IMAGE}" \
            -f "${ROOT}/docker/Dockerfile.psp" \
            -t "${DEV_IMAGE}" \
            "${ROOT}/docker"
    fi

    docker run --rm --platform linux/amd64 \
        -u "$(id -u):$(id -g)" \
        -e "ODA_PSP_DEV_SERVER=${ODA_PSP_DEV_SERVER:-OFF}" \
        -v "${ROOT}:/src" \
        -w /src \
        "${DEV_IMAGE}" \
        sh -eu -c '
            psp-cmake -S /src -B /src/out/build/psp \
                -DCMAKE_BUILD_TYPE=Release \
                -DODA_PSP_DEV_SERVER="${ODA_PSP_DEV_SERVER}"
            cmake --build /src/out/build/psp --parallel

            rm -rf /src/out/psp
            mkdir -p /src/out/psp/PSP/GAME/open-desktop-adventures /src/out/psp/debug
            cp /src/out/build/psp/EBOOT.PBP /src/out/psp/EBOOT.PBP
            cp /src/out/build/psp/EBOOT.PBP /src/out/psp/PSP/GAME/open-desktop-adventures/EBOOT.PBP
            cp /src/out/build/psp/open-desktop-adventures /src/out/psp/debug/open-desktop-adventures.elf
        '
} 2>&1 | tee "${LOG}"

echo "PSP build ready: ${ROOT}/out/psp/EBOOT.PBP"
echo "PSP folder ready: ${ROOT}/out/psp/PSP/GAME/open-desktop-adventures/EBOOT.PBP"
echo "Build log: ${LOG}"

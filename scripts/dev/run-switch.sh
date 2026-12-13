#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
    echo "Usage: bash scripts/dev/run-switch.sh <switch-ip>" >&2
    exit 2
fi

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
NRO="${ROOT}/out/switch/switch/open-desktop-adventures/open-desktop-adventures.nro"
BASE_IMAGE="$(tr -d '[:space:]' < "${ROOT}/docker/switch-image.txt")"
sha256_short() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$@" | cut -c1-12
    else
        shasum -a 256 "$@" | cut -c1-12
    fi
}
DEV_IMAGE="open-desktop-adventures-switch-sdk:$(printf '%s' "${BASE_IMAGE}" | sha256_short)-$(sha256_short "${ROOT}/docker/Dockerfile.switch")"
if docker image inspect "${DEV_IMAGE}" >/dev/null 2>&1; then
    IMAGE="${DEV_IMAGE}"
else
    IMAGE="${BASE_IMAGE}"
fi

if ! command -v docker >/dev/null 2>&1; then
    echo "Docker is required to run nxlink." >&2
    exit 1
fi

if [[ ! -s "${NRO}" ]]; then
    echo "Switch build missing (${NRO}). Run bash scripts/dev/build-switch.sh first." >&2
    exit 1
fi

echo "Uploading to sdmc:/switch/open-desktop-adventures/open-desktop-adventures.nro on $1 (Ctrl+C stops logs)..."
echo "Note: sdmc:/switch/open-desktop-adventures/ must exist on the SD card (create once via FTP/USB/NX-Shell)."
docker rm -f oda-nxlink >/dev/null 2>&1 || true
exec docker run --rm --init --name oda-nxlink --platform linux/amd64 \
    -u "$(id -u):$(id -g)" \
    --publish 28771:28771/tcp \
    -v "${ROOT}/out/switch:/switch:ro" \
    -w /switch \
    "${IMAGE}" \
    stdbuf -o0 -e0 nxlink \
        --address "$1" \
        --path open-desktop-adventures/open-desktop-adventures.nro \
        --server switch/open-desktop-adventures/open-desktop-adventures.nro

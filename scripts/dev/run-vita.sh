#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 1 || $# -gt 2 ]]; then
    echo "Usage: bash scripts/dev/run-vita.sh <vita-ip> [launch|send|vpksend]" >&2
    exit 2
fi

ADDRESS="$1"
MODE="${2:-launch}"
case "${MODE}" in
    launch|send|vpksend) ;;
    *)
        echo "Usage: bash scripts/dev/run-vita.sh <vita-ip> [launch|send|vpksend]" >&2
        exit 2
        ;;
esac

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
exec python3 "${ROOT}/scripts/dev/vita-deploy.py" "${ADDRESS}" "${MODE}"

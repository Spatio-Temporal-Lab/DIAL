#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REMOVE_BUILD=0

if [[ "${1:-}" == "--build" ]]; then
  REMOVE_BUILD=1
fi

find "${ROOT}" -maxdepth 1 -type f \( \
  -name '*_table.csv' -o \
  -name 'dial_dmax_gate*.csv' -o \
  -name 'dial_*diagnostics*_table.csv' \
\) -delete

find "${ROOT}" -type f -name '*.pyc' -delete
find "${ROOT}" -type d -name '__pycache__' -empty -delete

if [[ "${REMOVE_BUILD}" == "1" ]]; then
  rm -rf "${ROOT}/build" "${ROOT}/build-debug" "${ROOT}/cmake-build-debug"
fi

echo "Generated experiment files cleaned."

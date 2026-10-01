#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${BUILD_DIR:-${ROOT}/build}"
JOBS="${JOBS:-$(nproc)}"
BUILD_TYPE="${CMAKE_BUILD_TYPE:-Release}"
DATA_DIR="${DIAL_DATASET_DIR:-${ROOT}/data_set}"
RESULT_DIR=""
REPETITIONS=5
WARMUP=1
RUN_UNIT_TESTS=1
ORIGINAL_ARGS=("$@")

usage() {
  cat <<'USAGE'
Usage: scripts/run_dial_ablation.sh [options]

Options:
  --data-dir DIR        Dataset directory. Default: data_set.
  --result-dir DIR      Output directory.
  --repetitions N       Timed repetitions. Default: 5.
  --warmup N            Warm-up repetitions. Default: 1.
  --skip-unit-tests     Do not run dial_test.
  -h, --help            Show this help.
USAGE
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --data-dir) DATA_DIR="$2"; shift 2 ;;
    --result-dir) RESULT_DIR="$2"; shift 2 ;;
    --repetitions) REPETITIONS="$2"; shift 2 ;;
    --warmup) WARMUP="$2"; shift 2 ;;
    --skip-unit-tests) RUN_UNIT_TESTS=0; shift ;;
    -h|--help) usage; exit 0 ;;
    *) echo "Unknown argument: $1" >&2; usage >&2; exit 2 ;;
  esac
done

if [[ -z "${RESULT_DIR}" ]]; then
  RESULT_DIR="${ROOT}/results/dial_ablation/$(date +%Y%m%d_%H%M%S)"
fi
mkdir -p "${RESULT_DIR}/logs"

cmake -S "${ROOT}" -B "${BUILD}" -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
  2>&1 | tee "${RESULT_DIR}/logs/configure.log"
cmake --build "${BUILD}" --target DIALAblationProgram dial_test -j"${JOBS}" \
  2>&1 | tee "${RESULT_DIR}/logs/build.log"

if [[ "${RUN_UNIT_TESTS}" == "1" ]]; then
  "${BUILD}/dial_test" 2>&1 | tee "${RESULT_DIR}/logs/dial_test.log"
fi

"${BUILD}/DIALAblationProgram" \
  --data-dir "${DATA_DIR}" \
  --output-dir "${RESULT_DIR}" \
  --repetitions "${REPETITIONS}" \
  --warmup "${WARMUP}" \
  2>&1 | tee "${RESULT_DIR}/logs/run.log"

python3 "${ROOT}/scripts/write_provenance.py" \
  --experiment "dial_ablation" \
  --output "${RESULT_DIR}/provenance.json" \
  --data-dir "${DATA_DIR}" \
  --field "repetitions=${REPETITIONS}" \
  --field "warmup=${WARMUP}" \
  --command "$0" "${ORIGINAL_ARGS[@]}"

echo "Ablation artifacts are in: ${RESULT_DIR}"

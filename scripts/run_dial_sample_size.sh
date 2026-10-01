#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${BUILD_DIR:-${ROOT}/build}"
JOBS="${JOBS:-$(nproc)}"
BUILD_TYPE="${CMAKE_BUILD_TYPE:-Release}"
DATA_DIR="${DIAL_DATASET_DIR:-${ROOT}/data_set}"
RESULT_DIR=""
RUN_UNIT_TESTS=1
SAMPLE_SIZES=(32 64 128 256 512 1024)
ORIGINAL_ARGS=("$@")

usage() {
  cat <<'USAGE'
Usage: scripts/run_dial_sample_size.sh [options]

Options:
  --data-dir DIR        Dataset directory. Default: data_set.
  --result-dir DIR      Output directory.
  --sample-sizes N...   Sample sizes to compare. Default: 32 64 128 256 512 1024.
  --skip-unit-tests     Do not run dial_test.
  -h, --help            Show this help.
USAGE
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --data-dir) DATA_DIR="$2"; shift 2 ;;
    --result-dir) RESULT_DIR="$2"; shift 2 ;;
    --sample-sizes)
      SAMPLE_SIZES=()
      shift
      while [[ $# -gt 0 && "$1" != --* ]]; do
        SAMPLE_SIZES+=("$1")
        shift
      done
      ;;
    --skip-unit-tests) RUN_UNIT_TESTS=0; shift ;;
    -h|--help) usage; exit 0 ;;
    *) echo "Unknown argument: $1" >&2; usage >&2; exit 2 ;;
  esac
done

if [[ -z "${RESULT_DIR}" ]]; then
  RESULT_DIR="${ROOT}/results/dial_sample_size/$(date +%Y%m%d_%H%M%S)"
fi
if (( ${#SAMPLE_SIZES[@]} == 0 )); then
  SAMPLE_SIZES=(32 64 128 256 512 1024)
fi
mkdir -p "${RESULT_DIR}/logs"

cmake -S "${ROOT}" -B "${BUILD}" -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
  2>&1 | tee "${RESULT_DIR}/logs/configure.log"

TARGETS=(DIALSampleSizeProgram)
if [[ "${RUN_UNIT_TESTS}" == "1" ]]; then
  TARGETS+=(dial_test)
fi
cmake --build "${BUILD}" --target "${TARGETS[@]}" -j"${JOBS}" \
  2>&1 | tee "${RESULT_DIR}/logs/build.log"

if [[ "${RUN_UNIT_TESTS}" == "1" ]]; then
  "${BUILD}/dial_test" 2>&1 | tee "${RESULT_DIR}/logs/dial_test.log"
fi

"${BUILD}/DIALSampleSizeProgram" \
  --data-dir "${DATA_DIR}" \
  --output-dir "${RESULT_DIR}" \
  --sample-sizes "${SAMPLE_SIZES[@]}" \
  2>&1 | tee "${RESULT_DIR}/logs/run.log"

SAMPLE_SIZES_CSV="$(IFS=,; echo "${SAMPLE_SIZES[*]}")"
python3 "${ROOT}/scripts/write_provenance.py" \
  --experiment "dial_sample_size" \
  --output "${RESULT_DIR}/provenance.json" \
  --data-dir "${DATA_DIR}" \
  --field "chunk_size=1024" \
  --field "sample_sizes=${SAMPLE_SIZES_CSV}" \
  --command "$0" "${ORIGINAL_ARGS[@]}"

echo "Sample-size artifacts are in: ${RESULT_DIR}"

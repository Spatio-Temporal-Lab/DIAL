#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${BUILD_DIR:-${ROOT}/build}"
JOBS="${JOBS:-$(nproc)}"
BUILD_TYPE="${CMAKE_BUILD_TYPE:-Release}"
DATA_DIR="${DIAL_DATASET_DIR:-${ROOT}/data_set}"
CUT_DATA_DIR="${DIAL_CUT_DATASET_DIR:-${ROOT}/cut_data_set}"
FILTER="Perf.Overall"
RUN_UNIT_TESTS=1
CAMEL_MODE="auto"
CAMEL_JAVA_PATH="${CAMEL_JAVA:-}"
CAMEL_JAVAC_PATH="${CAMEL_JAVAC:-}"
CAMEL_JAR_PATH="${CAMEL_JAR:-}"
DEXOR_MODE="auto"
DEXOR_JAVA_PATH="${DEXOR_JAVA:-}"
DEXOR_JAVAC_PATH="${DEXOR_JAVAC:-}"
DEXOR_JAR_PATH="${DEXOR_JAR:-}"
RUN_DEXOR=0
RESULT_DIR=""
ORIGINAL_ARGS=("$@")

usage() {
  cat <<'USAGE'
Usage: scripts/run_experiments.sh [options]

Options:
  --filter FILTER       GoogleTest filter. Default: Perf.Overall.
  --data-dir DIR        Overall datasets. Default: data_set.
  --cut-data-dir DIR    BatchSize datasets. Default: cut_data_set.
  --result-dir DIR      Output directory for CSV files and logs.
  --camel-java FILE     Java executable used by Camel.
  --camel-javac FILE    Java compiler used by the Camel bridge.
  --camel-jar FILE      Camel benchmark jar.
  --require-camel       Fail if Camel cannot be run.
  --skip-camel          Do not run Camel.
  --dexor-java FILE     Java executable used by DeXOR.
  --dexor-javac FILE    Java compiler used by the DeXOR bridge.
  --dexor-jar FILE      Official DeXOR benchmark jar.
  --require-dexor       Fail if DeXOR cannot be run.
  --skip-dexor          Do not run DeXOR.
  --skip-unit-tests     Build but do not run dial_test.
  -h, --help            Show this help.
USAGE
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --filter) FILTER="$2"; shift 2 ;;
    --data-dir) DATA_DIR="$2"; shift 2 ;;
    --cut-data-dir) CUT_DATA_DIR="$2"; shift 2 ;;
    --result-dir) RESULT_DIR="$2"; shift 2 ;;
    --camel-java) CAMEL_JAVA_PATH="$2"; shift 2 ;;
    --camel-javac) CAMEL_JAVAC_PATH="$2"; shift 2 ;;
    --camel-jar) CAMEL_JAR_PATH="$2"; shift 2 ;;
    --require-camel) CAMEL_MODE="required"; shift ;;
    --skip-camel) CAMEL_MODE="disabled"; shift ;;
    --dexor-java) DEXOR_JAVA_PATH="$2"; shift 2 ;;
    --dexor-javac) DEXOR_JAVAC_PATH="$2"; shift 2 ;;
    --dexor-jar) DEXOR_JAR_PATH="$2"; shift 2 ;;
    --require-dexor) DEXOR_MODE="required"; shift ;;
    --skip-dexor) DEXOR_MODE="disabled"; shift ;;
    --skip-unit-tests) RUN_UNIT_TESTS=0; shift ;;
    -h|--help) usage; exit 0 ;;
    *) echo "Unknown argument: $1" >&2; usage >&2; exit 2 ;;
  esac
done

EXPERIMENT_NAME="custom"
CAMEL_TABLE_MODE=""
case "${FILTER}" in
  Perf.Overall) EXPERIMENT_NAME="overall"; CAMEL_TABLE_MODE="overall"; RUN_DEXOR=1 ;;
  Perf.BatchSize) EXPERIMENT_NAME="batch_size" ;;
  Perf.Ablation) EXPERIMENT_NAME="legacy_ablation"; CAMEL_TABLE_MODE="ablation" ;;
  Perf.Overall32) EXPERIMENT_NAME="overall32" ;;
  Perf.Alpha) EXPERIMENT_NAME="alpha" ;;
  Perf.OffsetTest) EXPERIMENT_NAME="offset" ;;
esac

if [[ -z "${RESULT_DIR}" ]]; then
  RESULT_DIR="${ROOT}/results/${EXPERIMENT_NAME}/$(date +%Y%m%d_%H%M%S)"
fi
mkdir -p "${RESULT_DIR}/logs"

cmake -S "${ROOT}" -B "${BUILD}" -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
  2>&1 | tee "${RESULT_DIR}/logs/configure.log"
cmake --build "${BUILD}" \
  --target PerformanceProgram dial_test -j"${JOBS}" \
  2>&1 | tee "${RESULT_DIR}/logs/build.log"

if [[ "${RUN_UNIT_TESTS}" == "1" ]]; then
  "${BUILD}/dial_test" 2>&1 | tee "${RESULT_DIR}/logs/dial_test.log"
fi

export DIAL_DATASET_DIR="${DATA_DIR}"
export DIAL_CUT_DATASET_DIR="${CUT_DATA_DIR}"
export DIAL_EXPORT_DIR="${RESULT_DIR}"
"${BUILD}/PerformanceProgram" --gtest_filter="${FILTER}" \
  2>&1 | tee "${RESULT_DIR}/logs/run.log"

resolve_program() {
  local configured="$1"
  local fallback="$2"
  if [[ -z "${configured}" ]]; then
    command -v "${fallback}" 2>/dev/null || true
  elif [[ "${configured}" == */* ]]; then
    [[ -x "${configured}" ]] && printf '%s\n' "${configured}"
  else
    command -v "${configured}" 2>/dev/null || true
  fi
}

if [[ -n "${CAMEL_TABLE_MODE}" && "${CAMEL_MODE}" != "disabled" ]]; then
  camel_missing=""
  if [[ -z "${CAMEL_JAR_PATH}" || ! -f "${CAMEL_JAR_PATH}" ]]; then
    camel_missing="Camel jar"
  fi
  resolved_camel_java="$(resolve_program "${CAMEL_JAVA_PATH}" java)"
  resolved_camel_javac="$(resolve_program "${CAMEL_JAVAC_PATH}" javac)"
  if [[ -z "${resolved_camel_java}" ]]; then
    camel_missing="${camel_missing:+${camel_missing}, }java"
  fi
  if [[ -z "${resolved_camel_javac}" ]]; then
    camel_missing="${camel_missing:+${camel_missing}, }javac"
  fi

  if [[ -n "${camel_missing}" ]]; then
    if [[ "${CAMEL_MODE}" == "required" ]]; then
      echo "Camel is required but missing: ${camel_missing}." >&2
      exit 1
    fi
    echo "Camel skipped: missing ${camel_missing}." \
      | tee "${RESULT_DIR}/logs/camel.log"
  else
    camel_command=(
      python3
      "${ROOT}/scripts/integrate_camel_results.py"
      --mode "${CAMEL_TABLE_MODE}"
      --result-dir "${RESULT_DIR}"
      --overall-data-dir "${DATA_DIR}"
      --java "${resolved_camel_java}"
      --javac "${resolved_camel_javac}"
      --jar "${CAMEL_JAR_PATH}"
    )
    "${camel_command[@]}" 2>&1 | tee "${RESULT_DIR}/logs/camel.log"
  fi
fi

if [[ "${RUN_DEXOR}" == "1" && "${DEXOR_MODE}" != "disabled" ]]; then
  dexor_missing=""
  if [[ -z "${DEXOR_JAR_PATH}" || ! -f "${DEXOR_JAR_PATH}" ]]; then
    dexor_missing="DeXOR jar"
  fi
  resolved_dexor_java="$(resolve_program "${DEXOR_JAVA_PATH}" java)"
  resolved_dexor_javac="$(resolve_program "${DEXOR_JAVAC_PATH}" javac)"
  if [[ -z "${resolved_dexor_java}" ]]; then
    dexor_missing="${dexor_missing:+${dexor_missing}, }java"
  fi
  if [[ -z "${resolved_dexor_javac}" ]]; then
    dexor_missing="${dexor_missing:+${dexor_missing}, }javac"
  fi

  if [[ -n "${dexor_missing}" ]]; then
    if [[ "${DEXOR_MODE}" == "required" ]]; then
      echo "DeXOR is required but missing: ${dexor_missing}." >&2
      exit 1
    fi
    echo "DeXOR skipped: missing ${dexor_missing}." \
      | tee "${RESULT_DIR}/logs/dexor.log"
  else
    dexor_command=(
      python3
      "${ROOT}/scripts/integrate_dexor_results.py"
      --result-dir "${RESULT_DIR}"
      --overall-data-dir "${DATA_DIR}"
      --java "${resolved_dexor_java}"
      --javac "${resolved_dexor_javac}"
      --jar "${DEXOR_JAR_PATH}"
    )
    "${dexor_command[@]}" 2>&1 | tee "${RESULT_DIR}/logs/dexor.log"
  fi
fi

python3 "${ROOT}/scripts/write_provenance.py" \
  --experiment "${EXPERIMENT_NAME}" \
  --output "${RESULT_DIR}/provenance.json" \
  --data-dir "${DATA_DIR}" \
  --command "$0" "${ORIGINAL_ARGS[@]}"

echo "Experiment artifacts are in: ${RESULT_DIR}"

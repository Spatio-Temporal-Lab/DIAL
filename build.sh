#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD="${BUILD_DIR:-${ROOT}/build}"
JOBS="${JOBS:-$(nproc)}"
BUILD_TYPE="${CMAKE_BUILD_TYPE:-Release}"

cmake -S "${ROOT}" -B "${BUILD}" -DCMAKE_BUILD_TYPE="${BUILD_TYPE}"
cmake --build "${BUILD}" \
  --target PerformanceProgram dial_test dial32_test crush_test -j"${JOBS}"

echo "Build OK."
echo "Unit test: ${BUILD}/dial_test"
echo "32-bit unit test: ${BUILD}/dial32_test"
echo "Experiment: ${BUILD}/PerformanceProgram --gtest_filter=Perf.Overall"

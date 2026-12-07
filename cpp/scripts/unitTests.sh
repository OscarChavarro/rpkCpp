#!/bin/bash
# Builds and runs the GoogleTest unit tests (testsuite/unitTests) in their own
# build directory, so the regular build (scripts/compile.sh) is not affected.
# Extra arguments go to the test executable, e.g. --gtest_filter='FaureTest.*'

set -e

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROJECT_DIR=$(CDPATH= cd -- "${SCRIPT_DIR}/.." && pwd)
BUILD_DIR="${PROJECT_DIR}/build_unitTests"

cmake -S "${PROJECT_DIR}" -B "${BUILD_DIR}" -DRPK_BUILD_UNIT_TESTS=ON -DWITH_OPENGL=OFF \
    -DRPK_VITRAL_BINARY_DIR="${BUILD_DIR}/base" \
    -DRPK_BASE_BINARY_DIR="${BUILD_DIR}/rpkBase" \
    -DRPK_RENDERPARK_BINARY_DIR="${BUILD_DIR}/renderpark"
cmake --build "${BUILD_DIR}" --target rpkUnitTests -j 72
"${BUILD_DIR}/unitTests/rpkUnitTests" "$@"

#!/bin/bash

set -e

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROJECT_DIR=$(CDPATH= cd -- "${SCRIPT_DIR}/.." && pwd)

cmake -S "${PROJECT_DIR}" -B "${PROJECT_DIR}/build"
# One build job per logical CPU of the system
JOBS=$(nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)
cmake --build "${PROJECT_DIR}/build" -j "${JOBS}"

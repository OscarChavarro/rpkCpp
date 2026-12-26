#!/bin/bash

# BASH_SOURCE, not $0: the file is also sourced from an interactive shell
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]:-$0}")" && pwd)
PROJECT_DIR=$(CDPATH= cd -- "${SCRIPT_DIR}/.." && pwd)

# RPK_LIB_DIR and RPK_BIN may be set beforehand to run another build of the
# program
RPK_LIB_DIR="${RPK_LIB_DIR:-${PROJECT_DIR}/build/vitral/lib:${PROJECT_DIR}/rpkBase/build:${PROJECT_DIR}/rpkOpenGL1/build:${PROJECT_DIR}/rpkVulkan/build}"
export LD_LIBRARY_PATH="${RPK_LIB_DIR}${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}"
export RPK_BIN="${RPK_BIN:-${PROJECT_DIR}/testsuite/ApplicationCases/RenderparkApplication/build/rpk}"
if [ ! -x "${RPK_BIN}" ]; then
    echo "renderpark_env.sh: RPK_BIN=${RPK_BIN} is not a program; build it, or unset RPK_BIN" \
        "(and RPK_LIB_DIR) to use the build of ${PROJECT_DIR}" >&2
fi

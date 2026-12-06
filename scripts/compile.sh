#!/bin/bash

set -e

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROJECT_DIR=$(CDPATH= cd -- "${SCRIPT_DIR}/.." && pwd)

for port in cpp java turboc typescript; do
    printf '\nBuilding %s\n' "${port}"
    (
        cd "${PROJECT_DIR}/${port}"
        ./scripts/compile.sh
    )
done

#!/bin/bash
source "$(dirname "$0")/renderpark_env.sh"

mkdir -p output
"${RPK_GRADLE}" "${RPK_GRADLE_QUIET}" "${RPK_APP_TASK}" --args "${RPK_ETC_DIR}/corridor.mgf \
    --raytracing-method none \
    --quarter-circle-divisions-lights 18 --quarter-circle-divisions-reflectors 18 --iterations 21 --radiance-method galerkin --galerkin-iteration-method parallel-jacobi \
    --camera-position -3.66 -5.52 7.2 --camera-focus 0.2 3.47 5.11 \
    --no-force-one-sided \
    --save-last-only --radiance-image-output ./output/02_corridor.png"

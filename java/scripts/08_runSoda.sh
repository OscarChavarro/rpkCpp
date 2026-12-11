#!/bin/bash
source "$(dirname "$0")/renderpark_env.sh"

mkdir -p output

"${RPK_GRADLE}" "${RPK_GRADLE_QUIET}" "${RPK_APP_TASK}" --args "${RPK_ETC_DIR}/soda.mgf \
    --raytracing-method none --iterations 11 --radiance-method galerkin --galerkin-iteration-method parallel-jacobi \
    --camera-position 0 1 -3 --camera-focus 0 0.5 0 --camera-up 0 1 0 \
    --save-last-only --radiance-image-output ./output/08_soda.png"

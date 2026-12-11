#!/bin/bash
source "$(dirname "$0")/renderpark_env.sh"

mkdir -p output

"${RPK_GRADLE}" "${RPK_GRADLE_QUIET}" "${RPK_APP_TASK}" --args "${RPK_ETC_DIR}/cube.mgf \
    --raytracing-method none --iterations 11 --radiance-method galerkin --galerkin-iteration-method parallel-jacobi --threads 72 \
    --camera-position 4.78 -10.7 8 --camera-focus 4.8 -1 5.62 \
    --save-last-only --radiance-image-output ./output/24_tonemapRevisedTumblinRushmeier.png \
    --galerkin-min-element-area 1e-9 --galerkin-link-error-threshold 1e-8 --tone-map revised-tumblin-rushmeier"

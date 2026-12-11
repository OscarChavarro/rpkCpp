#!/bin/bash
source "$(dirname "$0")/renderpark_env.sh"

mkdir -p output

"${RPK_BIN}" ../etc/cube.mgf \
    --raytracing-method none --iterations 11 --radiance-method galerkin \
    --galerkin-iteration-method parallel-jacobi --galerkin-importance \
    --camera-position 4.78 -10.7 8 --camera-focus 4.8 -1 5.62 \
    --save-last-only --radiance-image-output ./output/15_cubeJacobiImportance.png

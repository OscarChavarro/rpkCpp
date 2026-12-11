#!/bin/bash
source "$(dirname "$0")/renderpark_env.sh"

mkdir -p output

"${RPK_BIN}" ../etc/hospital/hosp.mgf \
    --raytracing-method none --iterations 11 --radiance-method galerkin --galerkin-iteration-method parallel-jacobi \
    --camera-position 1.1769 -0.045 1.5556 --camera-focus 5.2872 9.0366 0.9494 \
    --save-last-only --radiance-image-output ./output/03_hospital.png

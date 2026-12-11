#!/bin/bash
source "$(dirname "$0")/renderpark_env.sh"

mkdir -p output

"${RPK_BIN}" ../etc/office2/office2.mgf \
    --raytracing-method none --iterations 11 --radiance-method galerkin --galerkin-iteration-method parallel-jacobi \
    --camera-position 1.43 5.89 2 --camera-focus 4.11 -3.7 0.7 \
    --save-last-only --radiance-image-output ./output/05_office2.png

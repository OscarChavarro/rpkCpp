#!/bin/bash
source "$(dirname "$0")/renderpark_env.sh"

mkdir -p output

"${RPK_BIN}" ../etc/office1/graz.mgf \
    --raytracing-method none --iterations 11 --radiance-method galerkin --galerkin-iteration-method parallel-jacobi \
    --camera-position 3.7311 -0.011 2.3034 --camera-focus 1.0023 8.9229 -1.113 \
    --no-force-one-sided \
    --save-last-only --radiance-image-output ./output/04_office1.png

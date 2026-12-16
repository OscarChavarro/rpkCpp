#!/bin/bash
source "$(dirname "$0")/renderpark_env.sh"

mkdir -p output

"${RPK_GRADLE}" "${RPK_GRADLE_QUIET}" "${RPK_APP_TASK}" --args "${RPK_ETC_DIR}/floor_gloss.mgf --raytracing-method stochastic-raytracing \
    --quarter-circle-divisions-lights 16 --quarter-circle-divisions-reflectors 16 \
    --iterations 9 --radiance-method stochastic-jacobi \
    --camera-position 9.16 3.0 0.81 --camera-focus -2.72 1.63 -0.44 --camera-up 0 0 1 \
    --raytracing-image-output \
    ./output/14_floorStochasticRaytracingJacobi.png \
    --stochastic-raytracing-samples-per-pixel 10" # quite noise free at 3000 iterations

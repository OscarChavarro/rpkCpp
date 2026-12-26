#!/bin/bash
# Scene 17 (stochastic Jacobi importance driven camera) on the GPU, in 4K with
# 2000 samples per pixel: a low noise image. The device does not read the
# radiance solution (doc/vulkan.md), so one iteration gives the same image as
# nine. Not part of the corpus (corpus.sh): it needs a Vulkan 1.4 device with
# ray queries. Run it from cpp/ (the scene is ../etc/floor_gloss.mgf); extra
# options go to the end of the command line.

# The program and the libraries of this tree, whatever the environment holds
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
PROJECT_DIR=$(CDPATH= cd -- "${SCRIPT_DIR}/.." && pwd)
RPK_BIN="${PROJECT_DIR}/testsuite/ApplicationCases/RenderparkApplication/build/rpk"
RPK_LIB_DIR="${PROJECT_DIR}/build/vitral/lib:${PROJECT_DIR}/rpkBase/build:${PROJECT_DIR}/rpkOpenGL1/build:${PROJECT_DIR}/rpkVulkan/build"
export LD_LIBRARY_PATH="${RPK_LIB_DIR}${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}"

if [ ! -x "${RPK_BIN}" ]; then
    echo "$(basename "$0"): ${RPK_BIN} is not built (cpp/scripts/compile.sh)" >&2
    exit 1
fi

mkdir -p output

"${RPK_BIN}" ../etc/floor_gloss.mgf --raytracing-method stochastic-raytracing \
    --quarter-circle-divisions-lights 16 --quarter-circle-divisions-reflectors 16 \
    --iterations 1 --radiance-method stochastic-jacobi --stochastic-jacobi-importance-driven \
    --camera-position 9.16 3.0 0.81 --camera-focus -2.72 1.63 -0.44 --camera-up 0 0 1 \
    --stochastic-raytracing-samples-per-pixel 2000 \
    --raytracing-image-output \
    ./output/25_floorStochasticJacobiImportanceGpuLowNoise.png \
    --vulkan --vulkan-method rtx --vulkan-precision single --width 3840 --height 2160 "$@"

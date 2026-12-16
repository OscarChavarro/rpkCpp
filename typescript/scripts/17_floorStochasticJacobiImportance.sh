#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

mkdir -p output

node scripts/runNodeProgram.mjs --build --entry testsuite/ApplicationCases/RenderparkApplication/dist/vsdk/toolkit/app/Main.js -- \
  ../etc/floor_gloss.mgf --raytracing-method stochastic-raytracing \
  --quarter-circle-divisions-lights 16 --quarter-circle-divisions-reflectors 16 \
  --iterations 9 --radiance-method stochastic-jacobi --stochastic-jacobi-importance-driven \
  --camera-position 9.16 3.0 0.81 --camera-focus -2.72 1.63 -0.44 --camera-up 0 0 1 \
  --raytracing-image-output \
  ./output/17_floorStochasticJacobiImportance.png \
  --stochastic-raytracing-samples-per-pixel 10 \
  "$@"

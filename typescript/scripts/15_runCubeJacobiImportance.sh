#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

mkdir -p output

node scripts/runNodeProgram.mjs --build --entry testsuite/ApplicationCases/RenderparkApplication/dist/vsdk/toolkit/app/Main.js -- \
  ../etc/cube.mgf \
  --raytracing-method none --iterations 11 --radiance-method galerkin \
  --galerkin-iteration-method parallel-jacobi --galerkin-importance \
  --camera-position 4.78 -10.7 8 --camera-focus 4.8 -1 5.62 \
  --save-last-only --radiance-image-output ./output/15_cubeJacobiImportance.png \
  "$@"

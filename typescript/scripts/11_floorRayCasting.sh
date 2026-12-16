#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

mkdir -p output

node scripts/runNodeProgram.mjs --build --entry testsuite/ApplicationCases/RenderparkApplication/dist/vsdk/toolkit/app/Main.js -- \
  ../etc/floor_gloss.mgf --raytracing-method ray-casting \
  --quarter-circle-divisions-lights 16 --quarter-circle-divisions-reflectors 16 \
  --iterations 9 --radiance-method galerkin --galerkin-iteration-method parallel-jacobi \
  --camera-position 8.16 1.99 0.81 --camera-focus -1.72 2.63 -0.44 --camera-up 0 0 1 \
  --raytracing-image-output ./output/11_floorRayCasting.png \
  --galerkin-min-element-area 1e-8 --galerkin-link-error-threshold 1e-7 \
  "$@"

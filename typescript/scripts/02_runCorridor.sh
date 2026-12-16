#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

mkdir -p output

node scripts/runNodeProgram.mjs --build --entry testsuite/ApplicationCases/RenderparkApplication/dist/vsdk/toolkit/app/Main.js -- \
  ../etc/corridor.mgf \
  --raytracing-method none \
  --quarter-circle-divisions-lights 18 --quarter-circle-divisions-reflectors 18 --iterations 21 --radiance-method galerkin --galerkin-iteration-method parallel-jacobi \
  --camera-position -3.66 -5.52 7.2 --camera-focus 0.2 3.47 5.11 \
  --no-force-one-sided \
  --save-last-only --radiance-image-output ./output/02_corridor.png \
  "$@"

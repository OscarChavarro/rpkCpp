#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

mkdir -p output

node scripts/runNodeProgram.mjs --build --entry testsuite/ApplicationCases/RenderparkApplication/dist/vsdk/toolkit/app/Main.js -- \
  ../etc/hospital/hosp.mgf \
  --raytracing-method none --iterations 11 --radiance-method galerkin --galerkin-iteration-method parallel-jacobi \
  --camera-position 1.1769 -0.045 1.5556 --camera-focus 5.2872 9.0366 0.9494 \
  --save-last-only --radiance-image-output ./output/03_hospital.png \
  "$@"

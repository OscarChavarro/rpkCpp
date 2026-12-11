#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

mkdir -p output

node scripts/runNodeProgram.mjs --build --entry testsuite/ApplicationCases/RenderparkApplication/dist/vsdk/toolkit/app/Main.js -- \
  ../etc/soda.mgf \
  --raytracing-method none --iterations 11 --radiance-method galerkin --galerkin-iteration-method parallel-jacobi \
  --camera-position 0 1 -3 --camera-focus 0 0.5 0 --camera-up 0 1 0 \
  --save-last-only --radiance-image-output ./output/08_soda.png \
  "$@"

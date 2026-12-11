#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

mkdir -p output

node scripts/runNodeProgram.mjs --build --entry testsuite/ApplicationCases/RenderparkApplication/dist/vsdk/toolkit/app/Main.js -- \
  ../etc/office2/office2.mgf \
  --raytracing-method none --iterations 11 --radiance-method galerkin --galerkin-iteration-method parallel-jacobi \
  --camera-position 1.43 5.89 2 --camera-focus 4.11 -3.7 0.7 \
  --save-last-only --radiance-image-output ./output/05_office2.png \
  "$@"

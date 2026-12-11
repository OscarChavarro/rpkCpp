#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

mkdir -p output

node scripts/runNodeProgram.mjs --build --entry testsuite/ApplicationCases/RenderparkApplication/dist/vsdk/toolkit/app/Main.js -- \
  ../etc/salon/classroom.mgf \
  --raytracing-method none --iterations 11 --radiance-method galerkin --galerkin-iteration-method parallel-jacobi \
  --camera-position 3.2 12.5 2.3 --camera-focus 4.5 2.9 0.15 \
  --save-last-only --radiance-image-output ./output/07_classroom.png \
  "$@"

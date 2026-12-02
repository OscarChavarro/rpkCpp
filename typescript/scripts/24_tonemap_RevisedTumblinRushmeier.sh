#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

mkdir -p output

node scripts/runNodeProgram.mjs --build --entry testsuite/ApplicationCases/RenderparkApplication/dist/vsdk/toolkit/app/Main.js -- \
  ../etc/cube.mgf \
  -raytracing-method none -iterations 11 -radiance-method Galerkin -gr-iteration-method parallel-jacobi -gr-threads 72 \
  -eyepoint 4.78 -10.7 8 -center 4.8 -1 5.62 \
  -raycast -save-last-only -radiance-image-savefile ./output/24_tonemapRevisedTumblinRushmeier.png \
  -gr-min-elem-area 1e-9 -gr-link-error-threshold 1e-8 -tonemapping RevisedTR \
  "$@"

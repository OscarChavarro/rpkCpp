#!/usr/bin/env bash
# Ferwerda tone map example after Figure 11 of [FERW1996] (J.A. Ferwerda,
# S.N. Pattanaik, P. Shirley, D. Greenberg. A Model of Visual Adaptation for
# Realistic Image Synthesis, SIGGRAPH 1996): a Macbeth chart in a room
# (etc/macbeth.mgf) seen by an observer adapted to the world luminance <lwa>.
# The paper shows 1000 cd/m^2 (photopic, saturated colours), 10 cd/m^2 (top of
# the mesopic range, the red patch lighter than the blue one), 0.04 cd/m^2
# (moonlight, nearly achromatic, the blue patch now lighter than the red one:
# the Purkinje shift) and 0.001 cd/m^2 (starlight, achromatic and dark).
#
#   tonemapFerwerdaLevel.sh <lwa> <image name> [rpk arguments]
#
# The scene is lit for a world adaptation of 1 cd/m^2. The radiance solution
# is linear in the emission, so -brightness-adjust log2(<lwa>) stands for the
# same room lit <lwa> times brighter, and -adapt none -lwa <lwa> fixes the
# adaptation the paper names instead of estimating it.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

lwa="$1"
image="$2"
shift 2
brightness=$(awk -v l="$lwa" 'BEGIN { printf "%.6f", log(l) / log(2) }')

mkdir -p output

node scripts/runNodeProgram.mjs --build --entry testsuite/ApplicationCases/RenderparkApplication/dist/vsdk/toolkit/app/Main.js -- \
  ../etc/macbeth.mgf \
  -raytracing-method none -iterations 10 -radiance-method Galerkin \
  -gr-iteration-method parallel-jacobi -gr-threads 72 \
  -gr-min-elem-area 1e-6 -gr-link-error-threshold 1e-6 \
  -eyepoint 2 1.6 1.5 -center 2 4 1.5 -updir 0 0 1 -fov 30 -width 800 -height 600 \
  -raycast -save-last-only -radiance-image-savefile "./output/${image}.png" \
  -tonemapping Ferwerda -adapt none -lwa "${lwa}" -brightness-adjust "${brightness}" \
  "$@"

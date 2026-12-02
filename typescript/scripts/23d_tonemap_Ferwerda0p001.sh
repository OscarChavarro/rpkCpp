#!/usr/bin/env bash
# Ferwerda tone map, world adaptation 0.001 cd/m^2 (see tonemapFerwerdaLevel.sh)
exec bash "$(dirname "$0")/tonemapFerwerdaLevel.sh" 0.001 23d_tonemapFerwerda0p001 "$@"

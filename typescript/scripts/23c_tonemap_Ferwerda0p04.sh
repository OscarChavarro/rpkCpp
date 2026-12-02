#!/usr/bin/env bash
# Ferwerda tone map, world adaptation 0.04 cd/m^2 (see tonemapFerwerdaLevel.sh)
exec bash "$(dirname "$0")/tonemapFerwerdaLevel.sh" 0.04 23c_tonemapFerwerda0p04 "$@"

#!/usr/bin/env bash
# Ferwerda tone map, world adaptation 1000 cd/m^2 (see tonemapFerwerdaLevel.sh)
exec bash "$(dirname "$0")/tonemapFerwerdaLevel.sh" 1000 23a_tonemapFerwerda1000 "$@"

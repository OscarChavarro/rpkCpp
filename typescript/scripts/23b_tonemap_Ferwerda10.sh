#!/usr/bin/env bash
# Ferwerda tone map, world adaptation 10 cd/m^2 (see tonemapFerwerdaLevel.sh)
exec bash "$(dirname "$0")/tonemapFerwerdaLevel.sh" 10 23b_tonemapFerwerda10 "$@"

#!/bin/bash
# Checks the discontinuity location of doc/discontinuityMeshing.md (step DM4)
# on etc/discontinuityMeshing/squareOccluder.mgf, whose shadow boundaries are
# known in closed form: the segments written by
# --discontinuity-meshing-segments-output must be the ones of
# etc/discontinuityMeshing/squareOccluder.segments, to 1e-6, at 1 thread
# and at every online processor.
#
#   scripts/discontinuityMeshingSegments.sh
source "$(dirname "$0")/renderpark_env.sh"

scene="${PROJECT_DIR}/../etc/discontinuityMeshing/squareOccluder.mgf"
expected="${PROJECT_DIR}/../etc/discontinuityMeshing/squareOccluder.segments"
work=$(mktemp -d)
trap 'rm -rf "${work}"' EXIT

status=0
for threads in 1 0; do
    "${RPK_BIN}" "${scene}" --radiance-method discontinuity-meshing --iterations 1 --threads "${threads}" \
        --discontinuity-meshing-segments-output "${work}/segments.txt" > "${work}/log.txt" 2>&1
    if ! awk 'NR == FNR { if ( $0 !~ /^#/ ) { want[++n] = $0 } next }
              $0 !~ /^#/ { got[++m] = $0 }
              END {
                  if ( n != m ) { print "segments: " m ", expected " n; exit 1 }
                  for ( i = 1; i <= n; i++ ) {
                      split(want[i], a); split(got[i], b)
                      for ( k = 1; k <= 11; k++ ) {
                          d = a[k] - b[k]; if ( d < 0 ) d = -d
                          if ( d > 1e-6 ) { print "segment " i ": " got[i] " expected " want[i]; exit 1 }
                      }
                  }
              }' "${expected}" "${work}/segments.txt"; then
        echo "discontinuityMeshingSegments: FAILED with --threads ${threads}"
        status=1
    fi
done
[ ${status} -eq 0 ] && echo "discontinuityMeshingSegments: PASS"
exit ${status}

#!/bin/bash
# Regression for a discontinuity-crossed receiver and a clustered source.
set -eu
source "$(dirname "$0")/renderpark_env.sh"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for threads in 1 2; do
    "$RPK_BIN" "${PROJECT_DIR}/../etc/discontinuityMeshing/squareOccluder.mgf" \
        --radiance-method discontinuity-meshing --iterations 1 --threads "$threads" \
        --discontinuity-meshing-elements-output "$work/elements-$threads.txt" >"$work/run-$threads.log" 2>&1
done
cmp "$work/elements-1.txt" "$work/elements-2.txt"
python3 "${SCRIPT_DIR}/discontinuityMeshingConvergence.py" "$work/elements-1.txt" >"$work/error.txt"
awk '{ if ($1 < 100 || $2 > 0.02 || $3 > 0.08) exit 1 }' "$work/error.txt"
printf 'discontinuityClusterConvergence: PASS (%s)\n' "$(cat "$work/error.txt")"

# With events disabled this scene keeps cluster links. Check that their gather
# illuminates the floor and gives the same solution at both thread counts.
for threads in 1 2; do
    "$RPK_BIN" "${PROJECT_DIR}/../etc/discontinuityMeshing/squareOccluder.mgf" \
        --radiance-method discontinuity-meshing --discontinuity-meshing-discontinuities none \
        --iterations 1 --threads "$threads" --discontinuity-meshing-elements-output "$work/cluster-$threads.txt" \
        >"$work/cluster-$threads.log" 2>&1
    awk '/^Cluster links:/ { if ($3 > 0) found=1 } END { if (!found) exit 1 }' "$work/cluster-$threads.log"
    awk '$1 == 0 && $2 > 0 { found=1 } END { if (!found) exit 1 }' "$work/cluster-$threads.txt"
done
cmp "$work/cluster-1.txt" "$work/cluster-2.txt"
echo 'discontinuityClusterGather: PASS'

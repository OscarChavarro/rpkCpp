#!/bin/bash
# One discontinuity meshing run of a scene of the corpus under every safety
# net. The results go to output/dmRuns (ignored by git, emptied by clean.sh;
# no golden images are kept for them):
# - scenes 01 to 07 with at most 3 iterations; 08 (soda) with at most 9
#   (owner orders of 2026-12-15 and 2026-12-16);
# - one run at a time (flock);
# - the mcpOsview recorder must run; marks at start and end;
# - systemd-run scope with MemoryMax and no swap, address-space limit
#   (prlimit --as: malloc fails at once instead of thrashing), task limit
#   and timeout;
# - --discontinuity-meshing-memory-limit (exit status 3 when reached).
#
# usage: dmRun.sh SCENE NAME ITERATIONS [rpk options...]
#   SCENE: 01 cube, 02 corridor, 03 hospital, 04 office1, 05 office2,
#          06 office3, 07 classroom, 08 soda
#   env: CAP_GIB, AS_GIB, GUARD_GIB, LIMIT (seconds) override the defaults of
#        the scene; RAYTRACING the --raytracing-method (none by default)
#   outputs: NAME.log, .err, .time, .status (and the images asked for) in
#   output/dmRuns
set -u
if [ "$#" -lt 3 ]; then
    echo "usage: dmRun.sh SCENE NAME ITERATIONS [rpk options...]"; exit 2
fi
number="$1"; name="$2"; iterations="$3"; shift 3
cpp=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
here="$cpp/output/dmRuns"
mkdir -p "$here" || exit 2
etc=$(CDPATH= cd -- "$cpp/../etc" && pwd)
maxIterations=3
ctl=/usr/local/src/mcpOsview/mcp/mcpOsviewCtl.py

# Defaults: cap, address space, guard (GiB), time limit (s)
case "$number" in
    01) scene="$etc/cube.mgf"; defaults=(8 24 6 300)
        view=(--camera-position 4.78 -10.7 8 --camera-focus 4.8 -1 5.62) ;;
    02) scene="$etc/corridor.mgf"; defaults=(8 24 6 600)
        view=(--quarter-circle-divisions-reflectors 18 --no-force-one-sided
              --camera-position -3.66 -5.52 7.2 --camera-focus 0.2 3.47 5.11) ;;
    03) scene="$etc/hospital/hosp.mgf"; defaults=(16 48 12 1200)
        view=(--camera-position 1.1769 -0.045 1.5556 --camera-focus 5.2872 9.0366 0.9494) ;;
    04) scene="$etc/office1/graz.mgf"; defaults=(16 48 12 1200)
        view=(--camera-position 3.7311 -0.011 2.3034 --camera-focus 1.0023 8.9229 -1.113 --no-force-one-sided) ;;
    05) scene="$etc/office2/office2.mgf"; defaults=(16 48 12 1200)
        view=(--camera-position 1.43 5.89 2 --camera-focus 4.11 -3.7 0.7) ;;
    06) scene="$etc/office3/office.mgf"; defaults=(16 48 12 1200)
        view=(--camera-position 2.52 3.59 -0.51 --camera-focus -2.64 1.94 1.63 --camera-up 0 1 0) ;;
    07) scene="$etc/salon/classroom.mgf"; defaults=(16 48 12 1200)
        view=(--camera-position 3.2 12.5 2.3 --camera-focus 4.5 2.9 0.15) ;;
    08) scene="$etc/soda.mgf"; defaults=(24 64 16 1800); maxIterations=9
        view=(--camera-position 0 1 -3 --camera-focus 0 0.5 0 --camera-up 0 1 0) ;;
    *) echo "dmRun: unknown scene $number (01 to 08)"; exit 2 ;;
esac
cap="${CAP_GIB:-${defaults[0]}}"
as="${AS_GIB:-${defaults[1]}}"
guard="${GUARD_GIB:-${defaults[2]}}"
limit="${LIMIT:-${defaults[3]}}"

for a in "$@"; do
    case "$a" in *.mgf|--iterations) echo "dmRun: refusing option $a"; exit 2 ;; esac
done
# Lights: one segment per quarter circle in every scene, so that a curved
# lamp (the spheres of soda) has few facets and stays under the luminaire
# limit of the source polygons (SourcePolygonBuilder::
# MAXIMUM_POLYGONS_PER_LUMINAIRE); with the default of 4 the lamps of soda
# cast no discontinuities. The reader keeps the power the lights have with
# the reflectors' divisions, and the reflectors keep the divisions of the
# corpus scene. An explicit option takes precedence.
explicit=false
for a in "$@"; do
    [ "$a" = "--quarter-circle-divisions-lights" ] && explicit=true
done
if [ "$explicit" = false ]; then
    view+=(--quarter-circle-divisions-lights 1)
fi
if ! [[ "$iterations" =~ ^[0-9]+$ ]] || [ "$iterations" -lt 1 ] || [ "$iterations" -gt "$maxIterations" ]; then
    echo "dmRun: iterations of scene $number must be 1 to $maxIterations"; exit 2
fi
if [ "$cap" -gt 32 ] || [ "$as" -gt 96 ] || [ "$guard" -ge "$cap" ]; then
    echo "dmRun: caps too large, or guard not below the cap"; exit 2
fi

exec 9>"$here/.lock"
flock -n 9 || { echo "dmRun: another run is active"; exit 2; }

"$ctl" status | grep -q 'recorder: running' || "$ctl" start >/dev/null || { echo "dmRun: no recorder"; exit 2; }

export LD_LIBRARY_PATH="$cpp/build/vitral/lib:$cpp/rpkBase/build:$cpp/rpkOpenGL1/build:$cpp/rpkVulkan/build"
RPK_BIN="$cpp/testsuite/ApplicationCases/RenderparkApplication/build/rpk"
out="$here/$name"
cd "$here" || exit 2
"$ctl" mark "start scene $number $name: $iterations iterations, cap ${cap}G guard ${guard}G $*" >/dev/null
/usr/bin/time -v -o "$out.time" \
    systemd-run --user --scope -q -p MemoryMax=${cap}G -p MemorySwapMax=0 -p TasksMax=512 \
    prlimit --as=$((as * 1024 * 1024 * 1024)) \
    timeout --signal=TERM --kill-after=10s "$limit" \
    ${WRAP:-} "$RPK_BIN" "$scene" --raytracing-method "${RAYTRACING:-none}" --radiance-method discontinuity-meshing \
        "${view[@]}" --save-last-only \
        --iterations "$iterations" --discontinuity-meshing-memory-limit "$guard" "$@" \
    >"$out.log" 2>"$out.err"
status=$?
echo "$status" >"$out.status"
"$ctl" mark "end scene $number $name: exit $status" >/dev/null
printf "%s exit=%s elapsed=%s user=%s sys=%s maxRSS=%s MiB\n" "$name" "$status" \
    "$(grep 'Elapsed (wall' "$out.time" | awk '{print $NF}')" \
    "$(grep 'User time' "$out.time" | awk '{print $NF}')" \
    "$(grep 'System time' "$out.time" | awk '{print $NF}')" \
    "$(( $(grep 'Maximum resident' "$out.time" | awk '{print $NF}') / 1024 ))"
exit "$status"

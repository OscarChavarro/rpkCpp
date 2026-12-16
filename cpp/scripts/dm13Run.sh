#!/bin/bash
# DM13 measurement queue (doc/discontinuityMeshing.md). One 72-thread run at a
# time, each inside its own cgroup scope with a kernel-enforced memory limit
# and no swap: the workstation freezes, without any out-of-memory message,
# when its RAM is exhausted ("DM13 memory investigation"), and neither
# `ulimit -v` nor a sampling supervisor prevents it. A run that reaches the
# limit is killed by the kernel alone; its status (137) is recorded and the
# queue goes on. Besides, every run has an address-space limit (prlimit
# --as, the memory limit plus 16 GiB: an allocation past it fails at once)
# and the discontinuity meshing runs stop by themselves at three quarters of
# the memory limit (--discontinuity-meshing-memory-limit, exit status 3).
#
# Owner order 2026-12-15: after five machine freezes, scenes 03 to 08 are
# refused until further notice, and the default queue is the cube alone.
#
# Environment (all optional):
#   DM13_RUN_DIR     output directory (default output/dm13-<UTC time>)
#   DM13_SCENES      scenes to run (default "01"; only 01 and 02 accepted)
#   DM13_MODES       methods to run (default "galerkin level1 level2")
#   DM13_MEMORY_GIB  memory limit per run in GiB (default 64, at most 150)
#   DM13_TIMEOUT     time limit per run in seconds (default 900)
#   DM13_EXTRA       extra options for the discontinuity meshing runs, such
#                    as "--discontinuity-meshing-local-pass none"
set -u
source "$(dirname "$0")/renderpark_env.sh"
memory=${DM13_MEMORY_GIB:-64}
limit=${DM13_TIMEOUT:-900}
if ! [[ "$memory" =~ ^[0-9]+$ ]] || [ "$memory" -lt 1 ] || [ "$memory" -gt 150 ]; then
    echo "dm13Run.sh: DM13_MEMORY_GIB must be an integer from 1 to 150" >&2
    exit 2
fi
if ! systemd-run --user --scope -q -p MemoryMax=64M -p MemorySwapMax=0 true; then
    echo "dm13Run.sh: cannot create a memory-limited cgroup scope; not running" >&2
    exit 2
fi
run_dir="${DM13_RUN_DIR:-${PROJECT_DIR}/output/dm13-$(date -u '+%Y%m%dT%H%M%SZ')}"
mkdir -p "$run_dir" || exit 1
etc_dir="${PROJECT_DIR}/../etc"
read -r -a extra <<< "${DM13_EXTRA:-}"
scenes="${DM13_SCENES:-01}"
for scene in $scenes; do
    case "$scene" in
        01|02) ;;
        *) echo "dm13Run.sh: scene $scene refused (owner order 2026-12-15: only 01 and 02)" >&2; exit 2 ;;
    esac
done
addressSpace=$(( (memory + 16) * 1024 * 1024 * 1024 ))
guardGib=$(( memory * 3 / 4 ))

# Linux-only interposer that prints the solver's local-pass time
timer="$run_dir/dm13LocalTimer.so"
"${CXX:-c++}" -shared -fPIC -O2 -o "$timer" "${SCRIPT_DIR}/dm13LocalTimer.cpp" -ldl || exit 1

{
    printf 'started_utc %s\n' "$(date -u '+%Y-%m-%dT%H:%M:%SZ')"
    printf 'revision %s%s\n' "$(git -C "$PROJECT_DIR" rev-parse HEAD)" \
        "$(git -C "$PROJECT_DIR" diff --quiet HEAD -- . && echo '' || echo ' (modified)')"
    printf 'memory_gib %s\ntimeout_s %s\nextra %s\n' "$memory" "$limit" "${DM13_EXTRA:-}"
} > "$run_dir/queue.status"

for scene in $scenes; do
    sceneOptions=()
    case "$scene" in
        01) input="$etc_dir/cube.mgf"; iterations=11; camera=(--camera-position 4.78 -10.7 8 --camera-focus 4.8 -1 5.62) ;;
        02) input="$etc_dir/corridor.mgf"; iterations=21; camera=(--camera-position -3.66 -5.52 7.2 --camera-focus 0.2 3.47 5.11); sceneOptions=(--quarter-circle-divisions-lights 18 --quarter-circle-divisions-reflectors 18 --no-force-one-sided) ;;
        03) input="$etc_dir/hospital/hosp.mgf"; iterations=11; camera=(--camera-position 1.1769 -0.045 1.5556 --camera-focus 5.2872 9.0366 0.9494) ;;
        04) input="$etc_dir/office1/graz.mgf"; iterations=11; camera=(--camera-position 3.7311 -0.011 2.3034 --camera-focus 1.0023 8.9229 -1.113); sceneOptions=(--no-force-one-sided) ;;
        05) input="$etc_dir/office2/office2.mgf"; iterations=11; camera=(--camera-position 1.43 5.89 2 --camera-focus 4.11 -3.7 0.7) ;;
        06) input="$etc_dir/office3/office.mgf"; iterations=11; camera=(--camera-position 2.52 3.59 -0.51 --camera-focus -2.64 1.94 1.63 --camera-up 0 1 0) ;;
        07) input="$etc_dir/salon/classroom.mgf"; iterations=11; camera=(--camera-position 3.2 12.5 2.3 --camera-focus 4.5 2.9 0.15) ;;
        08) input="$etc_dir/soda.mgf"; iterations=11; camera=(--camera-position 0 1 -3 --camera-focus 0 0.5 0 --camera-up 0 1 0) ;;
        *) echo "dm13Run.sh: unknown scene $scene" >&2; continue ;;
    esac
    for mode in ${DM13_MODES:-galerkin level1 level2}; do
        prefix="$run_dir/${scene}_${mode}"
        preload=()
        case "$mode" in
            galerkin) method=(--radiance-method galerkin --galerkin-iteration-method parallel-jacobi) ;;
            level[0-9]*)
                method=(--radiance-method discontinuity-meshing --discontinuity-meshing-source-levels "${mode#level}"
                    --discontinuity-meshing-memory-limit "$guardGib" "${extra[@]}")
                preload=("LD_PRELOAD=$timer") ;;
            *) echo "dm13Run.sh: unknown mode $mode" >&2; continue ;;
        esac
        printf 'running %s %s\n' "$scene" "$mode" >> "$run_dir/queue.status"
        /usr/bin/time -o "$prefix.time" -f 'user %U\nsystem %S\nelapsed %e\nmaxRssKb %M\nexitStatus %x' \
            systemd-run --user --scope -q -p MemoryMax="${memory}G" -p MemorySwapMax=0 \
            prlimit --as="$addressSpace" \
            timeout --signal=TERM --kill-after=10s "$limit" \
            env "${preload[@]}" "$RPK_BIN" "$input" \
            --raytracing-method none --iterations "$iterations" --threads 72 \
            "${method[@]}" "${camera[@]}" "${sceneOptions[@]}" \
            --save-last-only --radiance-image-output "$prefix.png" \
            > "$prefix.log" 2> "$prefix.err"
        status=$?
        printf '%s\n' "$status" > "$prefix.status"
        if [ "$status" -eq 0 ] && [ "$mode" != galerkin ] && [ -f "$run_dir/${scene}_galerkin.png" ]; then
            compare -metric RMSE "$run_dir/${scene}_galerkin.png" "$prefix.png" null: > "$prefix.rmse" 2>&1
        fi
        printf 'finished %s %s status %s\n' "$scene" "$mode" "$status" >> "$run_dir/queue.status"
    done
done
printf 'completed_utc %s\n' "$(date -u '+%Y-%m-%dT%H:%M:%SZ')" >> "$run_dir/queue.status"

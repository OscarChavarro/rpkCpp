#!/bin/bash
# Runs the test scenes of runAllParallel.sh with their images computed on the
# GPU (rpk --gpu, doc/vulkan.md), one after the other, and returns when the
# last one ends:
#   time scripts/runAllGpuVulkan.sh
# What goes to the GPU depends on the scene:
# - Ray tracers and ray casters (10 to 14, 17: a --raytracing-method) run that
#   method on the GPU. Their radiance method runs on the CPU, except for the
#   Galerkin one.
# - Radiosity solutions (01 to 08, 15, 21 to 24: --raytracing-method none) are
#   solved on the GPU, which makes their image by ray casting, in place of the
#   one of --radiance-image-output. With --gpu-precision double it is the same image,
#   except for pixels on the edges of the faces in some scenes.
# The Galerkin runs that iterate with Jacobi use parallel-jacobi with
# --threads N, as in runAllParallel.sh. The GPU does not have Gauss-Seidel,
# Southwell nor importance: these runs (01 cubeGaussSiedel and cubeSouthwell,
# 15) use --gpu-stages raytracing, so their solution is the one of the CPU.
#
# Options:
#   --gpu-precision single|double  default single, the one of rpk; double computes as
#                                  the CPU, for validation, and is slower
#   --gpu-method gpu-compute|rtx   default rtx; both give the same images
#   --gpu-device INDEX|NAME        default: the best device
#   --threads N                    CPU threads of the Galerkin solver; default
#                                  $RPK_THREADS, or the online processors
# The other arguments select scenes by image or script name, as in
# runAllParallel.sh; with none, every scene runs, 08 soda included.
#
# Images and logs go to output/gpu/, so those of the CPU in output/ are kept.
# Scenes 12, 13, 14 and 17 draw other random numbers than the serial CPU: they
# agree with the golden images only in distribution (scripts/testVulkan.py is
# the image gate). A run fails when rpk does or when it writes no image; there
# is no fallback to the CPU. The exit status is 0 only when every run succeeded.

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$SCRIPT_DIR/.." || exit 1

threads="${RPK_THREADS:-$(nproc)}"
precision=single
method=rtx
device=""
while [ $# -gt 0 ]; do
    case "$1" in
        --threads|--gpu-precision|--gpu-method|--gpu-device)
            if [ $# -lt 2 ]; then echo "Missing value for $1" >&2; exit 2; fi
            case "$1" in
                --threads) threads="$2" ;;
                --gpu-precision) precision="$2" ;;
                --gpu-method) method="$2" ;;
                --gpu-device) device="$2" ;;
            esac
            shift 2 ;;
        --) shift; break ;;
        -*) echo "Unknown option: $1" >&2; exit 2 ;;
        *) break ;;
    esac
done
case "$threads" in ''|*[!0-9]*|0) echo "Threads must be a positive integer" >&2; exit 2 ;; esac
case "$precision" in single|double) ;; *) echo "Unknown precision: $precision" >&2; exit 2 ;; esac
case "$method" in gpu-compute|rtx) ;; *) echo "Unknown GPU method: $method" >&2; exit 2 ;; esac

mkdir -p output/gpu

export RPK_GPU_PROGRAM="${RPK_BIN:-$(pwd)/testsuite/ApplicationCases/RenderparkApplication/build/rpk}"
export RPK_GPU_THREADS="$threads" RPK_GPU_PRECISION="$precision" RPK_GPU_METHOD="$method" RPK_GPU_DEVICE="$device"

# The program as seen by the scene scripts: the real one, with its arguments
# changed to compute the image on the GPU and write it in output/gpu/
wrapper="$(pwd)/output/gpu/gpuRpk.sh"
cat > "$wrapper" <<'EOF'
#!/bin/bash
galerkin=0
jacobi=1
stages=all
arguments=()
previous=""
for argument in "$@"; do
    case "$previous" in
        --raytracing-method)
            if [ "$argument" = "none" ]; then argument="ray-casting"; fi ;;
        --radiance-method)
            if [ "$argument" = "galerkin" ]; then galerkin=1; fi ;;
        --galerkin-iteration-method)
            case "$argument" in
                jacobi|parallel-jacobi) jacobi=1 ;;
                *) jacobi=0; stages=raytracing ;;
            esac ;;
        --raytracing-image-output)
            argument="./output/gpu/$(basename "$argument")" ;;
    esac
    if [ "$argument" = "--galerkin-importance" ]; then stages=raytracing; fi
    if [ "$argument" = "--radiance-image-output" ]; then
        argument="--raytracing-image-output"
    fi
    arguments+=("$argument")
    previous="$argument"
done
if [ $galerkin -eq 1 ] && [ $jacobi -eq 1 ]; then
    arguments+=(--galerkin-iteration-method parallel-jacobi --threads "$RPK_GPU_THREADS")
fi
arguments+=(--gpu --gpu-stages "$stages" --gpu-precision "$RPK_GPU_PRECISION" --gpu-method "$RPK_GPU_METHOD")
if [ -n "$RPK_GPU_DEVICE" ]; then
    arguments+=(--gpu-device "$RPK_GPU_DEVICE")
fi
exec "$RPK_GPU_PROGRAM" "${arguments[@]}"
EOF
chmod +x "$wrapper"

export RPK_BIN="$wrapper"

. "$SCRIPT_DIR/corpus.sh"

# Every scene in the order of its number, or the ones named as arguments, kept
# in that same order
all_scenes=$(printf '%s\n%s\n' "$CORPUS_TABLE" "$OPTIONAL_TABLE" | sort -s -t'_' -k1,1n)
if [ $# -eq 0 ]; then
    selection="$all_scenes"
else
    selection=$(echo "$all_scenes" | awk -F'|' -v names="$*" '
        BEGIN { n = split(names, wanted, " ") }
        { for ( i = 1; i <= n; i++ ) if ( $1 == wanted[i] || $2 == wanted[i] ) { print; next } }')
fi
if [ -z "$selection" ]; then
    echo "No scene matches: $*"
    exit 2
fi

echo "GPU: $method, $precision precision; Galerkin solver with $threads CPU threads"
failures=0
for line in $selection; do
    image=$(echo "$line" | cut -d'|' -f1)
    script=$(echo "$line" | cut -d'|' -f2)
    log=gpu/$(echo "$line" | cut -d'|' -f3)
    # A run that crashes must not leave the previous run's results to be compared
    rm -f "output/gpu/$image.png" "output/$log.log" "output/$log.err" "output/$log.status" "output/$log.time"
    start=$(date +%s.%N)
    corpusRunEntry "$SCRIPT_DIR" "$script" "$log"
    status=$?
    end=$(date +%s.%N)
    if [ $status -eq 0 ] && [ ! -s "output/gpu/$image.png" ]; then
        echo "No image written: output/gpu/$image.png" >> "output/$log.err"
        status=1
        echo "$status" > "output/$log.status"
    fi
    # The net time of the ray tracing on the device, without the radiance method
    traced=$(sed -n 's/.*(Vulkan[^)]*): net ray tracing time \([0-9.]*\) secs.*/\1/p' "output/$log.log" | tail -1)
    printf '%-40s status %d  %8.2f s  GPU %8s s\n' "$image" "$status" \
        "$(awk -v s="$start" -v e="$end" 'BEGIN { print e - s }')" "${traced:--}"
    if [ $status -ne 0 ]; then
        echo "    see output/$log.log and output/$log.err"
        failures=$((failures + 1))
    fi
done

if [ $failures -ne 0 ]; then
    echo "$failures run(s) failed"
    exit 1
fi
exit 0

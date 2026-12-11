#!/bin/bash
# Runs the test scenes one after the other, in the order of their number, and
# returns when the last one ends, so the whole suite can be timed:
#   time scripts/runAllParallel.sh
# Each run is blocking, but uses the machine in parallel: the Galerkin runs
# that iterate with Jacobi (given with --galerkin-iteration-method jacobi, or
# by default) run with --galerkin-iteration-method parallel-jacobi --threads N,
# N being $RPK_THREADS or, by default, the number of online processors (nproc),
# as in C++. Gauss-Seidel and Southwell runs, and the runs of other methods,
# are unchanged. Random walk with stochastic raytracing receives the same
# worker count for its final image.
# Parallel Jacobi gives the serial result bit for bit, so the outputs, in
# output/ as with runAll.sh, are checked against the same references
# (scripts/testReviewResults.sh). Parallel Random Walk uses a different random
# sequence from the serial reference.
# Options: --threads N and --cpu-groups "LIST;LIST" (round-robin per scene).
# Each LIST is a taskset CPU list, for example "0-17;18-35".
# Arguments select corpus entries by image or script name, as in runCorpus.sh;
# with none, every scene runs, the ones outside the corpus (08 soda) included.
# The exit status is 0 only when every run succeeded.
#
# Java: the scene scripts start the program as "${RPK_GRADLE}" -q <task>
# --args "<program arguments>", RPK_GRADLE being scripts/runJava.sh once
# corpusPrepare.sh ran; the wrapper below takes its place (RPK_RUN_WRAPPER)
# and passes runJava.sh the program arguments with the applicable parallel
# options appended (the last option wins). Only one JVM runs at a time; its
# heap is bounded by JDK_JAVA_OPTIONS, -Xmx32g unless given.

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$SCRIPT_DIR/.." || exit 1
mkdir -p output

threads="${RPK_THREADS:-$(nproc)}"
. "$SCRIPT_DIR/../../scripts/parallelAffinity.sh"
rpk_parallel_options "$@" || exit $?
set -- "${RPK_PARALLEL_ARGS[@]}"
program="$SCRIPT_DIR/runJava.sh"

wrapper="$(pwd)/output/parallelJacobiRpk.sh"
cat > "$wrapper" <<WRAPPER
#!/bin/bash
. "$SCRIPT_DIR/../../scripts/parallelAffinity.sh"
set -f
while [ \$# -gt 0 ] && [ "\$1" != "--args" ]; do
    shift
done
shift
arguments="\$1"
galerkin=0
jacobi=1
random_walk=0
stochastic=0
previous=""
for argument in \$arguments; do
    if [ "\$previous" = "--radiance-method" ] && [ "\$argument" = "galerkin" ]; then
        galerkin=1
    fi
    if [ "\$previous" = "--galerkin-iteration-method" ]; then
        case "\$argument" in
            jacobi|parallel-jacobi) jacobi=1 ;;
            *) jacobi=0 ;;
        esac
    fi
    if [ "\$previous" = "--radiance-method" ] && [ "\$argument" = "random-walk" ]; then
        random_walk=1
    fi
    if [ "\$previous" = "--raytracing-method" ] && [ "\$argument" = "stochastic-raytracing" ]; then
        stochastic=1
    fi
    previous="\$argument"
done
if [ \$galerkin -eq 1 ] && [ \$jacobi -eq 1 ]; then
    rpk_parallel_exec "$program" --args "\$arguments --galerkin-iteration-method parallel-jacobi --threads $threads"
fi
if [ \$random_walk -eq 1 ] && [ \$stochastic -eq 1 ]; then
    rpk_parallel_exec "$program" --args "\$arguments --threads $threads"
fi
rpk_parallel_exec "$program" --args "\$arguments"
WRAPPER
chmod +x "$wrapper"

export RPK_RUN_WRAPPER="$wrapper"

. "$SCRIPT_DIR/corpus.sh"
# Built once here; the scene scripts then start the JVM through the wrapper
if [ -f "$SCRIPT_DIR/corpusPrepare.sh" ]; then
    . "$SCRIPT_DIR/corpusPrepare.sh" || exit 1
fi
export JDK_JAVA_OPTIONS="${JDK_JAVA_OPTIONS:--Xmx32g}"

# Every scene in the order of its number: the corpus table and the scenes
# outside it, or the ones named as arguments, kept in that same order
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

failures=0
for line in $selection; do
    image=$(echo "$line" | cut -d'|' -f1)
    script=$(echo "$line" | cut -d'|' -f2)
    log=$(echo "$line" | cut -d'|' -f3)
    # A run that crashes must not leave the previous run's results to be compared
    rm -f "output/$image.png" "output/$log.log" "output/$log.err" "output/$log.status" "output/$log.time"
    start=$(date +%s.%N)
    corpusRunEntry "$SCRIPT_DIR" "$script" "$log"
    status=$?
    end=$(date +%s.%N)
    printf '%-40s status %d  %8.2f s\n' "$image" "$status" "$(awk -v s="$start" -v e="$end" 'BEGIN { print e - s }')"
    if [ $status -ne 0 ]; then
        failures=$((failures + 1))
    fi
done

if [ $failures -ne 0 ]; then
    echo "$failures run(s) failed"
    exit 1
fi
exit 0

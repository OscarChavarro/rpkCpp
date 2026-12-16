#!/bin/sh
# Image gate of the test corpus. Run from typescript/ after scripts/runCorpus.sh.
#
#   testReviewResults.sh [image ...]
#
# Every output must equal the golden image of the cpp port,
# ../cpp/etc/goldenImagesForTests/<image>.png (compare -metric AE = 0).
# Golden images are only captured in the cpp port. The TypeScript images
# that were pixel-identical to the cpp ones were removed on 2026-12-16; the
# ones left in etc/goldenImagesForTests differed from the cpp images then
# (recorded before decision D6 of doc/mgfPlan.md and the tone mapping fixes)
# and wait for a run of this corpus: an output that differs from the cpp
# golden image but equals the image left here is reported as a match with
# the port reference, and that reference is to be removed once the output
# equals the cpp golden image.
#
# Images may be selected by image or script name; the default is the whole
# corpus plus the scenes outside it (corpus.sh OPTIONAL_TABLE) whose run has
# finished, as output/<log>.status shows; an unfinished one is reported as
# NOT COMPARED, a failed run as a failure. Difference images of failed
# comparisons go to output/diff/.
# Parallel Random Walk case 13 uses a different random sequence: its image is
# compared with compare -metric RMSE after reducing both images to 50%, and
# must stay within parallel_random_walk_bound.

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
. "$SCRIPT_DIR/corpus.sh"

golden_dir="../cpp/etc/goldenImagesForTests"
port_golden_dir="etc/goldenImagesForTests"
diff_dir="output/diff"
parallel_random_walk_bound="0.006"

isParallelRandomWalk() {
    [ "$1" = "13_floorStochasticRaytracingRandomWalk" ] &&
        grep -Eq '^Tracing Random Walk final image with [0-9]+ workers$' output/13.err 2>/dev/null
}

case "${1:-}" in
    --*) echo "Unknown option $1"; exit 2 ;;
esac

if ! command -v compare >/dev/null 2>&1; then
    echo "*** TEST ERROR! *** ImageMagick 'compare' is not installed"
    exit 2
fi

selection=$(corpusSelect "$@")
# With no image named, the finished scenes outside the corpus are checked too
if [ $# -eq 0 ]; then
    selection=$(printf '%s\n%s\n' "$selection" "$OPTIONAL_TABLE")
fi
if [ -z "$selection" ]; then
    echo "No corpus entry matches: $*"
    exit 2
fi

failures=0
fail() {
    echo "FAIL: $*"
    failures=$((failures + 1))
}

# Prints the metric value compare reports; for RMSE the normalized value
# in parentheses. Returns compare's exit status (2 means error).
runCompare() {
    metric="$1"
    first="$2"
    second="$3"
    target="$4"
    result=$(compare -metric "$metric" "$first" "$second" "$target" 2>&1)
    status=$?
    if [ "$metric" = "RMSE" ]; then
        result=$(echo "$result" | sed -n 's/.*(\(.*\)).*/\1/p')
    fi
    echo "$result"
    return $status
}

checkImage() {
    image="$1"
    output="output/$image.png"
    golden="$golden_dir/$image.png"

    if [ ! -f "$output" ]; then
        fail "$image: missing output $output"
        return
    fi
    if [ ! -f "$golden" ]; then
        fail "$image: missing golden image $golden"
        return
    fi

    if isParallelRandomWalk "$image"; then
        result=$(compare -metric RMSE \( "$golden" -resize 50% \) \( "$output" -resize 50% \) null: 2>&1)
        status=$?
        rmse=$(echo "$result" | sed -n 's/.*(\(.*\)).*/\1/p')
        if [ "$status" -eq 2 ] || [ -z "$rmse" ]; then
            fail "$image: compare error against golden image"
            return
        fi
        if awk -v r="$rmse" -v b="$parallel_random_walk_bound" 'BEGIN { exit !(r + 0 > b + 0) }'; then
            mkdir -p "$diff_dir"
            compare \( "$golden" -resize 50% \) \( "$output" -resize 50% \) "$diff_dir/${image}_vs_golden.png" 2>/dev/null
            fail "$image: RMSE $rmse (50% size) above bound $parallel_random_walk_bound (difference: $diff_dir/${image}_vs_golden.png)"
            return
        fi
        echo "MATCH: $image RMSE $rmse (parallel Random Walk, 50% size, bound $parallel_random_walk_bound)"
        return
    fi

    ae=$(runCompare AE "$golden" "$output" null:)
    status=$?
    if [ $status -eq 2 ]; then
        fail "$image: compare error: $ae"
        return
    fi
    if [ $status -ne 0 ] && [ -f "$port_golden_dir/$image.png" ] &&
        [ "$(runCompare AE "$port_golden_dir/$image.png" "$output" null:)" = "0" ]; then
        echo "MATCH: $image with the port reference $port_golden_dir/$image.png (AE=$ae against the cpp golden image)"
        return
    fi
    if [ $status -ne 0 ]; then
        mkdir -p "$diff_dir"
        compare "$golden" "$output" "$diff_dir/${image}_vs_golden.png" 2>/dev/null
        rmse=$(runCompare RMSE "$golden" "$output" null:)
        fail "$image: AE=$ae RMSE=$rmse against golden image (difference: $diff_dir/${image}_vs_golden.png)"
        return
    fi
    echo "MATCH: $image"
}

# A scene outside the corpus is compared only once its run has finished
optionalReady() {
    image="$1"
    log="$2"
    if [ ! -f "output/$log.status" ]; then
        echo "NOT COMPARED: $image: its run has not finished (no output/$log.status); this scene was not compared"
        return 1
    fi
    if [ "$(cat "output/$log.status")" != "0" ]; then
        fail "$image: its run ended with exit status $(cat "output/$log.status") (see output/$log.err)"
        return 1
    fi
    return 0
}

for line in $selection; do
    image=$(echo "$line" | cut -d'|' -f1)
    log=$(echo "$line" | cut -d'|' -f3)
    if isOptional "$line" && ! optionalReady "$image" "$log"; then
        continue
    fi
    checkImage "$image"
done

if [ "$failures" -eq 0 ]; then
    echo "TEST PASS"
    exit 0
fi

echo "*** TEST ERROR! *** $failures failure(s)"
exit 1

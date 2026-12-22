#!/bin/bash
# Trace gate of the MGF reader (doc/mgfPortsPlan.md, gate G-trace): every call
# the reader makes on its scene builder, with doubles in hexadecimal as C's
# %a, written by testsuite/MgfReaderTrace, so that its output compares byte
# for byte with the C++ port's (cpp/scripts/mgfTrace.sh).
#
#   mgfTrace.sh --record <dir>      trace every scene with the Java build of
#                                   this folder (a MGF_TRACE_CLASSPATH set
#                                   beforehand selects another build) and
#                                   store, per scene, the trace, the
#                                   diagnostics and the exit status
#   mgfTrace.sh --compare <dir>     record into a temporary folder and compare
#                                   it with <dir>, recorded earlier from the
#                                   baseline build (or by the C++ port); exit
#                                   status 1 on any difference
#
# MGF_TRACE_OPTIONS passes options to the trace program (-strict,
# -whiteEfficacy, -notesPhongExponent), to see what a change of results does.
#
# Scenes: etc/mgfOracles/f*.mgf, etc/mgfOracles/e*.mgf and the scenes of the
# image corpus except soda, read through short relative paths from java/, as
# the C++ port reads them from cpp/. The diagnostics (.err) of the Java port
# carry its Logger's report frames, so only the traces and the exit statuses
# compare with the C++ port's.

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROJECT_DIR=$(CDPATH= cd -- "${SCRIPT_DIR}/.." && pwd)
cd "${PROJECT_DIR}" || exit 1
if [ -z "${MGF_TRACE_CLASSPATH:-}" ]; then
    # The runtime classpath takes the jars of base and rpkBase: build them too
    gradle -q :vitral:base:jar :rpkBase:jar :testsuite:MgfReaderTrace:classes || exit 1
    MGF_TRACE_CLASSPATH=$(gradle -q -I "${SCRIPT_DIR}/printRuntimeClasspath.gradle" \
        :testsuite:MgfReaderTrace:printRuntimeClasspath | tail -1) || exit 1
fi
[ -n "${MGF_TRACE_CLASSPATH}" ] || { echo "mgfTrace: no Java runtime classpath" >&2; exit 2; }

CORPUS_SCENES="../etc/cube.mgf ../etc/corridor.mgf ../etc/floor_gloss.mgf
../etc/hospital/hosp.mgf ../etc/office1/graz.mgf ../etc/office2/office2.mgf
../etc/office3/office.mgf ../etc/salon/classroom.mgf ../etc/macbeth.mgf"

usage() {
    echo "usage: $0 --record <dir> | --compare <baseline dir>" >&2
    exit 2
}

record() {
    local out="$1"
    local scene name
    mkdir -p "${out}" || exit 1
    for scene in ../etc/mgfOracles/f*.mgf ../etc/mgfOracles/e*.mgf ${CORPUS_SCENES}; do
        name=$(echo "${scene#../etc/}" | tr '/' '_')
        name="${name%.mgf}"
        # shellcheck disable=SC2086
        timeout 600 java -Xmx8g -cp "${MGF_TRACE_CLASSPATH}" vsdk.toolkit.mgfReaderTrace.MgfReaderTrace \
            ${MGF_TRACE_OPTIONS} "${scene}" > "${out}/${name}.trace" 2> "${out}/${name}.err"
        echo "$?" > "${out}/${name}.status"
    done
}

compare() {
    local baseline="$1"
    local current failures file name kind
    [ -d "${baseline}" ] || { echo "mgfTrace: no baseline folder ${baseline}" >&2; exit 2; }
    current=$(mktemp -d "${TMPDIR:-/tmp}/mgfTrace.XXXXXX")
    record "${current}"
    failures=0
    for file in "${baseline}"/*.status; do
        name=$(basename "${file}" .status)
        for kind in status err trace; do
            if ! cmp -s "${baseline}/${name}.${kind}" "${current}/${name}.${kind}"; then
                echo "DIFFERS ${kind}: ${name}"
                diff "${baseline}/${name}.${kind}" "${current}/${name}.${kind}" | head -6
                failures=$((failures + 1))
            fi
        done
    done
    for file in "${current}"/*.status; do
        name=$(basename "${file}" .status)
        [ -f "${baseline}/${name}.status" ] || echo "NEW scene (not in baseline): ${name}"
    done
    if [ "${failures}" -eq 0 ]; then
        echo "mgfTrace: $(ls "${baseline}"/*.status | wc -l) scenes identical to ${baseline}"
        rm -rf "${current}"
        exit 0
    fi
    echo "mgfTrace: ${failures} differences; current outputs kept in ${current}"
    exit 1
}

[ $# -eq 2 ] || usage
case "$1" in
    --record) record "$2" ;;
    --compare) compare "$2" ;;
    *) usage ;;
esac

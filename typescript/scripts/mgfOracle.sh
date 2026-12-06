#!/bin/bash
# Differential oracle of the MGF reader (doc/rpkMgfSeparationPlan.md, gates
# G-model and G-errors).
#
#   mgfOracle.sh --record <dir>      read every oracle scene with the TypeScript
#                                    build of this folder (npm run build first;
#                                    RPK_TS_ROOT selects the folder of another
#                                    build) and store, per scene,
#                                    the scene build file (-obf), the exit
#                                    status and the messages without timings,
#                                    and the messages of reading that build
#                                    file back (.bin input), which must equal
#                                    the messages of reading the MGF file
#                                    except the reader's own
#   mgfOracle.sh --compare <dir>     record into a temporary folder and compare
#                                    it with <dir>, recorded earlier from the
#                                    baseline build; exit status 1 on any
#                                    difference
#
# Scenes: etc/mgfOracles/f*.mgf (fixtures), etc/mgfOracles/e*.mgf (one faulty
# line each) and the MGF corpus scenes except soda. Run from any folder: the
# scenes are read through short relative paths from typescript/, as the corpus
# does. One Node process at a time.

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROJECT_DIR=$(CDPATH= cd -- "${SCRIPT_DIR}/.." && pwd)
cd "${PROJECT_DIR}" || exit 1
RPK_TS_BUILD_ROOT="${RPK_TS_ROOT:-${PROJECT_DIR}}"
RPK_TS_ENTRY="${RPK_TS_BUILD_ROOT}/testsuite/ApplicationCases/RenderparkApplication/dist/vsdk/toolkit/app/Main.js"
[ -f "${RPK_TS_ENTRY}" ] || { echo "mgfOracle: no build at ${RPK_TS_ENTRY} (npm run build)" >&2; exit 2; }
RPK_NODE=(node --max-old-space-size=16384 "${RPK_TS_ENTRY}")

CORPUS_SCENES="../etc/cube.mgf ../etc/corridor.mgf ../etc/floor_gloss.mgf
../etc/hospital/hosp.mgf ../etc/office1/graz.mgf ../etc/office2/office2.mgf
../etc/office3/office.mgf ../etc/salon/classroom.mgf"

usage() {
    echo "usage: $0 --record <dir> | --compare <baseline dir>" >&2
    exit 2
}

# The output goes through a pipe, not straight into a file: with a file, the
# TypeScript port overwrites part of what it wrote before (text is lost, and
# differently on each run). Timing lines are dropped, and the build folder
# and the line:column of the stack frames are masked, so that two builds in
# different folders compare.
runScene() {
    local log="$1" dropped="$2" status
    shift 2
    timeout 600 "${RPK_NODE[@]}" "$@" 2>&1 \
        | grep -v -e 'secs' -e 'took' -e "${dropped}" \
        | sed -e "s|${RPK_TS_BUILD_ROOT}|<build>|g" -e 's|\.js:[0-9]*:[0-9]*|.js|g' \
        > "${log}"
    status=${PIPESTATUS[0]}
    return ${status}
}

record() {
    local out="$1"
    local scene name status
    mkdir -p "${out}" || exit 1
    for scene in ../etc/mgfOracles/f*.mgf ../etc/mgfOracles/e*.mgf ${CORPUS_SCENES}; do
        name=$(echo "${scene#../etc/}" | tr '/' '_')
        name="${name%.mgf}"
        rm -f "${out}/${name}.bin"
        runScene "${out}/${name}.log" '^Exporting' "${scene}" \
            -obf "${out}/${name}.bin" -iterations 0 -radiance-method Galerkin -batch
        status=$?
        echo "${status}" > "${out}/${name}.status"
        if [ -s "${out}/${name}.bin" ]; then
            runScene "${out}/${name}.binlog" '^Reading the scene' "${out}/${name}.bin" \
                -iterations 0 -radiance-method Galerkin -batch
        fi
    done
}

compare() {
    local baseline="$1"
    local current failures file name
    [ -d "${baseline}" ] || { echo "mgfOracle: no baseline folder ${baseline}" >&2; exit 2; }
    current=$(mktemp -d "${TMPDIR:-/tmp}/mgfOracle.XXXXXX")
    record "${current}"
    failures=0
    for file in "${baseline}"/*.status; do
        name=$(basename "${file}" .status)
        if ! cmp -s "${baseline}/${name}.status" "${current}/${name}.status"; then
            echo "DIFFERS status: ${name} ($(cat "${baseline}/${name}.status") -> $(cat "${current}/${name}.status"))"
            failures=$((failures + 1))
        fi
        if [ -f "${baseline}/${name}.bin" ] || [ -f "${current}/${name}.bin" ]; then
            if ! cmp -s "${baseline}/${name}.bin" "${current}/${name}.bin"; then
                echo "DIFFERS model:  ${name}"
                failures=$((failures + 1))
            fi
        fi
        if ! cmp -s "${baseline}/${name}.log" "${current}/${name}.log"; then
            echo "DIFFERS log:    ${name}"
            diff "${baseline}/${name}.log" "${current}/${name}.log" | head -6
            failures=$((failures + 1))
        fi
        if [ -f "${baseline}/${name}.binlog" ] || [ -f "${current}/${name}.binlog" ]; then
            if ! cmp -s "${baseline}/${name}.binlog" "${current}/${name}.binlog"; then
                echo "DIFFERS binlog: ${name}"
                diff "${baseline}/${name}.binlog" "${current}/${name}.binlog" | head -6
                failures=$((failures + 1))
            fi
        fi
    done
    for file in "${current}"/*.status; do
        name=$(basename "${file}" .status)
        [ -f "${baseline}/${name}.status" ] || echo "NEW scene (not in baseline): ${name}"
    done
    if [ "${failures}" -eq 0 ]; then
        echo "mgfOracle: $(ls "${baseline}"/*.status | wc -l) scenes identical to ${baseline}"
        rm -rf "${current}"
        exit 0
    fi
    echo "mgfOracle: ${failures} differences; current outputs kept in ${current}"
    exit 1
}

[ $# -eq 2 ] || usage
case "$1" in
    --record) record "$2" ;;
    --compare) compare "$2" ;;
    *) usage ;;
esac

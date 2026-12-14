#!/bin/bash
# Build and run the focused hierarchy contract test against the current build.
set -eu
source "$(dirname "$0")/renderpark_env.sh"
test_binary=$(mktemp "${TMPDIR:-/tmp}/rpk-cluster-test.XXXXXX")
trap 'rm -f "$test_binary"' EXIT
"${CXX:-c++}" -std=c++11 -I"${PROJECT_DIR}/base/src/main" -I"${PROJECT_DIR}/rpkBase/src/main" \
    "${PROJECT_DIR}/testsuite/DiscontinuityMeshing/ClusterHierarchyTest.cpp" \
    -L"${PROJECT_DIR}/rpkBase/build" -L"${PROJECT_DIR}/base/build" -lrpkBase -lvitral -o "$test_binary"
"$test_binary"

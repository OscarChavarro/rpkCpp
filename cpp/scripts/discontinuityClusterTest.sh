#!/bin/bash
# Build and run the focused hierarchy contract test against the current build.
set -eu
source "$(dirname "$0")/renderpark_env.sh"
test_binary=$(mktemp "${TMPDIR:-/tmp}/rpk-cluster-test.XXXXXX")
trap 'rm -f "$test_binary"' EXIT
vitral_base="${VITRAL_HOME:-$HOME/VITRAL/vitral}/cpp/base"
# libvitral_base.so is built in the shared build tree of the Vitral checkout
"${CXX:-c++}" -std=c++11 -fno-fast-math -ffp-contract=off -I"$vitral_base/src/main" -I"${PROJECT_DIR}/rpkBase/src/main" \
    "${PROJECT_DIR}/testsuite/DiscontinuityMeshing/ClusterHierarchyTest.cpp" \
    -L"${PROJECT_DIR}/rpkBase/build" -L"$vitral_base/build" -lrpkBase -lvitral_base \
    -Wl,-rpath,"${PROJECT_DIR}/rpkBase/build:$vitral_base/build" -o "$test_binary"
"$test_binary"

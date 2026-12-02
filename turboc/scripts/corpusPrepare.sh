#!/bin/sh
# Sourced by runCorpus.sh and runAll.sh: builds the program once before the
# runs (nothing is recompiled when it is up to date), so that they work after
# scripts/clean.sh and never use a program older than the sources. The compiler
# output goes to output/compile.log. When RPK_BIN names another build of the
# program (renderpark_env.sh), that one is run and nothing is built here.
if [ -z "${RPK_BIN:-}" ]; then
    PREPARE_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
    echo "Building rpk (output/compile.log) ..."
    if ! bash "$PREPARE_DIR/compile.sh" > output/compile.log 2>&1; then
        echo "*** BUILD ERROR! *** No scene was run, see output/compile.log:"
        grep -E 'error|Error|\*\*\*' output/compile.log | head -20
        return 1
    fi
fi

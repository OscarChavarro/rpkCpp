#include <cstdio>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfFileIncludeResolver.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReader.h"
#include "vsdk/toolkit/scene/builder/MgfRpkSceneBuilder.h"
#include "MgfTraceSceneBuilder.h"

/**
Reads one MGF scene as RenderPark does and writes the trace of the scene
builder calls on standard output (doc/mgfPlan.md, gate G-trace). The
diagnostics of the reader go to standard error, as in RenderPark.

Options, off by default, show what a change of results would do (M5, M6):
-strict (MgfReaderConfiguration::setStrict), -whiteEfficacy and
-notesPhongExponent (the MgfMaterialConverter options of D6 and D7: the
former default "ed" conversion and the MGF notes' Phong exponent).
*/
int
main(int argc, char **argv) {
    // The reader's defaults: two-sided surfaces allowed, 4 quarter circle
    // divisions, initial material "(default)"
    MgfReaderConfiguration configuration;
    MgfRpkSceneBuilder rpkBuilder(VSDK::EPSILON);
    MgfTraceSceneBuilder traceBuilder(&rpkBuilder, stdout);
    bool whiteEfficacy = false;
    bool notesPhongExponent = false;
    int i = 1;
    for ( ; i < argc - 1; i++ ) {
        const java::String option(argv[i]);
        if ( option.equals(java::String("-strict")) ) {
            configuration.setStrict(true);
        } else if ( option.equals(java::String("-whiteEfficacy")) ) {
            whiteEfficacy = true;
        } else if ( option.equals(java::String("-notesPhongExponent")) ) {
            notesPhongExponent = true;
        } else {
            break;
        }
    }
    if ( argc < 2 || i != argc - 1 ) {
        std::fprintf(stderr, "usage: %s [-strict] [-whiteEfficacy] [-notesPhongExponent] <scene.mgf>\n", argv[0]);
        return 2;
    }
    // Both builders convert: RenderPark's makes the model, the trace's writes it
    rpkBuilder.getMaterialConverter().setEmittanceByColorEfficacy(!whiteEfficacy);
    rpkBuilder.getMaterialConverter().setMgfNotesPhongExponent(notesPhongExponent);
    traceBuilder.getConverter().setEmittanceByColorEfficacy(!whiteEfficacy);
    traceBuilder.getConverter().setMgfNotesPhongExponent(notesPhongExponent);

    const java::String sceneName(argv[argc - 1]);
    MgfFileIncludeResolver files;
    PersistenceElement *scene = files.open(sceneName);
    MgfReader::read(scene, sceneName, &files, configuration, &traceBuilder);
    delete scene;
    return 0;
}

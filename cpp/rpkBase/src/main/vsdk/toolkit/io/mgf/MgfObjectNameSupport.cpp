/**
Hierarchical object names tracking
*/

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/context/TokenValidationContext.h"
#include "vsdk/toolkit/io/mgf/MgfEntityControl.h"
#include "vsdk/toolkit/io/mgf/MgfObjectNameSupport.h"

void
MgfObjectNameSupport::mgfObjectNewSurface(ParseRuntimeContext *context) {
    context->geometryBuildState.sceneBuilder->beginSurface();
    context->inSurface = true;
}

/**
Handle an object entity statement
*/
int
MgfObjectNameSupport::handleObject2Entity(const java::ArrayList<java::String> &av, ParseRuntimeContext *context) {
    const long ac = av.size();
    if ( ac == 1 ) {
        // Just pop top object
        return context->objectHierarchyState.popName();
    }
    if ( ac != 2 ) {
        return ParseErrorContext::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
    }
    if ( !TokenValidationContext::isName(av.get(1)) ) {
        return ParseErrorContext::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
    }
    return context->objectHierarchyState.pushName(av.get(1));
}

void
MgfObjectNameSupport::mgfObjectSurfaceDone(ParseRuntimeContext *context) {
    if ( context->readerContext != nullptr ) {
        const char *head = context->readerContext->inputLine.c_str();
        if ( head[0] == 'o' && head[1] == ' ' ) {
            const java::String tail(&head[2]);
            if ( tail.length() > 0 ) {
                // The line keeps its end of line character
                context->currentObjectName = tail.substring(0, tail.length() - 1);
            }
        }
    }

    if ( context->geometryBuildState.sceneBuilder->endSurface(context->currentObjectName) ) {
        context->currentObjectName = "";
    }
    context->inSurface = false;
}

/**
Reports each object still open at the end of the input as an error, innermost
first, and closes it as an "o" line would: the geometry read is kept, as
after any other error of the input
*/
void
MgfObjectNameSupport::closeObjectsOpenAtEnd(ParseRuntimeContext *context) {
    java::ArrayList<java::String> endOfObject;
    endOfObject.add(java::String("o"));
    while ( context->objectHierarchyState.getNumberOfOpenObjects() > 0 ) {
        const java::String message = java::String::format(
            "Object '%s' is not closed at the end of the file",
            context->objectHierarchyState.getInnermostName().c_str());
        MgfEntityControl::doError(message.c_str(), context);
        MgfObjectNameSupport::handleObjectEntity(endOfObject, context);
    }
}

/**
Handle an object entity statement
*/
int
MgfObjectNameSupport::handleObjectEntity(const java::ArrayList<java::String> &argv, ParseRuntimeContext *context) {
    MgfSceneBuilder *builder = context->geometryBuildState.sceneBuilder;
    if ( argv.size() > 1 ) {
        // Beginning of a new object
        if ( context->inSurface ) {
            MgfObjectNameSupport::mgfObjectSurfaceDone(context);
        }

        if ( !builder->beginObject() ) {
            MgfEntityControl::doError("Objects are nested too deep for this program. Recompile with larger MgfRpkSceneBuilder::MAXIMUM_GEOMETRY_STACK_DEPTH constant", context);
        }

        MgfObjectNameSupport::mgfObjectNewSurface(context);
    } else {
        // End of object definition
        if ( context->inSurface ) {
            MgfObjectNameSupport::mgfObjectSurfaceDone(context);
        }

        const int result = builder->endObject();
        if ( result == MgfSceneBuilder::OBJECT_STACK_UNDERFLOW ) {
            MgfEntityControl::doError("Object stack underflow ... unbalanced 'o' contexts?", context);
        } else if ( result == MgfSceneBuilder::OBJECT_CLOSED_WITH_GEOMETRY ) {
            MgfObjectNameSupport::mgfObjectNewSurface(context);
        }
    }

    return MgfObjectNameSupport::handleObject2Entity(argv, context);
}

void
MgfObjectNameSupport::mgfObjectFreeMemory(ParseRuntimeContext *context) {
    if ( context != nullptr ) {
        context->objectHierarchyState.clear();
    }
}

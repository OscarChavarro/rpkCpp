/**
Hierarchical object names tracking
*/

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTokenValidator.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfEntityControl.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfObjectNameSupport.h"

void
_MgfObjectNameSupport::mgfObjectNewSurface(_MgfReaderState *stateRef) {
    stateRef->getGeometry().getSceneBuilder()->beginSurface();
    stateRef->getGeometry().setInSurface(TRUE);
}

/**
Handle an object entity statement
*/
int
_MgfObjectNameSupport::handleObject2Entity(const ArrayList<String> &av, _MgfReaderState *stateRef) {
    const long ac = av.size();
    if ( ac == 1 ) {
        // Just pop top object
        return stateRef->getObjects().popName();
    }
    if ( ac != 2 ) {
        return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
    }
    if ( !_MgfTokenValidator::isName(av.get(1)) ) {
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
    }
    return stateRef->getObjects().pushName(av.get(1));
}

/**
Ends the current surface, named after the current object name, which is
cleared when the builder keeps the surface
*/
void
_MgfObjectNameSupport::mgfObjectSurfaceDone(_MgfReaderState *stateRef) {
    if ( stateRef->getGeometry().getSceneBuilder()->endSurface(stateRef->getGeometry().getCurrentObjectName()) ) {
        stateRef->getGeometry().setCurrentObjectName("");
    }
    stateRef->getGeometry().setInSurface(FALSE);
}

/**
Reports each object still open at the end of the input as an error, innermost
first, and closes it as an "o" line would: the geometry read is kept, as
after any other error of the input
*/
void
_MgfObjectNameSupport::closeObjectsOpenAtEnd(_MgfReaderState *stateRef) {
    ArrayList<String> endOfObject;
    endOfObject.add(String("o"));
    while ( stateRef->getObjects().getNumberOfOpenObjects() > 0 ) {
        // C++ port note: no String::format: the message is concatenated
        const String message = String("Object '") +
            stateRef->getObjects().getInnermostName() +
            "' is not closed at the end of the file";
        _MgfEntityControl::doError(message.c_str(), stateRef);
        _MgfObjectNameSupport::handleObjectEntity(endOfObject, stateRef);
    }
}

/**
Handle an object entity statement
*/
int
_MgfObjectNameSupport::handleObjectEntity(const ArrayList<String> &argv, _MgfReaderState *stateRef) {
    /// BORROW: result of `_MgfGeometryAssembly::getSceneBuilder`; valid in this function; never
    /// deleted here.
    MgfSceneBuilder *builderRef = stateRef->getGeometry().getSceneBuilder();
    if ( argv.size() > 1 ) {
        // Beginning of a new object. As in RenderPark's reader, its name goes to the
        // surface ended here or, when the builder drops that surface, to the
        // next surface kept
        if ( stateRef->getGeometry().isInSurface() ) {
            stateRef->getGeometry().setCurrentObjectName(argv.get(1));
            _MgfObjectNameSupport::mgfObjectSurfaceDone(stateRef);
        }

        if ( !builderRef->beginObject() ) {
            _MgfEntityControl::doError("Objects are nested too deep for the scene builder", stateRef);
        }

        _MgfObjectNameSupport::mgfObjectNewSurface(stateRef);
    } else {
        // End of object definition
        if ( stateRef->getGeometry().isInSurface() ) {
            _MgfObjectNameSupport::mgfObjectSurfaceDone(stateRef);
        }

        const int result = builderRef->endObject();
        if ( result == MgfSceneBuilder::OBJECT_STACK_UNDERFLOW ) {
            _MgfEntityControl::doError("Object stack underflow ... unbalanced 'o' contexts?", stateRef);
        } else if ( result == MgfSceneBuilder::OBJECT_CLOSED_WITH_GEOMETRY ) {
            _MgfObjectNameSupport::mgfObjectNewSurface(stateRef);
        }
    }

    return _MgfObjectNameSupport::handleObject2Entity(argv, stateRef);
}

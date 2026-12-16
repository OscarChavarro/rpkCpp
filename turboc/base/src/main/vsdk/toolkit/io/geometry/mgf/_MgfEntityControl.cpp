#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfColorEntitySupport.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfMaterialEntitySupport.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfObjectNameSupport.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReader.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformationSupport.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfVertexFaceEntitySupport.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfEntityControl.h"

void
_MgfEntityControl::doError(const char *errmsg, _MgfReaderState *state) {
    // C++ port note: no String::format: the message is concatenated
    Logger::reportMessage("_MgfEntityControl", Logger::ERROR, "", state->getInputs().getCurrent()->getFileName() + " line " + String::valueOf(state->getInputs().getCurrent()->getLineNumber()) + ": " + errmsg);
}

void
_MgfEntityControl::doWarning(const char *errmsg, _MgfReaderState *state) {
    state->warning(errmsg);
}

/**
Pass entity to its handler. Comments and unknown entities are ignored; "ies"
is skipped with a warning
*/
int
_MgfEntityControl::mgfHandle(const ArrayList<String> &arguments, _MgfReaderState *state) {
    switch ( _MgfEntity::number(arguments.get(0)) ) {
        case _MgfEntity::COLOR:
        case _MgfEntity::CXY:
        case _MgfEntity::C_MIX:
            return _MgfColorEntitySupport::handleColorEntity(arguments, state);
        case _MgfEntity::C_SPEC:
        case _MgfEntity::CCT: {
            // A spectrum is converted at once to the xy chromaticity the materials use
            const int status = _MgfColorEntitySupport::handleColorEntity(arguments, state);
            if ( status == MgfError::MGF_OK ) {
                state->getColors().getCurrentColor()->fixColorRepresentation(MgfColor::XY_IS_SET);
            }
            return status;
        }
        case _MgfEntity::MGF_MATERIAL:
        case _MgfEntity::SIDES:
        case _MgfEntity::RD:
        case _MgfEntity::TD:
        case _MgfEntity::ED:
        case _MgfEntity::RS:
        case _MgfEntity::TS:
        case _MgfEntity::IR:
            return _MgfMaterialEntitySupport::handleMaterialEntity(arguments, state);
        case _MgfEntity::VERTEX:
        case _MgfEntity::MGF_POINT:
        case _MgfEntity::MGF_NORMAL:
            return _MgfVertexFaceEntitySupport::handleVertexEntity(arguments, state);
        case _MgfEntity::FACE:
            return _MgfVertexFaceEntitySupport::handleFaceEntity(arguments, state);
        case _MgfEntity::SPHERE:
        case _MgfEntity::TORUS:
        case _MgfEntity::CYLINDER:
        case _MgfEntity::RING:
        case _MgfEntity::CONE:
        case _MgfEntity::PRISM:
            return _MgfVertexFaceEntitySupport::handleSurfaceEntity(arguments, state);
        case _MgfEntity::TRANSFORM:
            return _MgfTransformationSupport::handleTransformationEntity(arguments, state);
        case _MgfEntity::OBJECT:
            return _MgfObjectNameSupport::handleObjectEntity(arguments, state);
        case _MgfEntity::INCLUDE:
            return MgfReader::handleIncludedFile(arguments, state);
        case _MgfEntity::IES:
            _MgfEntityControl::doWarning("ies entity not supported, skipped", state);
            return MgfError::MGF_OK;
        default:
            return MgfError::MGF_OK;
    }
}

/**
Opens the file of an "i" entity, named relative to the file that includes it
*/
int
_MgfEntityControl::mgfOpen(const String &includedName, _MgfReaderState *state) {
    String fileName = includedName;
    if ( state->getInputs().getCurrent() != NULL ) {
        fileName = MgfIncludeResolver::resolve(includedName, state->getInputs().getCurrent()->getFileName());
    }
    MgfIncludeResolver *resolver = state->getInputs().getIncludeResolver();
    PersistenceElement *source = resolver != NULL ? resolver->open(fileName) : (PersistenceElement *)NULL;
    if ( source == NULL ) {
        return MgfError::MGF_ERROR_CAN_NOT_OPEN_INPUT;
    }
    state->getInputs().push(fileName, source, TRUE);
    return MgfError::MGF_OK;
}

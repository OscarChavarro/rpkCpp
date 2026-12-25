#include <string.h>
#include <stdlib.h>

#include "java/lang/Double.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/lang/Math.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTokenValidator.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfEntityControl.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfMaterialEntitySupport.h"
#include "vsdk/toolkit/common/logging/Logger.h"

/**
Looks up the first material defined with the given name. Returns its index
in the definition list, which is its scene builder handle, or -1 if not found
*/
int
_MgfMaterialEntitySupport::materialLookup(const char *nameRef, const _MgfReaderState *stateRef) {
    const _MgfMaterialSelection &selection = stateRef->getMaterialSelection();
    for ( int i = 0; i < selection.getNumberOfDefinitions(); i++ ) {
        /// BORROW: result of `_MgfMaterialSelection::getDefinition`; valid in this function; never
        /// deleted here.
        const MgfMaterialDefinition *mRef = selection.getDefinition(i);
        if ( mRef != NULL && strcmp(mRef->getName().c_str(), nameRef) == 0 ) {
            return i;
        }
    }
    return -1;
}

void
_MgfMaterialEntitySupport::selectMaterial(int handle, _MgfReaderState *stateRef) {
    stateRef->getMaterialSelection().setCurrentMaterial(stateRef->getMaterialSelection().getDefinition(handle));
    stateRef->getGeometry().getSceneBuilder()->selectMaterial(handle);
}

/**
Gives the scene builder the material of the current material context, unless
it has it already, and selects it
*/
void
_MgfMaterialEntitySupport::mgfGetCurrentMaterial(BOOLEAN allSurfacesSided, _MgfReaderState *stateRef) {
    /// BORROW: result of `_MgfMaterialRegistry::getCurrentMaterialContext`; valid in this function;
    /// never deleted here.
    _MgfMaterialContext *currentMaterialContextRef = stateRef->getMaterials().getCurrentMaterialContext();
    _MgfMaterialSelection &selection = stateRef->getMaterialSelection();
    // C++ port note: no conditional expression over String temporaries
    String materialName("unnamed");
    if ( !selection.getCurrentMaterialName().isEmpty() ) {
        materialName = selection.getCurrentMaterialName();
    }

    // Is it another material than the one used for the previous face? If not, the
    // material remains the same
    if ( materialName.equals(selection.getCurrentMaterial()->getName()) && currentMaterialContextRef->getClock() == 0 ) {
        return;
    }

    const int storedMaterial = _MgfMaterialEntitySupport::materialLookup(materialName.c_str(), stateRef);
    if ( storedMaterial >= 0 && currentMaterialContextRef->getClock() == 0 ) {
        _MgfMaterialEntitySupport::selectMaterial(storedMaterial, stateRef);
        return;
    }

    // New material, or a material that changed
    /// OWN: handed to list `definitions`.
    MgfMaterialDefinition *definition = new MgfMaterialDefinition(
        materialName,
        currentMaterialContextRef->getMaterial(),
        allSurfacesSided || currentMaterialContextRef->getMaterial().isSided());
    const int index = selection.addDefinition(definition);
    const int handle = stateRef->getGeometry().getSceneBuilder()->defineMaterial(definition, stateRef);
    if ( handle != index ) {
        Logger::reportMessage("_MgfMaterialEntitySupport", Logger::FATAL_ERROR, "mgfGetCurrentMaterial", "Scene builder material handles out of definition order");
    }
    _MgfMaterialEntitySupport::selectMaterial(handle, stateRef);

    // Reset the clock value to be aware of possible changes in future
    currentMaterialContextRef->markUsed();
}

void
_MgfMaterialEntitySupport::initMaterialContextTables(_MgfReaderState *stateRef) {
    stateRef->getMaterials().reset();
    stateRef->getMaterialSelection().setCurrentMaterialName("");
}

/**
This routine returns true if the current material has changed
*/
BOOLEAN
_MgfMaterialEntitySupport::mgfMaterialChanged(const MgfMaterialDefinition *materialRef, const _MgfReaderState *stateRef) {
    const String &currentName = stateRef->getMaterialSelection().getCurrentMaterialName();
    /// BORROW: result of `String::c_str`, string constant; valid in this function; never deleted
    /// here.
    const char *materialNameRef = currentName.isEmpty() ? "unnamed" : currentName.c_str();

    // Is it another material than the one used for the previous face? If not, the
    // current material context remains the same
    if ( strcmp(materialNameRef, materialRef->getName().c_str()) == 0 &&
         stateRef->getMaterials().getCurrentMaterialContext()->getClock() == 0 ) {
        return FALSE;
    }

    return TRUE;
}

/**
Reads the value of a material component: MGF_OK, or an error when it is not
a number or is out of [minimum, maximum]
*/
int
_MgfMaterialEntitySupport::readValue(const String &argument, double minimum, double maximum, double *valueRef) {
    if ( !_MgfTokenValidator::isFloat(argument) ) {
        return MgfError::MGF_ERROR_ARGUMENT_TYPE;
    }
    *valueRef = strtod(argument.c_str(), NULL);
    if ( *valueRef < minimum || *valueRef > maximum ) {
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
    }
    return MgfError::MGF_OK;
}

/**
Handle material entity
*/
int
_MgfMaterialEntitySupport::handleMaterialEntity(const ArrayList<String> &av, _MgfReaderState *stateRef) {
    const int ac = (int)(av.size());
    _MgfMaterialRegistry &materials = stateRef->getMaterials();
    /// ARENA: material of the registry of the reader state; deleted by the registry; null after a
    /// failed lookup.
    _MgfMaterialContext *currentMaterialContextRef = materials.getCurrentMaterialContext();
    const MgfColor &color = *stateRef->getColors().getCurrentColor();
    const double unbounded = Double::MAX_VALUE;
    double value;
    double roughness;
    int status;

    switch ( _MgfEntity::number(av.get(0)) ) {
        case _MgfEntity::MGF_MATERIAL: {
            // Get / set material context
            if ( ac > 4 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
            }
            if ( ac == 1 ) {
                // Set unnamed material context
                materials.selectUnnamed();
                stateRef->getMaterialSelection().setCurrentMaterialName("");
                return MgfError::MGF_OK;
            }
            if ( !_MgfTokenValidator::isName(av.get(1)) ) {
                return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
            }
            currentMaterialContextRef = materials.find(av.get(1)); // Lookup context
            materials.setCurrent(currentMaterialContextRef);
            // C++ port note: no conditional expression over String temporaries
            if ( currentMaterialContextRef != NULL ) {
                stateRef->getMaterialSelection().setCurrentMaterialName(av.get(1));
            } else {
                stateRef->getMaterialSelection().setCurrentMaterialName(String());
            }
            if ( ac == 2 ) {
                // Re-establish previous context
                if ( currentMaterialContextRef == NULL) {
                    return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
                }
                return MgfError::MGF_OK;
            }
            if ( av.get(2).charAt(0) != '=' || av.get(2).charAt(1) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            if ( currentMaterialContextRef == NULL ) {
                // Create new material
                stateRef->getMaterialSelection().setCurrentMaterialName(av.get(1));
                currentMaterialContextRef = materials.create(av.get(1));
                materials.setCurrent(currentMaterialContextRef);
            }
            if ( ac == 3 ) {
                // Use default template
                currentMaterialContextRef->replaceMaterial(materials.getDefaultMaterialContext().getMaterial());
                return MgfError::MGF_OK;
            }
            /// BORROW: result of `_MgfMaterialRegistry::find`; valid in this function; never
            /// deleted here.
            const _MgfMaterialContext *templateMaterialRef = materials.find(av.get(3)); // Lookup template
            if ( templateMaterialRef == NULL ) {
                return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
            }
            currentMaterialContextRef->replaceMaterial(templateMaterialRef->getMaterial());
            return MgfError::MGF_OK;
        }

        case _MgfEntity::IR: {
            // Set index of refraction
            if ( ac != 3 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) || !_MgfTokenValidator::isFloat(av.get(2)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            const double real = strtod(av.get(1).c_str(), NULL);
            if ( real <= VSDK::EPSILON ) {
                return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
            }
            currentMaterialContextRef->getMaterial().setRefractionIndex(real, strtod(av.get(2).c_str(), NULL));
            currentMaterialContextRef->markChanged();
            return MgfError::MGF_OK;
        }

        case _MgfEntity::RD:
        case _MgfEntity::TD:
        case _MgfEntity::ED:
            // Set a diffuse component
            if ( ac != 2 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
            }
            status = readValue(av.get(1), 0.0, _MgfEntity::number(av.get(0)) == _MgfEntity::ED ? unbounded : 1.0, &value);
            if ( status != MgfError::MGF_OK ) {
                return status;
            }
            if ( _MgfEntity::number(av.get(0)) == _MgfEntity::RD ) {
                currentMaterialContextRef->getMaterial().setDiffuseReflection(MgfMaterialComponent(value, color, 0.0));
            } else if ( _MgfEntity::number(av.get(0)) == _MgfEntity::TD ) {
                currentMaterialContextRef->getMaterial().setDiffuseTransmission(MgfMaterialComponent(value, color, 0.0));
            } else {
                currentMaterialContextRef->getMaterial().setDiffuseEmission(MgfMaterialComponent(value, color, 0.0));
            }
            currentMaterialContextRef->markChanged();
            return MgfError::MGF_OK;

        case _MgfEntity::RS:
        case _MgfEntity::TS:
            // Set a specular component
            if ( ac != 3 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) || !_MgfTokenValidator::isFloat(av.get(2)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            status = readValue(av.get(1), 0.0, 1.0, &value);
            if ( status == MgfError::MGF_OK ) {
                status = readValue(av.get(2), 0.0, unbounded, &roughness);
            }
            if ( status != MgfError::MGF_OK ) {
                return status;
            }
            if ( _MgfEntity::number(av.get(0)) == _MgfEntity::RS ) {
                currentMaterialContextRef->getMaterial().setSpecularReflection(MgfMaterialComponent(value, color, roughness));
            } else {
                currentMaterialContextRef->getMaterial().setSpecularTransmission(MgfMaterialComponent(value, color, roughness));
            }
            currentMaterialContextRef->markChanged();
            return MgfError::MGF_OK;

        case _MgfEntity::SIDES: {
            // Set number of sides
            if ( ac != 2 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
            }
            if ( !_MgfTokenValidator::isInt(av.get(1)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            const int sides = (int)(strtol(av.get(1).c_str(), NULL, 10));
            if ( sides != 1 && sides != 2 ) {
                return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
            }
            currentMaterialContextRef->getMaterial().setSided(sides == 1);
            currentMaterialContextRef->markChanged();
            return MgfError::MGF_OK;
        }

        default:
            break;
    }
    return MgfError::MGF_ERROR_UNKNOWN_ENTITY;
}

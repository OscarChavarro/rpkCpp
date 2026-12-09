#include <cstring>
#include <cstdlib>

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
_MgfMaterialEntitySupport::materialLookup(const char *name, const _MgfReaderState *state) {
    const _MgfMaterialSelection &selection = state->getMaterialSelection();
    for ( int i = 0; i < selection.getNumberOfDefinitions(); i++ ) {
        const MgfMaterialDefinition *m = selection.getDefinition(i);
        if ( m != nullptr && strcmp(m->getName().c_str(), name) == 0 ) {
            return i;
        }
    }
    return -1;
}

void
_MgfMaterialEntitySupport::selectMaterial(int handle, _MgfReaderState *state) {
    state->getMaterialSelection().setCurrentMaterial(state->getMaterialSelection().getDefinition(handle));
    state->getGeometry().getSceneBuilder()->selectMaterial(handle);
}

/**
Gives the scene builder the material of the current material context, unless
it has it already, and selects it
*/
void
_MgfMaterialEntitySupport::mgfGetCurrentMaterial(bool allSurfacesSided, _MgfReaderState *state) {
    _MgfMaterialContext *currentMaterialContext = state->getMaterials().getCurrentMaterialContext();
    _MgfMaterialSelection &selection = state->getMaterialSelection();
    const java::String materialName = selection.getCurrentMaterialName().isEmpty() ? java::String("unnamed") : selection.getCurrentMaterialName();

    // Is it another material than the one used for the previous face? If not, the
    // material remains the same
    if ( materialName.equals(selection.getCurrentMaterial()->getName()) && currentMaterialContext->getClock() == 0 ) {
        return;
    }

    const int storedMaterial = _MgfMaterialEntitySupport::materialLookup(materialName.c_str(), state);
    if ( storedMaterial >= 0 && currentMaterialContext->getClock() == 0 ) {
        _MgfMaterialEntitySupport::selectMaterial(storedMaterial, state);
        return;
    }

    // New material, or a material that changed
    MgfMaterialDefinition *definition = new MgfMaterialDefinition(
        materialName,
        currentMaterialContext->getMaterial(),
        allSurfacesSided || currentMaterialContext->getMaterial().isSided());
    const int index = selection.addDefinition(definition);
    const int handle = state->getGeometry().getSceneBuilder()->defineMaterial(definition, state);
    if ( handle != index ) {
        Logger::reportMessage("_MgfMaterialEntitySupport", Logger::FATAL_ERROR, "mgfGetCurrentMaterial", "Scene builder material handles out of definition order");
    }
    _MgfMaterialEntitySupport::selectMaterial(handle, state);

    // Reset the clock value to be aware of possible changes in future
    currentMaterialContext->markUsed();
}

void
_MgfMaterialEntitySupport::initMaterialContextTables(_MgfReaderState *state) {
    state->getMaterials().reset();
    state->getMaterialSelection().setCurrentMaterialName("");
}

/**
This routine returns true if the current material has changed
*/
bool
_MgfMaterialEntitySupport::mgfMaterialChanged(const MgfMaterialDefinition *material, const _MgfReaderState *state) {
    const java::String &currentName = state->getMaterialSelection().getCurrentMaterialName();
    const char *materialName = currentName.isEmpty() ? "unnamed" : currentName.c_str();

    // Is it another material than the one used for the previous face? If not, the
    // current material context remains the same
    if ( strcmp(materialName, material->getName().c_str()) == 0 &&
         state->getMaterials().getCurrentMaterialContext()->getClock() == 0 ) {
        return false;
    }

    return true;
}

/**
Reads the value of a material component: MGF_OK, or an error when it is not
a number or is out of [minimum, maximum]
*/
int
_MgfMaterialEntitySupport::readValue(const java::String &argument, double minimum, double maximum, double *value) {
    if ( !_MgfTokenValidator::isFloat(argument) ) {
        return MgfError::MGF_ERROR_ARGUMENT_TYPE;
    }
    *value = strtod(argument.c_str(), nullptr);
    if ( *value < minimum || *value > maximum ) {
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
    }
    return MgfError::MGF_OK;
}

/**
Handle material entity
*/
int
_MgfMaterialEntitySupport::handleMaterialEntity(const java::ArrayList<java::String> &av, _MgfReaderState *state) {
    const int ac = static_cast<int>(av.size());
    _MgfMaterialRegistry &materials = state->getMaterials();
    _MgfMaterialContext *currentMaterialContext = materials.getCurrentMaterialContext();
    const MgfColor &color = *state->getColors().getCurrentColor();
    const double unbounded = java::Double::MAX_VALUE;
    double value;
    double roughness;
    int status;

    switch ( _MgfEntity::number(av.get(0)) ) {
        case _MgfEntity::MGF_MATERIAL: {
            // Get / set material context
            if ( ac > 4 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            if ( ac == 1 ) {
                // Set unnamed material context
                materials.selectUnnamed();
                state->getMaterialSelection().setCurrentMaterialName("");
                return MgfError::MGF_OK;
            }
            if ( !_MgfTokenValidator::isName(av.get(1)) ) {
                return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
            }
            currentMaterialContext = materials.find(av.get(1)); // Lookup context
            materials.setCurrent(currentMaterialContext);
            state->getMaterialSelection().setCurrentMaterialName(currentMaterialContext != nullptr ? av.get(1) : java::String());
            if ( ac == 2 ) {
                // Re-establish previous context
                if ( currentMaterialContext == nullptr) {
                    return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
                }
                return MgfError::MGF_OK;
            }
            if ( av.get(2).charAt(0) != '=' || av.get(2).charAt(1) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            if ( currentMaterialContext == nullptr ) {
                // Create new material
                state->getMaterialSelection().setCurrentMaterialName(av.get(1));
                currentMaterialContext = materials.create(av.get(1));
                materials.setCurrent(currentMaterialContext);
            }
            if ( ac == 3 ) {
                // Use default template
                currentMaterialContext->replaceMaterial(materials.getDefaultMaterialContext().getMaterial());
                return MgfError::MGF_OK;
            }
            const _MgfMaterialContext *templateMaterial = materials.find(av.get(3)); // Lookup template
            if ( templateMaterial == nullptr ) {
                return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
            }
            currentMaterialContext->replaceMaterial(templateMaterial->getMaterial());
            return MgfError::MGF_OK;
        }

        case _MgfEntity::IR: {
            // Set index of refraction
            if ( ac != 3 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) || !_MgfTokenValidator::isFloat(av.get(2)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            const double real = strtod(av.get(1).c_str(), nullptr);
            if ( real <= VSDK::EPSILON ) {
                return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
            }
            currentMaterialContext->getMaterial().setRefractionIndex(real, strtod(av.get(2).c_str(), nullptr));
            currentMaterialContext->markChanged();
            return MgfError::MGF_OK;
        }

        case _MgfEntity::RD:
        case _MgfEntity::TD:
        case _MgfEntity::ED:
            // Set a diffuse component
            if ( ac != 2 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            status = readValue(av.get(1), 0.0, _MgfEntity::number(av.get(0)) == _MgfEntity::ED ? unbounded : 1.0, &value);
            if ( status != MgfError::MGF_OK ) {
                return status;
            }
            if ( _MgfEntity::number(av.get(0)) == _MgfEntity::RD ) {
                currentMaterialContext->getMaterial().setDiffuseReflection(MgfMaterialComponent(value, color, 0.0));
            } else if ( _MgfEntity::number(av.get(0)) == _MgfEntity::TD ) {
                currentMaterialContext->getMaterial().setDiffuseTransmission(MgfMaterialComponent(value, color, 0.0));
            } else {
                currentMaterialContext->getMaterial().setDiffuseEmission(MgfMaterialComponent(value, color, 0.0));
            }
            currentMaterialContext->markChanged();
            return MgfError::MGF_OK;

        case _MgfEntity::RS:
        case _MgfEntity::TS:
            // Set a specular component
            if ( ac != 3 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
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
                currentMaterialContext->getMaterial().setSpecularReflection(MgfMaterialComponent(value, color, roughness));
            } else {
                currentMaterialContext->getMaterial().setSpecularTransmission(MgfMaterialComponent(value, color, roughness));
            }
            currentMaterialContext->markChanged();
            return MgfError::MGF_OK;

        case _MgfEntity::SIDES: {
            // Set number of sides
            if ( ac != 2 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            if ( !_MgfTokenValidator::isInt(av.get(1)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            const int sides = static_cast<int>(strtol(av.get(1).c_str(), nullptr, 10));
            if ( sides != 1 && sides != 2 ) {
                return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
            }
            currentMaterialContext->getMaterial().setSided(sides == 1);
            currentMaterialContext->markChanged();
            return MgfError::MGF_OK;
        }

        default:
            break;
    }
    return MgfError::MGF_ERROR_UNKNOWN_ENTITY;
}

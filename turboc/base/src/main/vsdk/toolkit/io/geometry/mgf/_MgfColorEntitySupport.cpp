#include <stdlib.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTokenValidator.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfEntityControl.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfColorEntitySupport.h"

/**
Handle color entity
*/
int
_MgfColorEntitySupport::handleColorEntity(const ArrayList<String> &av, _MgfReaderState *stateRef) {
    const int ac = (int)(av.size());
    _MgfColorRegistry &colors = stateRef->getColors();
    /// BORROW: result of `_MgfColorRegistry::find`; valid in this function; never deleted here.
    const MgfColor *templateColorRef;

    switch ( _MgfEntity::number(av.get(0)) ) {
        case _MgfEntity::COLOR:
            // Get/set color context
            if ( ac > 4 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
            }
            if ( ac == 1 ) {
                // Set unnamed color context
                colors.selectUnnamed();
                return MgfError::MGF_OK;
            }
            if ( !_MgfTokenValidator::isName(av.get(1)) ) {
                return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
            }
            colors.setCurrent(colors.find(av.get(1))); // Lookup context
            if ( ac == 2 ) {
                // Re-establish previous context
                if ( colors.getCurrentColor() == NULL) {
                    return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
                }
                return MgfError::MGF_OK;
            }
            if ( av.get(2).charAt(0) != '=' || av.get(2).charAt(1) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            if ( colors.getCurrentColor() == NULL) {
                // Create new color context
                colors.setCurrent(colors.create(av.get(1)));
            }
            if ( ac == 3 ) {
                // Use default template
                *colors.getCurrentColor() = MgfColor::getDefault();
                return MgfError::MGF_OK;
            }
            templateColorRef = colors.find(av.get(3)); // Lookup template
            if ( templateColorRef == NULL) {
                return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
            }
            *colors.getCurrentColor() = *templateColorRef;
            return MgfError::MGF_OK;
        case _MgfEntity::CXY:
            // Assign CIE XY value
            if ( ac != 3 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) || !_MgfTokenValidator::isFloat(av.get(2)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            {
                const double x = strtod(av.get(1).c_str(), NULL);
                const double y = strtod(av.get(2).c_str(), NULL);
                const BOOLEAN insideLocus = MgfColor::isInsideSpectralLocus(x, y);
                if ( !insideLocus && stateRef->getConfiguration().isStrict() ) {
                    return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
                }
                const int status = colors.getCurrentColor()->setChromaticity(x, y);
                if ( status == MgfError::MGF_OK && !insideLocus ) {
                    _MgfEntityControl::doWarning("cxy outside the spectral locus, kept as given", stateRef);
                }
                return status;
            }
        case _MgfEntity::C_SPEC:
            // Assign spectral values
            if ( ac < 5 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) || !_MgfTokenValidator::isFloat(av.get(2)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            return colors.getCurrentColor()->setSpectrum(
                strtod(av.get(1).c_str(), NULL),
                strtod(av.get(2).c_str(), NULL),
                av,
                3,
                VSDK::EPSILON);
        case _MgfEntity::CCT:
            // Assign black body spectrum
            if ( ac != 2 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            return colors.getCurrentColor()->setBlackBodyTemperatureInKelvin(strtod(av.get(1).c_str(), NULL));
        case _MgfEntity::C_MIX: {
            // Mix colors
            if ( ac < 5 || (ac - 1) % 2 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            double wSum = strtod(av.get(1).c_str(), NULL);
            templateColorRef = colors.find(av.get(2));
            if ( templateColorRef == NULL) {
                return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
            }
            /// BORROW: result of `_MgfColorRegistry::getCurrentColor`; valid in this function;
            /// never deleted here.
            MgfColor *currentRef = colors.getCurrentColor();
            *currentRef = *templateColorRef;
            for ( int i = 3; i < ac; i += 2 ) {
                if ( !_MgfTokenValidator::isFloat(av.get(i)) ) {
                    return MgfError::MGF_ERROR_ARGUMENT_TYPE;
                }
                const double w = strtod(av.get(i).c_str(), NULL);
                /// BORROW: result of `_MgfColorRegistry::find`; valid in this function; never
                /// deleted here.
                MgfColor *mixedColorRef = colors.find(av.get(i + 1));
                if ( mixedColorRef == NULL ) {
                    return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
                }
                currentRef->mix(wSum, currentRef, w, mixedColorRef);
                wSum += w;
            }
            if ( wSum <= 0.0 ) {
                return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
            }
            return MgfError::MGF_OK;
        }
        default:
            break;
    }
    return MgfError::MGF_ERROR_UNKNOWN_ENTITY;
}

/**
Empty context tables
*/
void
_MgfColorEntitySupport::initColorContextTables(_MgfReaderState *stateRef) {
    stateRef->getColors().reset();
}

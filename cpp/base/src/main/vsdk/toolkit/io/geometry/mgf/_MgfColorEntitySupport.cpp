#include <cstdlib>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTokenValidator.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfEntityControl.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfColorEntitySupport.h"

/**
Handle color entity
*/
int
_MgfColorEntitySupport::handleColorEntity(const java::ArrayList<java::String> &av, _MgfReaderState *state) {
    const int ac = static_cast<int>(av.size());
    _MgfColorRegistry &colors = state->getColors();
    const MgfColor *templateColor;

    switch ( _MgfEntity::number(av.get(0)) ) {
        case _MgfEntity::COLOR:
            // Get/set color context
            if ( ac > 4 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            if ( ac == 1 ) {
                // Set unnamed color context
                colors.selectUnnamed();
                return MgfError::MGF_OK;
            }
            if ( !_MgfTokenValidator::isName(av.get(1)) ) {
                return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
            }
            colors.setCurrent(colors.find(av.get(1))); // Lookup context
            if ( ac == 2 ) {
                // Re-establish previous context
                if ( colors.getCurrentColor() == nullptr) {
                    return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
                }
                return MgfError::MGF_OK;
            }
            if ( av.get(2).charAt(0) != '=' || av.get(2).charAt(1) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            if ( colors.getCurrentColor() == nullptr) {
                // Create new color context
                colors.setCurrent(colors.create(av.get(1)));
            }
            if ( ac == 3 ) {
                // Use default template
                *colors.getCurrentColor() = MgfColor::getDefault();
                return MgfError::MGF_OK;
            }
            templateColor = colors.find(av.get(3)); // Lookup template
            if ( templateColor == nullptr) {
                return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
            }
            *colors.getCurrentColor() = *templateColor;
            return MgfError::MGF_OK;
        case _MgfEntity::CXY:
            // Assign CIE XY value
            if ( ac != 3 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) || !_MgfTokenValidator::isFloat(av.get(2)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            {
                const double x = strtod(av.get(1).c_str(), nullptr);
                const double y = strtod(av.get(2).c_str(), nullptr);
                const bool insideLocus = MgfColor::isInsideSpectralLocus(x, y);
                if ( !insideLocus && state->getConfiguration().isStrict() ) {
                    return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                const int status = colors.getCurrentColor()->setChromaticity(x, y);
                if ( status == MgfError::MGF_OK && !insideLocus ) {
                    _MgfEntityControl::doWarning("cxy outside the spectral locus, kept as given", state);
                }
                return status;
            }
        case _MgfEntity::C_SPEC:
            // Assign spectral values
            if ( ac < 5 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) || !_MgfTokenValidator::isFloat(av.get(2)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            return colors.getCurrentColor()->setSpectrum(
                strtod(av.get(1).c_str(), nullptr),
                strtod(av.get(2).c_str(), nullptr),
                av,
                3,
                VSDK::EPSILON);
        case _MgfEntity::CCT:
            // Assign black body spectrum
            if ( ac != 2 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            return colors.getCurrentColor()->setBlackBodyTemperatureInKelvin(strtod(av.get(1).c_str(), nullptr));
        case _MgfEntity::C_MIX: {
            // Mix colors
            if ( ac < 5 || (ac - 1) % 2 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            double wSum = strtod(av.get(1).c_str(), nullptr);
            templateColor = colors.find(av.get(2));
            if ( templateColor == nullptr) {
                return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
            }
            MgfColor *current = colors.getCurrentColor();
            *current = *templateColor;
            for ( int i = 3; i < ac; i += 2 ) {
                if ( !_MgfTokenValidator::isFloat(av.get(i)) ) {
                    return MgfError::MGF_ERROR_ARGUMENT_TYPE;
                }
                const double w = strtod(av.get(i).c_str(), nullptr);
                MgfColor *mixedColor = colors.find(av.get(i + 1));
                if ( mixedColor == nullptr ) {
                    return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
                }
                current->mix(wSum, current, w, mixedColor);
                wSum += w;
            }
            if ( wSum <= 0.0 ) {
                return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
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
_MgfColorEntitySupport::initColorContextTables(_MgfReaderState *state) {
    state->getColors().reset();
}

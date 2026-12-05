#include <stdlib.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/context/TokenValidationContext.h"
#include "vsdk/toolkit/io/mgf/MgfEntityControl.h"
#include "vsdk/toolkit/io/mgf/MgfColorEntitySupport.h"

/**
Handle color entity
*/
int
MgfColorEntitySupport::handleColorEntity(const ArrayList<String> &av, ParseRuntimeContext *context) {
    const int ac = ((int)(av.size()));
    int i;
    double wSum;
    ColorRegistryContext &colors = context->colorRepository;
    const ColorContext *templateColor;

    switch ( MgfEntityControl::mgfEntity(av.get(0), context) ) {
        case COLOR:
            // Get/set color context
            if ( ac > 4 ) {
                return MGF_ERRR_WRNG_NUM_O_ARGMN;
            }
            if ( ac == 1 ) {
                // Set unnamed color context
                *(context->unNamedColorContext) = ColorContext::DEFAULT_COLOR_CONTEXT;
                context->currentColor = context->unNamedColorContext;
                return MGF_OK;
            }
            if ( !TokenValidationContext::isName(av.get(1)) ) {
                return MGF_ERRR_ILLGL_ARGMN_VAL;
            }
            context->currentColor = colors.find(av.get(1)); // Lookup context
            if ( ac == 2 ) {
                // Re-establish previous context
                if ( context->currentColor == NULL) {
                    return MGF_ERROR_UNDEFINED_REFERENCE;
                }
                return MGF_OK;
            }
            if ( av.get(2).charAt(0) != '=' || av.get(2).charAt(1) ) {
                return MGF_ERROR_ARGUMENT_TYPE;
            }
            if ( context->currentColor == NULL) {
                // Create new color context
                context->currentColor = colors.create(av.get(1));
                context->currentColor->clock = 0;
            }
            i = context->currentColor->clock;
            if ( ac == 3 ) {
                // Use default template
                *context->currentColor = ColorContext::DEFAULT_COLOR_CONTEXT;
                context->currentColor->clock = i + 1;
                return MGF_OK;
            }
            templateColor = colors.find(av.get(3)); // Lookup template
            if ( templateColor == NULL) {
                return MGF_ERROR_UNDEFINED_REFERENCE;
            }
            *context->currentColor = *templateColor;
            context->currentColor->clock = i + 1;
            return MGF_OK;
        case CXY:
            // Assign CIE XY value
            if ( ac != 3 ) {
                return MGF_ERRR_WRNG_NUM_O_ARGMN;
            }
            if ( !TokenValidationContext::isFloat(av.get(1)) || !TokenValidationContext::isFloat(av.get(2)) ) {
                return MGF_ERROR_ARGUMENT_TYPE;
            }
            context->currentColor->cx = strtod(av.get(1).c_str(), NULL);
            context->currentColor->cy = strtod(av.get(2).c_str(), NULL);
            context->currentColor->flags = COLOR_DEFINED_WITH_XY_FLAG | COLOR_XY_IS_SET_FLAG;
            if ( context->currentColor->cx < 0.0 || context->currentColor->cy < 0.0 ||
                 context->currentColor->cx + context->currentColor->cy > 1.0 ) {
                return MGF_ERRR_ILLGL_ARGMN_VAL;
            }
            context->currentColor->clock++;
            return MGF_OK;
        case C_SPEC:
            // Assign spectral values
            if ( ac < 5 ) {
                return MGF_ERRR_WRNG_NUM_O_ARGMN;
            }
            if ( !TokenValidationContext::isFloat(av.get(1)) || !TokenValidationContext::isFloat(av.get(2)) ) {
                return MGF_ERROR_ARGUMENT_TYPE;
            }
            return context->currentColor->setSpectrum(
                strtod(av.get(1).c_str(), NULL),
                strtod(av.get(2).c_str(), NULL),
                av,
                3,
                VSDK::EPSILON);
        case CCT:
            // Assign black body spectrum
            if ( ac != 2 ) {
                return MGF_ERRR_WRNG_NUM_O_ARGMN;
            }
            if ( !TokenValidationContext::isFloat(av.get(1)) ) {
                return MGF_ERROR_ARGUMENT_TYPE;
            }
            return context->currentColor->setBlackBodyTemperature(strtod(av.get(1).c_str(), NULL));
        case C_MIX:
            // Mix colors
            if ( ac < 5 || (ac - 1) % 2 ) {
                return MGF_ERRR_WRNG_NUM_O_ARGMN;
            }
            if ( !TokenValidationContext::isFloat(av.get(1)) ) {
                return MGF_ERROR_ARGUMENT_TYPE;
            }
            wSum = strtod(av.get(1).c_str(), NULL);
            templateColor = colors.find(av.get(2));
            if ( templateColor == NULL) {
                return MGF_ERROR_UNDEFINED_REFERENCE;
            }
            *context->currentColor = *templateColor;
            for ( i = 3; i < ac; i += 2 ) {
                if ( !TokenValidationContext::isFloat(av.get(i)) ) {
                    return MGF_ERROR_ARGUMENT_TYPE;
                }
                const double w = strtod(av.get(i).c_str(), NULL);
                ColorContext *mixedColor = colors.find(av.get(i + 1));
                if ( mixedColor == NULL ) {
                    return MGF_ERROR_UNDEFINED_REFERENCE;
                }
                context->currentColor->mixColors(
                    wSum,
                    context->currentColor,
                    w,
                    mixedColor);
                wSum += w;
            }
            if ( wSum <= 0.0 ) {
                return MGF_ERRR_ILLGL_ARGMN_VAL;
            }
            context->currentColor->clock++;
            return MGF_OK;
        default:
            break;
    }
    return MGF_ERROR_UNKNOWN_ENTITY;
}

/**
Empty context tables
*/
void
MgfColorEntitySupport::initColorContextTables(ParseRuntimeContext *context) {
    context->colorRepository.reset();
}

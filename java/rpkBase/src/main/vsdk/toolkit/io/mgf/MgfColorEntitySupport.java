package vsdk.toolkit.io.mgf;

import java.util.ArrayList;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.io.context.ColorContext;
import vsdk.toolkit.io.context.ColorRegistryContext;
import vsdk.toolkit.io.context.EntityTypeContext;
import vsdk.toolkit.io.context.ParseErrorContext;
import vsdk.toolkit.io.context.ParseRuntimeContext;
import vsdk.toolkit.io.context.TokenValidationContext;

public class MgfColorEntitySupport {
    /**
    Handle color entity
    */
    public static int handleColorEntity(ArrayList<String> av, ParseRuntimeContext context) {
        final int ac = av.size();
        int i;
        double wSum;
        ColorRegistryContext colors = context.colorRepository;
        ColorContext templateColor;

        switch (MgfEntityControl.mgfEntity(av.get(0), context)) {
            case EntityTypeContext.COLOR:
                // Get/set color context
                if (ac > 4) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (ac == 1) {
                    // Set unnamed color context
                    context.unNamedColorContext.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
                    context.currentColor = context.unNamedColorContext;
                    context.colorRepository.currentColor = context.currentColor;
                    return ParseErrorContext.MGF_OK;
                }
                if (!TokenValidationContext.isName(av.get(1))) {
                    return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                context.currentColor = colors.find(av.get(1)); // Lookup context
                context.colorRepository.currentColor = context.currentColor;
                if (ac == 2) {
                    // Re-establish previous context
                    if (context.currentColor == null) {
                        return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
                    }
                    return ParseErrorContext.MGF_OK;
                }
                if (av.get(2).length() != 1 || av.get(2).charAt(0) != '=') {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                if (context.currentColor == null) {
                    // Create new color context
                    context.currentColor = colors.create(av.get(1));
                    context.colorRepository.currentColor = context.currentColor;
                    context.currentColor.clock = 0;
                }
                i = context.currentColor.clock;
                if (ac == 3) {
                    // Use default template
                    context.currentColor.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
                    context.currentColor.clock = i + 1;
                    return ParseErrorContext.MGF_OK;
                }
                templateColor = colors.find(av.get(3)); // Lookup template
                if (templateColor == null) {
                    return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
                }
                context.currentColor.copy(templateColor);
                context.currentColor.clock = i + 1;
                return ParseErrorContext.MGF_OK;
            case EntityTypeContext.CXY:
                // Assign CIE XY value
                if (ac != 3) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!TokenValidationContext.isFloat(av.get(1)) || !TokenValidationContext.isFloat(av.get(2))) {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                context.currentColor.cx = Double.parseDouble(av.get(1));
                context.currentColor.cy = Double.parseDouble(av.get(2));
                context.currentColor.flags = (short)(ColorContext.COLOR_DEFINED_WITH_XY_FLAG | ColorContext.COLOR_XY_IS_SET_FLAG);
                if (context.currentColor.cx < 0.0 || context.currentColor.cy < 0.0 ||
                     context.currentColor.cx + context.currentColor.cy > 1.0) {
                    return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                context.currentColor.clock++;
                return ParseErrorContext.MGF_OK;
            case EntityTypeContext.C_SPEC:
                // Assign spectral values
                if (ac < 5) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!TokenValidationContext.isFloat(av.get(1)) || !TokenValidationContext.isFloat(av.get(2))) {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                return context.currentColor.setSpectrum(
                    Double.parseDouble(av.get(1)),
                    Double.parseDouble(av.get(2)),
                    av,
                    3,
                    VSDK.EPSILON);
            case EntityTypeContext.CCT:
                // Assign black body spectrum
                if (ac != 2) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!TokenValidationContext.isFloat(av.get(1))) {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                return context.currentColor.setBlackBodyTemperature(Double.parseDouble(av.get(1)));
            case EntityTypeContext.C_MIX:
                // Mix colors
                if (ac < 5 || ((ac - 1) % 2) != 0) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!TokenValidationContext.isFloat(av.get(1))) {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                wSum = Double.parseDouble(av.get(1));
                templateColor = colors.find(av.get(2));
                if (templateColor == null) {
                    return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
                }
                context.currentColor.copy(templateColor);
                for (i = 3; i < ac; i += 2) {
                    if (!TokenValidationContext.isFloat(av.get(i))) {
                        return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                    }
                    final double w = Double.parseDouble(av.get(i));
                    ColorContext mixedColor = colors.find(av.get(i + 1));
                    if (mixedColor == null) {
                        return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
                    }
                    context.currentColor.mixColors(
                        wSum,
                        context.currentColor,
                        w,
                        mixedColor);
                    wSum += w;
                }
                if (wSum <= 0.0) {
                    return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                context.currentColor.clock++;
                return ParseErrorContext.MGF_OK;
            default:
                break;
        }
        return ParseErrorContext.MGF_ERROR_UNKNOWN_ENTITY;
    }

    /**
    Empty context tables
    */
    public static void initColorContextTables(ParseRuntimeContext context) {
        context.colorRepository.reset();
        context.currentColor = context.colorRepository.currentColor;
        context.unNamedColorContext = context.colorRepository.unNamedColorContext;
    }
}

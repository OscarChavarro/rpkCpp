package vsdk.toolkit.io.mgf;

import java.util.ArrayList;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.Cie;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.material.PhongLobe;
import vsdk.toolkit.io.context.ColorContext;
import vsdk.toolkit.io.context.EntityTypeContext;
import vsdk.toolkit.io.context.MaterialContext;
import vsdk.toolkit.io.context.MaterialRegistryContext;
import vsdk.toolkit.io.context.ParseErrorContext;
import vsdk.toolkit.io.context.ParseRuntimeContext;
import vsdk.toolkit.io.context.TokenValidationContext;
import vsdk.toolkit.io.mgfBuilder.MgfMaterialDefinition;

public class MgfMaterialEntitySupport {
    private static final int NUMBER_OF_SAMPLES = 3;

    /**
    Looks up the first material defined with the given name. Returns its index
    in the definition list, which is its scene builder handle, or -1 if not found
    */
    private static int materialLookup(String name, ParseRuntimeContext context) {
        for (int i = 0; context.materials != null && i < context.materials.size(); i++) {
            MgfMaterialDefinition m = context.materials.get(i);
            if (m != null && m.getName().equals(name)) {
                return i;
            }
        }
        return -1;
    }

    private static void selectMaterial(int handle, ParseRuntimeContext context) {
        context.currentMaterial = context.materials.get(handle);
        context.materialState.currentMaterial = context.currentMaterial;
        context.geometryBuildState.sceneBuilder.selectMaterial(handle);
    }

    private static ColorRgb addColor(ColorRgb a, ColorRgb b) {
        return new ColorRgb(a.getR() + b.getR(), a.getG() + b.getG(), a.getB() + b.getB());
    }

    private static ColorRgb scaleColor(ColorRgb c, double s) {
        return new ColorRgb(c.getR() * s, c.getG() * s, c.getB() * s);
    }

    private static boolean isBlack(ColorRgb c) {
        return Math.abs(c.getR()) < VSDK.EPSILON
            && Math.abs(c.getG()) < VSDK.EPSILON
            && Math.abs(c.getB()) < VSDK.EPSILON;
    }

    private static ColorRgb gray(ColorRgb c, Cie colorSpace) {
        return new ColorRgb(
            colorSpace.spectrumGray(c.getR(), c.getG(), c.getB()),
            colorSpace.spectrumGray(c.getR(), c.getG(), c.getB()),
            colorSpace.spectrumGray(c.getR(), c.getG(), c.getB()));
    }

    /**
    Returns true if the color was desaturated during clipping against the
    monitor gamut
    */
    private static boolean clipGamut(double[] rgb) {
        // Really SHOULD desaturate instead of just clipping!
        boolean desaturated = false;
        for ( int i = 0; i < 3; i++ ) {
            if ( rgb[i] < 0.0 ) {
                rgb[i] = 0.0;
                desaturated = true;
            }
        }
        return desaturated;
    }

    /**
    Translates mgf color into out color representation
    */
    private static ColorRgb mgfGetColor(ColorContext cin, double intensity, ParseRuntimeContext context, double epsilon) {
        double[] xyz = new double[3];
        double[] rgb = new double[3];

        cin.fixColorRepresentation(ColorContext.COLOR_XY_IS_SET_FLAG);
        if ( cin.cy > epsilon ) {
            xyz[0] = cin.cx / cin.cy * intensity;
            xyz[1] = 1.0 * intensity;
            xyz[2] = (1.0 - cin.cx - cin.cy) / cin.cy * intensity;
        } else {
            MgfEntityControl.doWarning("invalid color specification (Y<=0) ... setting to black", context);
            xyz[0] = 0.0;
            xyz[1] = 0.0;
            xyz[2] = 0.0;
        }

        if ( xyz[0] < 0.0 || xyz[1] < 0.0 || xyz[2] < 0.0 ) {
            MgfEntityControl.doWarning("invalid color specification (negative CIE XYZ components) ... clipping to zero", context);
            if ( xyz[0] < 0.0 ) {
                xyz[0] = 0.0;
            }
            if ( xyz[1] < 0.0 ) {
                xyz[1] = 0.0;
            }
            if ( xyz[2] < 0.0 ) {
                xyz[2] = 0.0;
            }
        }

        context.parserConfig.getColorSpace().transformColorFromXYZ2RGB(xyz, rgb);
        if ( MgfMaterialEntitySupport.clipGamut(rgb) ) {
            MgfEntityControl.doWarning("color desaturated during gamut clipping", context);
        }
        return new ColorRgb(rgb[0], rgb[1], rgb[2]);
    }

    private static void specSamples(ColorRgb col, double[] rgb) {
        rgb[0] = col.getR();
        rgb[1] = col.getG();
        rgb[2] = col.getB();
    }

    private static double colorMax(ColorRgb col) {
        // We should check every wavelength in the visible spectrum, but
        // as a first approximation, only the three RGB primary colors
        // are checked
        double[] samples = new double[NUMBER_OF_SAMPLES];

        MgfMaterialEntitySupport.specSamples(col, samples);

        double mx = -Double.MAX_VALUE;
        for ( int i = 0; i < NUMBER_OF_SAMPLES; i++ ) {
            if ( samples[i] > mx ) {
                mx = samples[i];
            }
        }

        return mx;
    }

    /**
    This routine checks whether the mgf material being used has changed. If it
    changed, this routine converts to our representation of materials and
    creates a new MATERIAL, which is added to the session material library.
    The routine returns true if the material being used has changed
    */
    public static void mgfGetCurrentMaterial(boolean allSurfacesSided, ParseRuntimeContext context, double epsilon) {
        MaterialContext currentMaterialContext = context.materialRepository.currentMaterialContext;
        final String materialName = context.currentMaterialName.isEmpty() ? "unnamed" : context.currentMaterialName;

        // Is it another material than the one used for the previous face ?? If not, the
        // material remains the same
        if ( context.currentMaterial != null && materialName.equals(context.currentMaterial.getName()) && currentMaterialContext.clock == 0 ) {
            return;
        }

        final int storedMaterial = MgfMaterialEntitySupport.materialLookup(materialName, context);
        if ( storedMaterial >= 0 && currentMaterialContext.clock == 0 ) {
            MgfMaterialEntitySupport.selectMaterial(storedMaterial, context);
            return;
        }

        // New material, or a material that changed. Convert intensities and chromaticities
        // to our color model
        ColorRgb Ed = MgfMaterialEntitySupport.mgfGetColor(currentMaterialContext.ed_c, currentMaterialContext.ed, context, epsilon);
        ColorRgb Rd = MgfMaterialEntitySupport.mgfGetColor(currentMaterialContext.rd_c, currentMaterialContext.rd, context, epsilon);
        ColorRgb Td = MgfMaterialEntitySupport.mgfGetColor(currentMaterialContext.td_c, currentMaterialContext.td, context, epsilon);
        ColorRgb Rs = MgfMaterialEntitySupport.mgfGetColor(currentMaterialContext.rs_c, currentMaterialContext.rs, context, epsilon);
        ColorRgb Ts = MgfMaterialEntitySupport.mgfGetColor(currentMaterialContext.ts_c, currentMaterialContext.ts, context, epsilon);
        ColorRgb A;

        // Check/correct range of reflectances and transmittances
        A = addColor(Rd, Rs);
        double a = MgfMaterialEntitySupport.colorMax(A);
        if ( a > 1.0 - epsilon ) {
            MgfEntityControl.doWarning("invalid material specification: total reflectance shall be < 1", context);
            a = (1.0 - epsilon) / a;
            Rd = scaleColor(Rd, a);
            Rs = scaleColor(Rs, a);
        }

        A = addColor(Td, Ts);
        a = MgfMaterialEntitySupport.colorMax(A);
        if ( a > 1.0 - epsilon ) {
            MgfEntityControl.doWarning("invalid material specification: total transmittance shall be < 1", context);
            a = (1.0 - epsilon) / a;
            Td = scaleColor(Td, a);
            Ts = scaleColor(Ts, a);
        }

        // Convert lumen / m^2 to W / m^2
        Ed = scaleColor(Ed, 1.0 / context.parserConfig.getColorSpace().getLuminousEfficacy());

        ColorRgb Es = new ColorRgb(0.0, 0.0, 0.0);

        double Nr;
        double Nt;

        // Specular power = (0.6/roughness)^2 (see mgf docs)
        if ( currentMaterialContext.rs_a != 0.0 ) {
            Nr = 0.6 / currentMaterialContext.rs_a;
            Nr *= Nr;
        } else {
            Nr = 0.0;
        }

        if ( currentMaterialContext.ts_a != 0.0 ) {
            Nt = 0.6 / currentMaterialContext.ts_a;
            Nt *= Nt;
        } else {
            Nt = 0.0;
        }

        if ( context.monochrome ) {
            final Cie colorSpace = context.parserConfig.getColorSpace();
            Ed = gray(Ed, colorSpace);
            Es = gray(Es, colorSpace);
            Rd = gray(Rd, colorSpace);
            Rs = gray(Rs, colorSpace);
            Td = gray(Td, colorSpace);
            Ts = gray(Ts, colorSpace);
        }

        PhongLobe emission = null;
        if ( !isBlack(Ed) || !isBlack(Es) ) {
            final double Ne = 0.0;
            emission = new PhongLobe(Ed, Es, (double)Ne);
        }

        PhongLobe reflection = null;
        if ( !isBlack(Rd) || !isBlack(Rs) ) {
            reflection = new PhongLobe(Rd, Rs, (double)Nr);
        }

        PhongLobe transmission = null;
        double refractionIndexReal = 1.0;
        double refractionIndexImaginary = 0.0;
        if ( !isBlack(Td) || !isBlack(Ts) ) {
            transmission = new PhongLobe(Td, Ts, (double)Nt);
            refractionIndexReal = currentMaterialContext.nr;
            refractionIndexImaginary = currentMaterialContext.ni;
        }

        MgfMaterialDefinition definition = new MgfMaterialDefinition(
            materialName,
            emission,
            reflection,
            transmission,
            refractionIndexReal,
            refractionIndexImaginary,
            allSurfacesSided || currentMaterialContext.sided);
        if ( context.materials == null ) {
            context.materials = new ArrayList<>();
            context.materialState.materials = context.materials;
        }
        context.materials.add(definition);
        final int handle = context.geometryBuildState.sceneBuilder.defineMaterial(definition);
        if ( handle != context.materials.size() - 1 ) {
            Logger.reportMessage("MgfMaterialEntitySupport", Logger.FATAL_ERROR, "mgfGetCurrentMaterial", "Scene builder material handles out of definition order");
        }
        MgfMaterialEntitySupport.selectMaterial(handle, context);

        // Reset the clock value to be aware of possible changes in future
        currentMaterialContext.clock = 0;
    }

    public static void initMaterialContextTables(ParseRuntimeContext context) {
        context.materialRepository.reset();
        context.currentMaterialName = "";
        context.materialState.currentMaterialName = "";
    }

    /**
This routine returns true if the current material has changed
    */
    public static boolean mgfMaterialChanged(MgfMaterialDefinition material, ParseRuntimeContext context) {
        final String materialName = context.currentMaterialName.isEmpty() ? "unnamed" : context.currentMaterialName;

        // Is it another material than the one used for the previous face? If not, the
        // current material context remains the same
        if (material != null && materialName.equals(material.getName()) &&
             context.materialRepository.currentMaterialContext.clock == 0) {
            return false;
        }

        return true;
    }

    /**
    Handle material entity
    */
    public static int handleMaterialEntity(ArrayList<String> av, ParseRuntimeContext context) {
        final int ac = av.size();
        int i;
        MaterialRegistryContext materials = context.materialRepository;
        MaterialContext currentMaterialContext = materials.currentMaterialContext;
        MaterialContext templateMaterial;

        switch (MgfEntityControl.mgfEntity(av.get(0), context)) {

            case EntityTypeContext.MGF_MATERIAL:
                // Get / set material context
                if (ac > 4) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (ac == 1) {
                    // Set unnamed material context
                    context.materialRepository.unNamedMaterialContext.copy(context.materialRepository.defaultMaterialContext);
                    currentMaterialContext = context.materialRepository.unNamedMaterialContext;
                    context.materialRepository.currentMaterialContext = currentMaterialContext;
                    context.currentMaterialName = "";
                    context.materialState.currentMaterialName = "";
                    return ParseErrorContext.MGF_OK;
                }
                if (!TokenValidationContext.isName(av.get(1))) {
                    return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContext = materials.find(av.get(1)); // Lookup context
                context.currentMaterialName = currentMaterialContext != null ? av.get(1) : "";
                context.materialState.currentMaterialName = context.currentMaterialName;
                context.materialRepository.currentMaterialContext = currentMaterialContext;
                if (ac == 2) {
                    // Re-establish previous context
                    if (currentMaterialContext == null) {
                        return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
                    }
                    return ParseErrorContext.MGF_OK;
                }
                if (av.get(2).length() != 1 || av.get(2).charAt(0) != '=') {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                if (currentMaterialContext == null) {
                    // Create new material
                    context.currentMaterialName = av.get(1);
                    context.materialState.currentMaterialName = context.currentMaterialName;
                    currentMaterialContext = materials.create(context.currentMaterialName);
                    context.materialRepository.currentMaterialContext = currentMaterialContext;
                    currentMaterialContext.clock = 0;
                }
                i = currentMaterialContext.clock;
                if (ac == 3) {
                    // Use default template
                    currentMaterialContext.copy(context.materialRepository.defaultMaterialContext);
                    currentMaterialContext.clock = i + 1;
                    return ParseErrorContext.MGF_OK;
                }
                templateMaterial = materials.find(av.get(3)); // Lookup template
                if (templateMaterial == null) {
                    return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
                }
                currentMaterialContext.copy(templateMaterial);
                currentMaterialContext.clock = i + 1;
                return ParseErrorContext.MGF_OK;

            case EntityTypeContext.IR:
                // Set index of refraction
                if (ac != 3) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!TokenValidationContext.isFloat(av.get(1)) || !TokenValidationContext.isFloat(av.get(2))) {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                currentMaterialContext.nr = Double.parseDouble(av.get(1));
                currentMaterialContext.ni = Double.parseDouble(av.get(2));
                if (currentMaterialContext.nr <= VSDK.EPSILON) {
                    return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContext.clock++;
                return ParseErrorContext.MGF_OK;

            case EntityTypeContext.RD:
                // Set diffuse reflectance
                if (ac != 2) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!TokenValidationContext.isFloat(av.get(1))) {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                currentMaterialContext.rd = Double.parseDouble(av.get(1));
                if (currentMaterialContext.rd < 0.0 || currentMaterialContext.rd > 1.0) {
                    return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContext.rd_c.copy(context.currentColor);
                currentMaterialContext.clock++;
                return ParseErrorContext.MGF_OK;

            case EntityTypeContext.ED:
                // Set diffuse emittance
                if (ac != 2) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!TokenValidationContext.isFloat(av.get(1))) {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                currentMaterialContext.ed = Double.parseDouble(av.get(1));
                if (currentMaterialContext.ed < 0.0) {
                    return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContext.ed_c.copy(context.currentColor);
                currentMaterialContext.clock++;
                return ParseErrorContext.MGF_OK;

            case EntityTypeContext.TD:
                // Set diffuse transmittance
                if (ac != 2) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!TokenValidationContext.isFloat(av.get(1))) {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                currentMaterialContext.td = Double.parseDouble(av.get(1));
                if (currentMaterialContext.td < 0.0 || currentMaterialContext.td > 1.0) {
                    return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContext.td_c.copy(context.currentColor);
                currentMaterialContext.clock++;
                return ParseErrorContext.MGF_OK;

            case EntityTypeContext.RS:
                // Set specular reflectance
                if (ac != 3) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!TokenValidationContext.isFloat(av.get(1)) || !TokenValidationContext.isFloat(av.get(2))) {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                currentMaterialContext.rs = Double.parseDouble(av.get(1));
                currentMaterialContext.rs_a = Double.parseDouble(av.get(2));
                if (currentMaterialContext.rs < 0.0 || currentMaterialContext.rs > 1.0 ||
                     currentMaterialContext.rs_a < 0.0) {
                    return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContext.rs_c.copy(context.currentColor);
                currentMaterialContext.clock++;
                return ParseErrorContext.MGF_OK;

            case EntityTypeContext.TS:
                // Set specular transmittance
                if (ac != 3) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!TokenValidationContext.isFloat(av.get(1)) || !TokenValidationContext.isFloat(av.get(2))) {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                currentMaterialContext.ts = Double.parseDouble(av.get(1));
                currentMaterialContext.ts_a = Double.parseDouble(av.get(2));
                if (currentMaterialContext.ts < 0.0 || currentMaterialContext.ts > 1.0 ||
                     currentMaterialContext.ts_a < 0.0) {
                    return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContext.ts_c.copy(context.currentColor);
                currentMaterialContext.clock++;
                return ParseErrorContext.MGF_OK;

            case EntityTypeContext.SIDES:
                // Set number of sides
                if (ac != 2) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!TokenValidationContext.isInt(av.get(1))) {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                i = Integer.parseInt(av.get(1));
                if (i == 1) {
                    currentMaterialContext.sided = true;
                } else if (i == 2) {
                    currentMaterialContext.sided = false;
                } else {
                    return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentMaterialContext.clock++;
                return ParseErrorContext.MGF_OK;

            default:
                break;
        }
        return ParseErrorContext.MGF_ERROR_UNKNOWN_ENTITY;
    }
}

import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { ColorContext } from "../context/ColorContext";
import { EntityTypeContext } from "../context/EntityTypeContext";
import { MaterialContext } from "../context/MaterialContext";
import { ParseErrorContext } from "../context/ParseErrorContext";
import { ParseRuntimeContext } from "../context/ParseRuntimeContext";
import { TokenValidationContext } from "../context/TokenValidationContext";
import { MgfEntityControl } from "./MgfEntityControl";
import { MgfMaterialDefinition } from "../mgfBuilder/MgfMaterialDefinition";
import { MgfSceneBuilder } from "../mgfBuilder/MgfSceneBuilder";
import { Logger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { VSDK } from "vitral/dist/vsdk/toolkit/common/VSDK";
import { Double } from "vitral/dist/java/lang/Double";
import { ColorRgb } from "vitral/dist/vsdk/toolkit/common/color/ColorRgb";
import { PhongLobe } from "vitral/dist/vsdk/toolkit/environment/material/PhongLobe";

export class MgfMaterialEntitySupport {
  private static readonly NUMBER_OF_SAMPLES = 3;

  private constructor() {
  }

  private static toColor(c: ColorRgbMutable): ColorRgb {
    return new ColorRgb(c.r, c.g, c.b);
  }

  /**
  Looks up the first material defined with the given name. Returns its index
  in the definition list, which is its scene builder handle, or -1 if not found
  */
  private static materialLookup(name: string, context: ParseRuntimeContext): number {
    for (let i = 0; context.materials !== null && i < context.materials.length; i++) {
      const material = context.materials[i]!;
      if (material !== null && material.getName() === name) {
        return i;
      }
    }
    return -1;
  }

  private static selectMaterial(handle: number, context: ParseRuntimeContext): void {
    context.currentMaterial = (context.materials as MgfMaterialDefinition[])[handle]!;
    context.materialState.currentMaterial = context.currentMaterial;
    (context.geometryBuildState.sceneBuilder as MgfSceneBuilder).selectMaterial(handle);
  }

  /**
  Translates mgf color into output color representation.
  */
  /**
  Returns true if the color was desaturated during clipping against the
  monitor gamut
  */
  private static clipGamut(rgb: number[]): boolean {
    // Really SHOULD desaturate instead of just clipping!
    let desaturated = false;
    for (let i = 0; i < 3; i++) {
      if (rgb[i]! < 0.0) {
        rgb[i] = 0.0;
        desaturated = true;
      }
    }
    return desaturated;
  }

  private static mgfGetColor(cin: ColorContext, intensity: number, colorOut: ColorRgbMutable, context: ParseRuntimeContext, epsilon: number): void {
    const xyz = [0.0, 0.0, 0.0];
    const rgb = [0.0, 0.0, 0.0];

    cin.fixColorRepresentation(ColorContext.COLOR_XY_IS_SET_FLAG);
    if (cin.cy > epsilon) {
      xyz[0] = cin.cx / cin.cy * intensity;
      xyz[1] = 1.0 * intensity;
      xyz[2] = (1.0 - cin.cx - cin.cy) / cin.cy * intensity;
    }
    else {
      MgfEntityControl.doWarning("invalid color specification (Y<=0) ... setting to black", context);
      xyz[0] = 0.0;
      xyz[1] = 0.0;
      xyz[2] = 0.0;
    }

    if (xyz[0] < 0.0 || xyz[1] < 0.0 || xyz[2] < 0.0) {
      MgfEntityControl.doWarning("invalid color specification (negative CIE XYZ components) ... clipping to zero", context);
      if (xyz[0] < 0.0) {
        xyz[0] = 0.0;
      }
      if (xyz[1] < 0.0) {
        xyz[1] = 0.0;
      }
      if (xyz[2] < 0.0) {
        xyz[2] = 0.0;
      }
    }

    context.parserConfig.getColorSpace().transformColorFromXYZ2RGB(xyz, rgb);
    if (MgfMaterialEntitySupport.clipGamut(rgb)) {
      MgfEntityControl.doWarning("color desaturated during gamut clipping", context);
    }
    colorOut.set(rgb[0]!, rgb[1]!, rgb[2]!);
  }

  private static specSamples(col: ColorRgbMutable, rgb: number[]): void {
    rgb[0] = col.r;
    rgb[1] = col.g;
    rgb[2] = col.b;
  }

  private static colorMax(col: ColorRgbMutable): number {
    // First approximation: evaluate only RGB primaries.
    const samples = [0.0, 0.0, 0.0];
    MgfMaterialEntitySupport.specSamples(col, samples);

    let mx = -Double.MAX_VALUE;
    for (let i = 0; i < MgfMaterialEntitySupport.NUMBER_OF_SAMPLES; i++) {
      if (samples[i]! > mx) {
        mx = samples[i]!;
      }
    }
    return mx;
  }

  /**
  Checks whether current MGF material changed and converts it to toolkit material.
  Returns true if material in use changed.
  */
  public static mgfGetCurrentMaterial(allSurfacesSided: boolean, context: ParseRuntimeContext, epsilon: number): void {
    const Ed = new ColorRgbMutable();
    const Es = new ColorRgbMutable();
    const Rd = new ColorRgbMutable();
    const Td = new ColorRgbMutable();
    const Rs = new ColorRgbMutable();
    const Ts = new ColorRgbMutable();
    const A = new ColorRgbMutable();
    const currentMaterialContext = context.materialRepository.currentMaterialContext as MaterialContext;
    const materialName = context.currentMaterialName.length === 0 ? "unnamed" : context.currentMaterialName;

    // If same material and unchanged context, keep it.
    if (context.currentMaterial !== null && materialName === context.currentMaterial.getName() && currentMaterialContext.clock === 0) {
      return;
    }

    const storedMaterial = MgfMaterialEntitySupport.materialLookup(materialName, context);
    if (storedMaterial >= 0 && currentMaterialContext.clock === 0) {
      MgfMaterialEntitySupport.selectMaterial(storedMaterial, context);
      return;
    }

    // Convert intensities and chromaticities.
    MgfMaterialEntitySupport.mgfGetColor(currentMaterialContext.ed_c, currentMaterialContext.ed, Ed, context, epsilon);
    MgfMaterialEntitySupport.mgfGetColor(currentMaterialContext.rd_c, currentMaterialContext.rd, Rd, context, epsilon);
    MgfMaterialEntitySupport.mgfGetColor(currentMaterialContext.td_c, currentMaterialContext.td, Td, context, epsilon);
    MgfMaterialEntitySupport.mgfGetColor(currentMaterialContext.rs_c, currentMaterialContext.rs, Rs, context, epsilon);
    MgfMaterialEntitySupport.mgfGetColor(currentMaterialContext.ts_c, currentMaterialContext.ts, Ts, context, epsilon);

    // Check/correct reflectances/transmittances.
    A.add(Rd, Rs);
    let a = MgfMaterialEntitySupport.colorMax(A);
    if (a > 1.0 - epsilon) {
      MgfEntityControl.doWarning("invalid material specification: total reflectance shall be < 1", context);
      a = (1.0 - epsilon) / a;
      Rd.scale(a);
      Rs.scale(a);
    }

    A.add(Td, Ts);
    a = MgfMaterialEntitySupport.colorMax(A);
    if (a > 1.0 - epsilon) {
      MgfEntityControl.doWarning("invalid material specification: total transmittance shall be < 1", context);
      a = (1.0 - epsilon) / a;
      Td.scale(a);
      Ts.scale(a);
    }

    // Convert lumen/m^2 to W/m^2.
    Ed.scale(1.0 / context.parserConfig.getColorSpace().getLuminousEfficacy());
    Es.clear();

    let Nr: number;
    let Nt: number;

    // Specular power = (0.6 / roughness)^2.
    if (currentMaterialContext.rs_a !== 0.0) {
      Nr = 0.6 / currentMaterialContext.rs_a;
      Nr *= Nr;
    }
    else {
      Nr = 0.0;
    }

    if (currentMaterialContext.ts_a !== 0.0) {
      Nt = 0.6 / currentMaterialContext.ts_a;
      Nt *= Nt;
    }
    else {
      Nt = 0.0;
    }

    if (context.monochrome) {
      const colorSpace = context.parserConfig.getColorSpace();
      Ed.setMonochrome(colorSpace.spectrumGray(Ed.r, Ed.g, Ed.b));
      Es.setMonochrome(colorSpace.spectrumGray(Es.r, Es.g, Es.b));
      Rd.setMonochrome(colorSpace.spectrumGray(Rd.r, Rd.g, Rd.b));
      Rs.setMonochrome(colorSpace.spectrumGray(Rs.r, Rs.g, Rs.b));
      Td.setMonochrome(colorSpace.spectrumGray(Td.r, Td.g, Td.b));
      Ts.setMonochrome(colorSpace.spectrumGray(Ts.r, Ts.g, Ts.b));
    }

    let emission: PhongLobe | null = null;
    if (!Ed.isBlack() || !Es.isBlack()) {
      const Ne = 0.0;
      emission = new PhongLobe(MgfMaterialEntitySupport.toColor(Ed), MgfMaterialEntitySupport.toColor(Es), Ne);
    }

    let reflection: PhongLobe | null = null;
    if (!Rd.isBlack() || !Rs.isBlack()) {
      reflection = new PhongLobe(MgfMaterialEntitySupport.toColor(Rd), MgfMaterialEntitySupport.toColor(Rs), Nr);
    }

    let transmission: PhongLobe | null = null;
    let refractionIndexReal = 1.0;
    let refractionIndexImaginary = 0.0;
    if (!Td.isBlack() || !Ts.isBlack()) {
      transmission = new PhongLobe(MgfMaterialEntitySupport.toColor(Td), MgfMaterialEntitySupport.toColor(Ts), Nt);
      refractionIndexReal = currentMaterialContext.nr;
      refractionIndexImaginary = currentMaterialContext.ni;
    }

    const definition = new MgfMaterialDefinition(
      materialName,
      emission,
      reflection,
      transmission,
      refractionIndexReal,
      refractionIndexImaginary,
      allSurfacesSided || currentMaterialContext.sided,
    );
    if (context.materials === null) {
      context.materials = [];
      context.materialState.materials = context.materials;
    }
    context.materials.push(definition);
    const handle = (context.geometryBuildState.sceneBuilder as MgfSceneBuilder).defineMaterial(definition);
    if (handle !== context.materials.length - 1) {
      Logger.reportMessage("MgfMaterialEntitySupport", Logger.FATAL_ERROR, "mgfGetCurrentMaterial", "Scene builder material handles out of definition order");
    }
    MgfMaterialEntitySupport.selectMaterial(handle, context);

    // Reset clock to track future changes.
    currentMaterialContext.clock = 0;
  }

  public static initMaterialContextTables(context: ParseRuntimeContext): void {
    context.materialRepository.reset();
    context.currentMaterialName = "";
    context.materialState.currentMaterialName = "";
  }

  /**
  Returns true if current material has changed.
  */
  public static mgfMaterialChanged(material: MgfMaterialDefinition | null, context: ParseRuntimeContext): boolean {
    const materialName = context.currentMaterialName.length === 0 ? "unnamed" : context.currentMaterialName;

    if (
      material !== null
      && materialName === material.getName()
      && (context.materialRepository.currentMaterialContext as MaterialContext).clock === 0
    ) {
      return false;
    }

    return true;
  }

  /**
  Handle material entity.
  */
  public static handleMaterialEntity(av: string[], context: ParseRuntimeContext): number {
    const ac = av.length;
    let i: number;
    const materials = context.materialRepository;
    let currentMaterialContext = materials.currentMaterialContext as MaterialContext;
    let templateMaterial: MaterialContext | null;

    switch (MgfEntityControl.mgfEntity(av[0]!, context)) {
      case EntityTypeContext.MGF_MATERIAL:
        // Get / set material context
        if (ac > 4) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (ac === 1) {
          // Set unnamed material context
          materials.unNamedMaterialContext.copy(materials.defaultMaterialContext);
          currentMaterialContext = materials.unNamedMaterialContext;
          materials.currentMaterialContext = currentMaterialContext;
          context.currentMaterialName = "";
          context.materialState.currentMaterialName = "";
          return ParseErrorContext.MGF_OK;
        }
        if (!TokenValidationContext.isName(av[1]!)) {
          return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        currentMaterialContext = materials.find(av[1]!) as MaterialContext; // Lookup context
        materials.currentMaterialContext = currentMaterialContext;
        context.currentMaterialName = currentMaterialContext !== null ? av[1]! : "";
        context.materialState.currentMaterialName = context.currentMaterialName;
        if (ac === 2) {
          // Re-establish previous context
          if (currentMaterialContext === null) {
            return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
          }
          return ParseErrorContext.MGF_OK;
        }
        if (av[2]!.length !== 1 || av[2]!.charAt(0) !== "=") {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        if (currentMaterialContext === null) {
          // Create new material
          context.currentMaterialName = av[1]!;
          context.materialState.currentMaterialName = context.currentMaterialName;
          currentMaterialContext = materials.create(context.currentMaterialName);
          materials.currentMaterialContext = currentMaterialContext;
          currentMaterialContext.clock = 0;
        }
        i = currentMaterialContext.clock;
        if (ac === 3) {
          // Use default template
          currentMaterialContext.copy(materials.defaultMaterialContext);
          currentMaterialContext.clock = i + 1;
          return ParseErrorContext.MGF_OK;
        }
        templateMaterial = materials.find(av[3]!); // Lookup template
        if (templateMaterial === null) {
          return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        currentMaterialContext.copy(templateMaterial);
        currentMaterialContext.clock = i + 1;
        return ParseErrorContext.MGF_OK;

      case EntityTypeContext.IR:
        // Set index of refraction
        if (ac !== 3) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!TokenValidationContext.isFloat(av[1]!) || !TokenValidationContext.isFloat(av[2]!)) {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        currentMaterialContext.nr = Number.parseFloat(av[1]!);
        currentMaterialContext.ni = Number.parseFloat(av[2]!);
        if (currentMaterialContext.nr <= VSDK.EPSILON) {
          return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        currentMaterialContext.clock++;
        return ParseErrorContext.MGF_OK;

      case EntityTypeContext.RD:
        // Set diffuse reflectance
        if (ac !== 2) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!TokenValidationContext.isFloat(av[1]!)) {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        currentMaterialContext.rd = Number.parseFloat(av[1]!);
        if (currentMaterialContext.rd < 0.0 || currentMaterialContext.rd > 1.0) {
          return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        currentMaterialContext.rd_c.copy(context.currentColor as ColorContext);
        currentMaterialContext.clock++;
        return ParseErrorContext.MGF_OK;

      case EntityTypeContext.ED:
        // Set diffuse emittance
        if (ac !== 2) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!TokenValidationContext.isFloat(av[1]!)) {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        currentMaterialContext.ed = Number.parseFloat(av[1]!);
        if (currentMaterialContext.ed < 0.0) {
          return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        currentMaterialContext.ed_c.copy(context.currentColor as ColorContext);
        currentMaterialContext.clock++;
        return ParseErrorContext.MGF_OK;

      case EntityTypeContext.TD:
        // Set diffuse transmittance
        if (ac !== 2) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!TokenValidationContext.isFloat(av[1]!)) {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        currentMaterialContext.td = Number.parseFloat(av[1]!);
        if (currentMaterialContext.td < 0.0 || currentMaterialContext.td > 1.0) {
          return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        currentMaterialContext.td_c.copy(context.currentColor as ColorContext);
        currentMaterialContext.clock++;
        return ParseErrorContext.MGF_OK;

      case EntityTypeContext.RS:
        // Set specular reflectance
        if (ac !== 3) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!TokenValidationContext.isFloat(av[1]!) || !TokenValidationContext.isFloat(av[2]!)) {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        currentMaterialContext.rs = Number.parseFloat(av[1]!);
        currentMaterialContext.rs_a = Number.parseFloat(av[2]!);
        if (currentMaterialContext.rs < 0.0 || currentMaterialContext.rs > 1.0 || currentMaterialContext.rs_a < 0.0) {
          return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        currentMaterialContext.rs_c.copy(context.currentColor as ColorContext);
        currentMaterialContext.clock++;
        return ParseErrorContext.MGF_OK;

      case EntityTypeContext.TS:
        // Set specular transmittance
        if (ac !== 3) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!TokenValidationContext.isFloat(av[1]!) || !TokenValidationContext.isFloat(av[2]!)) {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        currentMaterialContext.ts = Number.parseFloat(av[1]!);
        currentMaterialContext.ts_a = Number.parseFloat(av[2]!);
        if (currentMaterialContext.ts < 0.0 || currentMaterialContext.ts > 1.0 || currentMaterialContext.ts_a < 0.0) {
          return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        currentMaterialContext.ts_c.copy(context.currentColor as ColorContext);
        currentMaterialContext.clock++;
        return ParseErrorContext.MGF_OK;

      case EntityTypeContext.SIDES:
        // Set number of sides
        if (ac !== 2) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!TokenValidationContext.isInt(av[1]!)) {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        i = Number.parseInt(av[1]!, 10);
        if (i === 1) {
          currentMaterialContext.sided = true;
        }
        else if (i === 2) {
          currentMaterialContext.sided = false;
        }
        else {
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

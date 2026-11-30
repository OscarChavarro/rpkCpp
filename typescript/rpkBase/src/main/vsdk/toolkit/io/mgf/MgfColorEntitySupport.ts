import { ColorContext } from "../context/ColorContext";
import { EntityTypeContext } from "../context/EntityTypeContext";
import { ParseErrorContext } from "../context/ParseErrorContext";
import { ParseRuntimeContext } from "../context/ParseRuntimeContext";
import { TokenValidationContext } from "../context/TokenValidationContext";
import { MgfEntityControl } from "./MgfEntityControl";
import { VSDK } from "vitral/dist/vsdk/toolkit/common/VSDK";

export class MgfColorEntitySupport {
  private constructor() {
  }

  /**
  Handle color entity
  */
  public static handleColorEntity(av: string[], context: ParseRuntimeContext): number {
    const ac = av.length;
    let i: number;
    let wSum: number;
    const colors = context.colorRepository;
    let templateColor: ColorContext | null;

    switch (MgfEntityControl.mgfEntity(av[0]!, context)) {
      case EntityTypeContext.COLOR:
        // Get/set color context
        if (ac > 4) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (ac === 1) {
          // Set unnamed color context
          (context.unNamedColorContext as ColorContext).copy(ColorContext.DEFAULT_COLOR_CONTEXT);
          context.currentColor = context.unNamedColorContext;
          context.colorRepository.currentColor = context.currentColor;
          return ParseErrorContext.MGF_OK;
        }
        if (!TokenValidationContext.isName(av[1]!)) {
          return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        context.currentColor = colors.find(av[1]!); // Lookup context
        colors.currentColor = context.currentColor;
        if (ac === 2) {
          // Re-establish previous context
          if (context.currentColor === null) {
            return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
          }
          return ParseErrorContext.MGF_OK;
        }
        if (av[2]!.length !== 1 || av[2]!.charAt(0) !== "=") {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        if (context.currentColor === null) {
          // Create new color context
          context.currentColor = colors.create(av[1]!);
          colors.currentColor = context.currentColor;
          context.currentColor.clock = 0;
        }
        i = context.currentColor.clock;
        if (ac === 3) {
          // Use default template
          context.currentColor.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
          context.currentColor.clock = i + 1;
          return ParseErrorContext.MGF_OK;
        }
        templateColor = colors.find(av[3]!); // Lookup template
        if (templateColor === null) {
          return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        context.currentColor.copy(templateColor);
        context.currentColor.clock = i + 1;
        return ParseErrorContext.MGF_OK;
      case EntityTypeContext.CXY:
        // Assign CIE XY value
        if (ac !== 3) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!TokenValidationContext.isFloat(av[1]!) || !TokenValidationContext.isFloat(av[2]!)) {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        if (context.currentColor === null) {
          return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        context.currentColor.cx = Number.parseFloat(av[1]!);
        context.currentColor.cy = Number.parseFloat(av[2]!);
        context.currentColor.flags = (ColorContext.COLOR_DEFINED_WITH_XY_FLAG | ColorContext.COLOR_XY_IS_SET_FLAG);
        if (
          context.currentColor.cx < 0.0
          || context.currentColor.cy < 0.0
          || context.currentColor.cx + context.currentColor.cy > 1.0
        ) {
          return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        context.currentColor.clock++;
        return ParseErrorContext.MGF_OK;
      case EntityTypeContext.C_SPEC:
        // Assign spectral values
        if (ac < 5) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!TokenValidationContext.isFloat(av[1]!) || !TokenValidationContext.isFloat(av[2]!)) {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        if (context.currentColor === null) {
          return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        return context.currentColor.setSpectrum(
          Number.parseFloat(av[1]!),
          Number.parseFloat(av[2]!),
          av,
          3,
          VSDK.EPSILON
        );
      case EntityTypeContext.CCT:
        // Assign black body spectrum
        if (ac !== 2) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!TokenValidationContext.isFloat(av[1]!)) {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        if (context.currentColor === null) {
          return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        return context.currentColor.setBlackBodyTemperature(Number.parseFloat(av[1]!));
      case EntityTypeContext.C_MIX:
        // Mix colors
        if (ac < 5 || ((ac - 1) % 2) !== 0) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!TokenValidationContext.isFloat(av[1]!)) {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        wSum = Number.parseFloat(av[1]!);
        templateColor = colors.find(av[2]!);
        if (templateColor === null || context.currentColor === null) {
          return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        context.currentColor.copy(templateColor);
        for (i = 3; i < ac; i += 2) {
          if (!TokenValidationContext.isFloat(av[i]!)) {
            return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
          }
          const w = Number.parseFloat(av[i]!);
          const mixedColor = colors.find(av[i + 1]!);
          if (mixedColor === null) {
            return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
          }
          context.currentColor.mixColors(
            wSum,
            context.currentColor,
            w,
            mixedColor,
          );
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
  public static initColorContextTables(context: ParseRuntimeContext): void {
    context.colorRepository.reset();
    context.currentColor = context.colorRepository.currentColor;
    context.unNamedColorContext = context.colorRepository.unNamedColorContext;
  }
}

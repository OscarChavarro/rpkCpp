import { VSDK } from "../../../common/VSDK.js";
import type { ArrayList } from "../../../../../java/util/ArrayList.js";
import { MgfColor } from "./MgfColor.js";
import { MgfError } from "./MgfError.js";
import { _MgfEntity } from "./_MgfEntity.js";
import { _MgfEntityControl } from "./_MgfEntityControl.js";
import type { _MgfReaderState } from "./_MgfReaderState.js";
import { _MgfTokenValidator } from "./_MgfTokenValidator.js";

export class _MgfColorEntitySupport {
    private constructor() {}

    /**
    Handle color entity
    */
    public static handleColorEntity(av: ArrayList<string>, state: _MgfReaderState): number {
        const ac = av.size();
        const colors = state.getColors();
        let templateColor: MgfColor | null;
        switch (_MgfEntity.number(av.get(0))) {
            case _MgfEntity.COLOR:
                // Get/set color context
                if (ac > 4) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (ac === 1) {
                    // Set unnamed color context
                    colors.selectUnnamed();
                    return MgfError.MGF_OK;
                }
                if (!_MgfTokenValidator.isName(av.get(1))) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                colors.setCurrent(colors.find(av.get(1))); // Lookup context
                if (ac === 2) {
                    // Re-establish previous context
                    if (colors.getCurrentColor() === null) {
                        return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                    }
                    return MgfError.MGF_OK;
                }
                if (av.get(2) !== "=") {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                if (colors.getCurrentColor() === null) {
                    // Create new color context
                    colors.setCurrent(colors.create(av.get(1)));
                }
                if (ac === 3) {
                    // Use default template
                    colors.getCurrentColor()!.assign(MgfColor.getDefault());
                    return MgfError.MGF_OK;
                }
                templateColor = colors.find(av.get(3)); // Lookup template
                if (templateColor === null) {
                    return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                }
                colors.getCurrentColor()!.assign(templateColor);
                return MgfError.MGF_OK;
            case _MgfEntity.CXY: {
                // Assign CIE XY value
                if (ac !== 3) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!_MgfTokenValidator.isFloat(av.get(1)) || !_MgfTokenValidator.isFloat(av.get(2))) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                const x = _MgfTokenValidator.parseFloat(av.get(1));
                const y = _MgfTokenValidator.parseFloat(av.get(2));
                const insideLocus = MgfColor.isInsideSpectralLocus(x, y);
                if (!insideLocus && state.getConfiguration().isStrict()) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                const status = colors.getCurrentColor()!.setChromaticity(x, y);
                if (status === MgfError.MGF_OK && !insideLocus) {
                    _MgfEntityControl.doWarning("cxy outside the spectral locus, kept as given", state);
                }
                return status;
            }
            case _MgfEntity.C_SPEC:
                // Assign spectral values
                if (ac < 5) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!_MgfTokenValidator.isFloat(av.get(1)) || !_MgfTokenValidator.isFloat(av.get(2))) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                return colors
                    .getCurrentColor()!
                    .setSpectrum(
                        _MgfTokenValidator.parseFloat(av.get(1)),
                        _MgfTokenValidator.parseFloat(av.get(2)),
                        av,
                        3,
                        VSDK.EPSILON,
                    );
            case _MgfEntity.CCT:
                // Assign black body spectrum
                if (ac !== 2) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!_MgfTokenValidator.isFloat(av.get(1))) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                return colors
                    .getCurrentColor()!
                    .setBlackBodyTemperatureInKelvin(_MgfTokenValidator.parseFloat(av.get(1)));
            case _MgfEntity.C_MIX: {
                // Mix colors
                if (ac < 5 || (ac - 1) % 2 !== 0) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (!_MgfTokenValidator.isFloat(av.get(1))) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                let wSum = _MgfTokenValidator.parseFloat(av.get(1));
                templateColor = colors.find(av.get(2));
                if (templateColor === null) {
                    return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                }
                const current = colors.getCurrentColor()!;
                current.assign(templateColor);
                for (let i = 3; i < ac; i += 2) {
                    if (!_MgfTokenValidator.isFloat(av.get(i))) {
                        return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                    }
                    const w = _MgfTokenValidator.parseFloat(av.get(i));
                    const mixedColor = colors.find(av.get(i + 1));
                    if (mixedColor === null) {
                        return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                    }
                    current.mix(wSum, current, w, mixedColor);
                    wSum += w;
                }
                if (wSum <= 0.0) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                return MgfError.MGF_OK;
            }
            default:
                break;
        }
        return MgfError.MGF_ERROR_UNKNOWN_ENTITY;
    }

    /**
    Empty context tables
    */
    public static initColorContextTables(state: _MgfReaderState): void {
        state.getColors().reset();
    }
}

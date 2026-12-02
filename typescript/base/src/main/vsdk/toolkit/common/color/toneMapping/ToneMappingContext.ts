import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { Cie } from "../Cie.js";
import { ColorRgb } from "../ColorRgb.js";
import { ToneMapAdaptationMethod } from "./ToneMapAdaptationMethod.js";
import { ToneMap } from "./ToneMap.js";

export class ToneMappingContext {
    // Gamma correction table
    public static readonly GAMMA_TABLE_BITS = 12;
    public static readonly GAMMA_TABLE_SIZE = (1 << ToneMappingContext.GAMMA_TABLE_BITS) + 1;

    private static readonly DEFAULT_GAMMA = 1.7;
    private static readonly DEFAULT_TM_LWA = 10.0;
    private static readonly DEFAULT_TM_LD_MAXIMUM = 100.0;
    private static readonly DEFAULT_TM_C_MAXIMUM = 50.0;

    // Fixed radiance rescaling before tone mapping
    public brightnessAdjust = 0.0; // Brightness adjustment factor
    public powBrightnessAdjust = 0.0; // pow(2, brightnessAdjust)

    // Variable / non-linear radiance rescaling parameters
    public staticAdaptationMethod: ToneMapAdaptationMethod = ToneMapAdaptationMethod.TMA_NONE;
    public realWorldAdaptionLuminance = 0.0;
    public referenceLuminance = 0.0; // Of the lightness operator (cd/m^2), estimated when the scene is built
    public maximumDisplayLuminance = 0.0;
    public maximumDisplayContrast = 0.0;

    // Display RGB mapping (corrects display non-linear response)
    public gamma: ColorRgb = new ColorRgb(); // Gamma factors for red, green, blue
    public gammaTab: number[][] = [
        new Array<number>(ToneMappingContext.GAMMA_TABLE_SIZE).fill(0.0),
        new Array<number>(ToneMappingContext.GAMMA_TABLE_SIZE).fill(0.0),
        new Array<number>(ToneMappingContext.GAMMA_TABLE_SIZE).fill(0.0),
    ]; // Gamma correction tables for red, green and blue

    private colorSpace: Cie;

    public constructor(epsilon: number) {
        // Monitor primaries and white point
        this.colorSpace = new Cie(0.64, 0.33, 0.29, 0.6, 0.15, 0.06, 0.333333333333, 0.333333333333);

        this.brightnessAdjust = 0.0;
        this.powBrightnessAdjust = JavaMath.pow(2.0, this.brightnessAdjust);

        this.staticAdaptationMethod = ToneMapAdaptationMethod.TMA_MEDIAN;
        this.realWorldAdaptionLuminance = ToneMappingContext.DEFAULT_TM_LWA;
        this.maximumDisplayLuminance = ToneMappingContext.DEFAULT_TM_LD_MAXIMUM;
        this.maximumDisplayContrast = ToneMappingContext.DEFAULT_TM_C_MAXIMUM;

        this.gamma = new ColorRgb(
            ToneMappingContext.DEFAULT_GAMMA,
            ToneMappingContext.DEFAULT_GAMMA,
            ToneMappingContext.DEFAULT_GAMMA,
        );
        ToneMap.recomputeGammaTables(this, this.gamma, epsilon);
    }

    // Conversion from radiance (COLOR type) to display RGB: monitor primary
    // colors and white point
    public getColorSpace(): Cie {
        return this.colorSpace;
    }
    public setColorSpace(inColorSpace: Cie): void {
        this.colorSpace = inColorSpace;
    }
}

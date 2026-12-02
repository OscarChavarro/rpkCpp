import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { Logger } from "../../logging/Logger.js";
import { Cie } from "../Cie.js";
import { ColorRgb } from "../ColorRgb.js";
import { ToneMappingContext } from "./ToneMappingContext.js";

/**
Most of the functions have similar meaning as for a radiance or ray-tracing method
*/
export abstract class ToneMap {
    private static activeToneMap: ToneMap | null = null;
    private colorSpace: Cie;

    public constructor() {
        this.colorSpace = new Cie();
    }

    protected getColorSpace(): Cie {
        return this.colorSpace;
    }

    /**
    Computes the parameters of the concrete operator from the context
    */
    protected abstract initParameters(toneMapOptions: ToneMappingContext): void;

    /**
    Takes the display color space of the context, then lets the concrete
    operator compute its parameters
    */
    public init(toneMapOptions: ToneMappingContext): void {
        this.colorSpace = toneMapOptions.getColorSpace();
        this.initParameters(toneMapOptions);
    }

    private static gammaTableEntry(x: number): number {
        return Math.trunc(x * (1 << ToneMappingContext.GAMMA_TABLE_BITS));
    }

    public static toneMappingGammaCorrection(rgb: ColorRgb, toneMapOptions: ToneMappingContext): ColorRgb {
        return new ColorRgb(
            toneMapOptions.gammaTab[0]![ToneMap.gammaTableEntry(rgb.getR())]!,
            toneMapOptions.gammaTab[1]![ToneMap.gammaTableEntry(rgb.getG())]!,
            toneMapOptions.gammaTab[2]![ToneMap.gammaTableEntry(rgb.getB())]!,
        );
    }

    private static toneMapScaleForDisplay(radiance: ColorRgb): ColorRgb {
        if (ToneMap.activeToneMap === null) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "ToneMap::toneMapScaleForDisplay", "No active tone map");
        }
        return ToneMap.activeToneMap!.scaleForDisplay(radiance);
    }

    /**
    Transforms luminance from cd/m^2 to lamberts: 1 L = (1 / pi) 10^4 cd/m^2.
    Luminance in lamberts is needed for example by algorithms that are based
    on experiments of Stevens and Stevens (original Tumblin-Rushmeier tone
    operator, [TUMB1993] Equation (8a)). The original RenderPark code cites
    "Glassner's book, table 13.3" for the rule, most likely A.S. Glassner,
    Principles of Digital Image Synthesis, Morgan Kaufmann, 1995.
    */
    protected static tmoCandelaLambert(a: number): number {
        return a * JavaMath.PI * 1e-4;
    }

    /**
    Transforms luminance from lamberts to cd/m^2.
    */
    protected static tmoLambertCandela(a: number): number {
        return a / (JavaMath.PI * 1e-4);
    }

    private static recomputeGammaTable(
        toneMapOptions: ToneMappingContext,
        index: number,
        gamma: number,
        epsilon: number,
    ): void {
        if (gamma <= epsilon) {
            gamma = 1.0;
        }
        const table = toneMapOptions.gammaTab[index]!;
        for (let i = 0; i <= 1 << ToneMappingContext.GAMMA_TABLE_BITS; i++) {
            table[i] = JavaMath.pow(i / (1 << ToneMappingContext.GAMMA_TABLE_BITS), 1.0 / gamma);
        }
    }

    /**
    Recomputes gamma tables for the given gamma values for red, green and blue
    */
    public static recomputeGammaTables(toneMapOptions: ToneMappingContext, gamma: ColorRgb, epsilon: number): void {
        ToneMap.recomputeGammaTable(toneMapOptions, 0, gamma.getR(), epsilon);
        ToneMap.recomputeGammaTable(toneMapOptions, 1, gamma.getG(), epsilon);
        ToneMap.recomputeGammaTable(toneMapOptions, 2, gamma.getB(), epsilon);
    }

    public static setActiveToneMap(toneMap: ToneMap | null): void {
        ToneMap.activeToneMap = toneMap;
    }

    public static radianceToRgb(color: ColorRgb, toneMapOptions: ToneMappingContext): ColorRgb {
        const scaled = ToneMap.toneMapScaleForDisplay(color.multiply(toneMapOptions.powBrightnessAdjust));
        const r = scaled.getR();
        const g = scaled.getG();
        const b = scaled.getB();
        return new ColorRgb(
            r < 0.0 ? 0.0 : r > 1.0 ? 1.0 : r,
            g < 0.0 ? 0.0 : g > 1.0 ? 1.0 : g,
            b < 0.0 ? 0.0 : b > 1.0 ? 1.0 : b,
        );
    }

    /**
    Maps the real world colour "radiance" to the display luminance the
    operator gives it, before the division by the maximum display luminance
    and the clipping that scaleForDisplay applies. No algorithm calls it at
    present.
    */
    public abstract scaleForComputations(radiance: ColorRgb): ColorRgb;

    /**
    Full tone mapping to display values. Transforms real world luminance of
    colour specified by "radiance" into corresponding display input
    values. The result has to be clipped to <0,1> afterwards.
    */
    public abstract scaleForDisplay(radiance: ColorRgb): ColorRgb;
}

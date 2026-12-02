package vsdk.toolkit.common.color.toneMapping;

import vsdk.toolkit.common.color.Cie;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;

/**
Most of the functions have similar meaning as for a radiance or ray-tracing method
*/
public abstract class ToneMap
{
    private static ToneMap activeToneMap = null;
    private Cie colorSpace;

    public ToneMap()
    {
        colorSpace = new Cie();
    }

    protected Cie getColorSpace() { return colorSpace; }

    /**
    Computes the parameters of the concrete operator from the context
    */
    protected abstract void initParameters(ToneMappingContext toneMapOptions);

    /**
    Takes the display color space of the context, then lets the concrete
    operator compute its parameters
    */
    public void init(ToneMappingContext toneMapOptions)
    {
        colorSpace = toneMapOptions.getColorSpace();
        initParameters(toneMapOptions);
    }

    /**
    Maps the real world colour "radiance" to the display luminance the
    operator gives it, before the division by the maximum display luminance
    and the clipping that scaleForDisplay applies. No algorithm calls it at
    present.
    */
    public abstract ColorRgb scaleForComputations(ColorRgb radiance);

    /**
    Full tone mapping to display values. Transforms real world luminance of
    colour specified by "radiance" into corresponding display input
    values. The result has to be clipped to <0,1> afterwards.
    */
    public abstract ColorRgb scaleForDisplay(ColorRgb radiance);

    private static int gammaTableEntry(double x)
    {
        return (int)(x * (double)(1 << ToneMappingContext.GAMMA_TABLE_BITS));
    }

    public static ColorRgb toneMappingGammaCorrection(ColorRgb rgb, ToneMappingContext toneMapOptions)
    {
        return new ColorRgb(
            toneMapOptions.gammaTab[0][gammaTableEntry(rgb.getR())],
            toneMapOptions.gammaTab[1][gammaTableEntry(rgb.getG())],
            toneMapOptions.gammaTab[2][gammaTableEntry(rgb.getB())]);
    }

    private static ColorRgb toneMapScaleForDisplay(ColorRgb radiance)
    {
        if ( activeToneMap == null ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "ToneMap.toneMapScaleForDisplay", "No active tone map");
        }
        return activeToneMap.scaleForDisplay(radiance);
    }

    /**
    Transforms luminance from cd/m^2 to lamberts: 1 L = (1 / pi) 10^4 cd/m^2.
    Luminance in lamberts is needed for example by algorithms that are based
    on experiments of Stevens and Stevens (original Tumblin-Rushmeier tone
    operator, [TUMB1993] Equation (8a)). The original RenderPark code cites
    "Glassner's book, table 13.3" for the rule, most likely A.S. Glassner,
    Principles of Digital Image Synthesis, Morgan Kaufmann, 1995.
    */
    protected static double tmoCandelaLambert(double a)
    {
        return a * Math.PI * 1e-4;
    }

    /**
    Transforms luminance from lamberts to cd/m^2.
    */
    protected static double tmoLambertCandela(double a)
    {
        return a / (Math.PI * 1e-4);
    }

    private static void recomputeGammaTable(ToneMappingContext toneMapOptions, int index, double gamma, double epsilon)
    {
        if ( gamma <= epsilon ) {
            gamma = 1.0;
        }
        for ( int i = 0; i <= (1 << ToneMappingContext.GAMMA_TABLE_BITS); i++ ) {
            toneMapOptions.gammaTab[index][i] =
                Math.pow((double)i / (double)(1 << ToneMappingContext.GAMMA_TABLE_BITS),
                1.0 / gamma);
        }
    }

    /**
    Recomputes gamma tables for the given gamma values for red, green and blue
    */
    public static void recomputeGammaTables(ToneMappingContext toneMapOptions, ColorRgb gamma, double epsilon)
    {
        ToneMap.recomputeGammaTable(toneMapOptions, 0, gamma.getR(), epsilon);
        ToneMap.recomputeGammaTable(toneMapOptions, 1, gamma.getG(), epsilon);
        ToneMap.recomputeGammaTable(toneMapOptions, 2, gamma.getB(), epsilon);
    }

    public static void setActiveToneMap(ToneMap toneMap)
    {
        activeToneMap = toneMap;
    }

    public static ColorRgb radianceToRgb(ColorRgb color, ToneMappingContext toneMapOptions)
    {
        final ColorRgb scaled = toneMapScaleForDisplay(color.multiply(toneMapOptions.powBrightnessAdjust));
        final double r = scaled.getR();
        final double g = scaled.getG();
        final double b = scaled.getB();
        return new ColorRgb(r < 0.0 ? 0.0 : (r > 1.0 ? 1.0 : r),
                            g < 0.0 ? 0.0 : (g > 1.0 ? 1.0 : g),
                            b < 0.0 ? 0.0 : (b > 1.0 ? 1.0 : b));
    }
}

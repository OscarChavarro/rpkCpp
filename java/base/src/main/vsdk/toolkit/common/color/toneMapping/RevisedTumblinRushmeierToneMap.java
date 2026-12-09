package vsdk.toolkit.common.color.toneMapping;

import vsdk.toolkit.common.color.ColorRgb;

/**
References:

[TUMB1999b] J. Tumblin, J.K. Hodgins, B.K. Guenter. Two Methods for Display of High
Contrast Images, ACM Transactions on Graphics, 18:1, 1999, pp. 56-94.
PDF: doc/references/[TUMB1999b]_*.pdf
Section 5, Equations (15) to (20): the revised Tumblin-Rushmeier operator
    L_d = m(L_wa) L_da (L_w / L_wa)^(gamma_w / gamma_d)               (17)
All luminances in cd/m^2.
*/
public final class RevisedTumblinRushmeierToneMap extends ToneMap
{
    private double gammaRatio;
    private double comp;
    private double display;
    private double lwaRTR;
    private double ldaRTR;

    public RevisedTumblinRushmeierToneMap()
    {
        gammaRatio = 0.0;
        comp = 0.0;
        display = 0.0;
        lwaRTR = 0.0;
        ldaRTR = 0.0;
    }

    @Override
    protected void initParameters(ToneMappingContext toneMapOptions)
    {
        // World adaptation L_wa, used again by every mapping in Equation (17)
        lwaRTR = toneMapOptions.realWorldAdaptionLuminance;
        final double maximumDisplayLuminance = toneMapOptions.maximumDisplayLuminance;
        final double maximumDisplayContrast = toneMapOptions.maximumDisplayContrast;

        // Display adaptation L_da = L_dmax / sqrt(C_max), as [TUMB1993](14)
        ldaRTR = maximumDisplayLuminance / Math.sqrt(maximumDisplayContrast);

        // Equations [TUMB1999b](16) and (17): exponent gamma_w / gamma_d, with
        // gamma_w = gamma(L_wa) and gamma_d = gamma(L_da) from Equation (18)
        gammaRatio = stevensGamma(lwaRTR) / stevensGamma(ldaRTR);

        // Equation [TUMB1999b](20): gamma_wd = gamma_w / (1.855 + 0.4 log(L_da)).
        // The paper does not print the base of this logarithm; base 10 is taken
        // as in Equation (18). The original RenderPark code used the natural
        // logarithm here.
        final double gwd = stevensGamma(lwaRTR) / (1.855 + 0.4 * Math.log10(ldaRTR));

        // Equation [TUMB1999b](19): m(L_wa) = sqrt(C_max)^(gamma_wd - 1),
        // stored premultiplied by L_da as the factor m(L_wa) L_da of Equation (17)
        comp = Math.pow(Math.sqrt(maximumDisplayContrast), gwd - 1) * ldaRTR;

        // Display input in [0, 1]: L_d / L_dmax
        display = comp / maximumDisplayLuminance;
    }

    /**
    Display luminance for the world luminance of "radiance", Equation
    [TUMB1999b](17), applied as a scale of the colour
    */
    @Override
    public ColorRgb scaleForComputations(ColorRgb radiance)
    {
        final double rwl = getColorSpace().spectrumLuminance(radiance.getR(), radiance.getG(), radiance.getB());
        double scale;

        if ( rwl > 0.0 ) {
            // Equation [TUMB1999b](17) in multiplicative scale form
            scale = comp * Math.pow(rwl / lwaRTR, gammaRatio) / rwl;
        }
        else {
            scale = 0.0;
        }

        return radiance.multiply(scale);
    }

    /**
    Display input L_d / L_dmax, Equation [TUMB1999b](17). As in
    TumblinRushmeierToneMap.scaleForDisplay, the world luminance is taken as
    pi times the luminance of "radiance", a factor that comes from the original
    RenderPark code and has no source in [TUMB1999b]
    */
    @Override
    public ColorRgb scaleForDisplay(ColorRgb radiance)
    {
        final double rwl = Math.PI * getColorSpace().spectrumLuminance(radiance.getR(), radiance.getG(), radiance.getB());
        final double efficacyInLumensPerWatt = getColorSpace().getEfficacyInLumensPerWatt();
        final ColorRgb photometric = radiance.multiply(efficacyInLumensPerWatt * Math.PI);

        double scale;
        if ( rwl > 0.0 ) {
            // Equation [TUMB1999b](17) in multiplicative scale form
            scale = display * Math.pow(rwl / lwaRTR, gammaRatio) / rwl;
        }
        else {
            scale = 0.0;
        }

        return photometric.multiply(scale);
    }

    private static double stevensGamma(double lum)
    {
        if ( lum > 100.0 ) {
            return 2.655;
        }
        else {
            // Equation [TUMB1999b](18): gamma(L_a), at most 2.655 above 100 cd/m^2
            // and tending to zero at the threshold of vision
            return 1.855 + 0.4 * Math.log10(lum + 2.3e-5);
        }
    }
}

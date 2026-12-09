package vsdk.toolkit.common.color.toneMapping;

import vsdk.toolkit.common.color.ColorRgb;

/**
References:

[TUMB1993] J. Tumblin, H.E. Rushmeier. Tone Reproduction for Realistic Images,
IEEE Computer Graphics and Applications, 13:6, 1993, pp. 42-48.
PDF: doc/references/[TUMB1993]_*.pdf

[COHE1993] M.F. Cohen, J.R. Wallace. Radiosity and Realistic Image Synthesis,
Academic Press, 1993, section 9.5 retells this operator. Its Equation
(9.16) prints the alpha slope as 0.41: an erratum, the primary source
[TUMB1993](9) gives 0.4, which is used here.
PDF: doc/references/[COHE1993]_*.pdf

The observer model of [TUMB1993] works in lamberts (Stevens' data, Equation
(8a)), hence the tmoCandelaLambert conversions. The display gamma 1/gamma_d
of Equation (15) is not applied here, but by the gamma tables of the
tone mapping context.
*/
public final class TumblinRushmeierToneMap extends ToneMap
{
    private double invCMaximum;
    private double lrwmComp;
    private double lrwmDisplay;
    private double lrwExponent;
    private double lda;

    public TumblinRushmeierToneMap()
    {
        invCMaximum = 0.0;
        lrwmComp = 0.0;
        lrwmDisplay = 0.0;
        lrwExponent = 0.0;
        lda = 0.0;
    }

    @Override
    protected void initParameters(ToneMappingContext toneMapOptions)
    {
        final double lwa = toneMapOptions.realWorldAdaptionLuminance;
        final double maximumDisplayLuminance = toneMapOptions.maximumDisplayLuminance;
        final double maximumDisplayContrast = toneMapOptions.maximumDisplayContrast;
        // Equation [TUMB1993](14): display adaptation L_w(d) = L_dmax / sqrt(C_max),
        // the midpoint of the display range on a logarithmic scale
        lda = maximumDisplayLuminance / Math.sqrt(maximumDisplayContrast);

        // Equations [TUMB1993](9) and (10), real-world observer (L_w in lamberts):
        //     alpha(L_w) = 0.4 log10(L_w) + 2.92
        //     beta(L_w) = -0.4 (log10(L_w))^2 - 2.584 log10(L_w) + 2.0208
        double l10 = Math.log10(tmoCandelaLambert(lwa));
        final double alpha = 0.4 * l10 + 2.92;
        final double beta = -0.4 * (l10 * l10) - 2.584 * l10 + 2.0208;

        // Equations [TUMB1993](9) and (10), display observer at L_w(d)
        l10 = Math.log10(tmoCandelaLambert(lda));
        final double alphaD = 0.4 * l10 + 2.92;
        final double betaD = -0.4 * (l10 * l10) - 2.584 * l10 + 2.0208;

        // Equation [TUMB1993](13), observers connected back to back (B_rw = B_d):
        //     L_d = L_rw^(alpha_rw / alpha_d) 10^((beta_rw - beta_d) / alpha_d)
        // and Equation (15) divides by L_dmax and subtracts 1 / C_max
        lrwExponent = alpha / alphaD;
        lrwmComp = Math.pow(10.0, (beta - betaD) / alphaD);
        lrwmDisplay = lrwmComp / (tmoCandelaLambert(maximumDisplayLuminance));
        invCMaximum = 1.0 / maximumDisplayContrast;
    }

    /**
    Display luminance for the world luminance of "radiance", Equation
    [TUMB1993](13), with the lambert conversion around it (cd/m^2 in and out)
    */
    @Override
    public ColorRgb scaleForComputations(ColorRgb radiance)
    {
        final double rwl = getColorSpace().spectrumLuminance(radiance.getR(), radiance.getG(), radiance.getB());

        double scale;
        if ( rwl > 0.0 ) {
            final double m = tmoLambertCandela(
                    Math.pow(tmoCandelaLambert(rwl), lrwExponent) * lrwmComp);
            scale = m > 0.0 ? m / rwl : 0.0;
        }
        else {
            scale = 0.0;
        }

        return radiance.multiply(scale);
    }

    /**
    Display input n before gamma, Equation [TUMB1993](15):
        n^gamma_d = L_rw^(alpha_rw / alpha_d) 10^((beta_rw - beta_d) / alpha_d) / L_dmax - 1 / C_max
    The world luminance L_rw is taken as pi times the luminance of "radiance":
    the factor pi comes from the original RenderPark code and has no source in
    [TUMB1993], which uses the luminance itself; scaleForComputations has no
    such factor
    */
    @Override
    public ColorRgb scaleForDisplay(ColorRgb radiance)
    {
        final double rwl = Math.PI * getColorSpace().spectrumLuminance(radiance.getR(), radiance.getG(), radiance.getB());
        final double efficacyInLumensPerWatt = getColorSpace().getEfficacyInLumensPerWatt();
        final ColorRgb photometric = radiance.multiply(efficacyInLumensPerWatt * Math.PI);

        double scale;
        if ( rwl > 0.0 ) {
            final double m = (Math.pow(tmoCandelaLambert(rwl), lrwExponent) * lrwmDisplay - invCMaximum);
            scale = m > 0.0 ? m / rwl : 0.0;
        }
        else {
            scale = 0.0;
        }

        return photometric.multiply(scale);
    }
}

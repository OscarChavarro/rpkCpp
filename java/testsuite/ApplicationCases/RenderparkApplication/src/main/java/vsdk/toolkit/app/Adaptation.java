package vsdk.toolkit.app;

import java.util.ArrayList;
import java.util.Arrays;
import vsdk.toolkit.common.color.Cie;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.environment.geometry.elements.PatchRadiometry;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.common.color.toneMapping.ToneMapAdaptationMethod;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;
import vsdk.toolkit.scene.SceneRadiometry;

/**
Estimate static adaptation luminance in the current scene
*/
public final class Adaptation {
    private interface PatchRadianceEstimateFn {
        ColorRgb apply(Patch patch);
    }

    private static int numEntries = 0;
    private static double logAreaLum = 0.0;
    private static LuminanceArea[] lumArea = null;
    private static int lumAreaIndex = 0;
    private static double lumMin = Double.MAX_VALUE; // Note Numeric::HUGE_FLOAT_VALUE; will cause an issue here
    private static double lumMax = 0.0;
    private static PatchRadianceEstimateFn patchRadianceEstimate = null;
    private static SceneRadiometry sceneRadiometry = null; // Of the scene being estimated

    private Adaptation() {
    }

    /**
A-priori estimate of a patch's radiance
*/
    private static ColorRgb initRadianceEstimate(Patch patch) {
        int allXxdfComponents = ScatteringComponent.DIFFUSE
            | ScatteringComponent.GLOSSY
            | ScatteringComponent.SPECULAR;
        int allBsdfComponents = ScatteringComponent.REFLECTION_DIFFUSE
            | ScatteringComponent.REFLECTION_GLOSSY
            | ScatteringComponent.REFLECTION_SPECULAR
            | ScatteringComponent.TRANSMISSION_DIFFUSE
            | ScatteringComponent.TRANSMISSION_GLOSSY
            | ScatteringComponent.TRANSMISSION_SPECULAR;

        ColorRgb E = PatchRadiometry.averageEmittance(patch, allXxdfComponents);
        ColorRgb R = PatchRadiometry.averageNormalAlbedo(patch, allBsdfComponents);
        ColorRgb radiance = new ColorRgb();

        radiance = R.multiply(sceneRadiometry.getEstimatedAverageRadiance());
        radiance = radiance.addScaled((1.0 / (double)Math.PI), E);
        return radiance;
    }

    private static double patchBrightnessEstimate(Patch patch, Cie colorSpace, double epsilon) {
        ColorRgb radiance = patchRadianceEstimate.apply(patch);
        double brightness = colorSpace.spectrumLuminance(radiance.getR(), radiance.getG(), radiance.getB());
        if ( brightness < epsilon ) {
            brightness = epsilon;
        }
        return brightness;
    }

    private static void patchComputeLogAreaLum(Patch patch, Cie colorSpace, double epsilon) {
        double brightness = Adaptation.patchBrightnessEstimate(patch, colorSpace, epsilon);
        // Area-weighted sum of log(L_w) over the patches, for E{log(L_w)} of [TUMB1993](11)
        logAreaLum += patch.getArea() * (double)Math.log(brightness);
    }

    private static void patchFillLumArea(Patch patch, Cie colorSpace, double epsilon) {
        double brightness = Adaptation.patchBrightnessEstimate(patch, colorSpace, epsilon);

        LuminanceArea entry = lumArea[lumAreaIndex];
        entry.luminance = brightness;
        entry.area = patch.getArea();

        lumMin = Math.min(lumMin, entry.luminance);
        lumMax = Math.max(lumMax, entry.luminance);

        lumAreaIndex++;
        numEntries++;
    }

    /**
Computes the static adaptation luminance value choosing the median value
of area-weighted luminance values. Needs a correct
total area of the scene, totalArea.
*/
    private static double meanAreaWeightedLuminance(LuminanceArea[] pairs, int numPairs, double totalArea) {
        if ( numPairs <= 0 ) {
            return 0.0;
        }

        double areaMax = totalArea / 2.0;
        double areaCnt = 0.0;
        int pairIndex = 0;

        Arrays.sort(pairs, 0, numPairs, (la1, la2) -> Double.compare(la1.luminance, la2.luminance));

        while ( pairIndex < numPairs && areaCnt < areaMax ) {
            areaCnt += pairs[pairIndex].area;
            pairIndex++;
        }

        if ( pairIndex == 0 ) {
            return pairs[0].luminance;
        }
        return pairs[pairIndex - 1].luminance;
    }

    /**
Estimates adaptation luminance in the current scene using the current
adaption estimation method in toneMapOptions.staticAdaptationMethod
'patch_radiance' is a pointer to a routine that computes the radiance
emitted by a patch. The result is filled in toneMapOptions.realWorldAdaptionLuminance
*/
    private static void estimateSceneAdaptation(
        PatchRadianceEstimateFn patchRadiance,
        ArrayList<Patch> scenePatches,
        SceneRadiometry radiometry,
        ToneMappingContext toneMapOptions,
        double epsilon)
    {
        patchRadianceEstimate = patchRadiance;
        sceneRadiometry = radiometry;
        final int numberOfPatches = scenePatches != null ? scenePatches.size() : 0;

        switch ( toneMapOptions.getStaticAdaptationMethod() ) {
            case TMA_NONE:
                break;
            case TMA_AVERAGE: {
                // Static adaptation after [TUMB1993] J. Tumblin, H.E. Rushmeier. Tone
                // Reproduction for Realistic Images, IEEE Computer Graphics and
                // Applications, 13:6, 1993, pp. 42-48 (as the original RenderPark
                // code says, "Gibson's static adaptation after Tumblin[1993]")
                logAreaLum = 0.0;
                for ( int i = 0; scenePatches != null && i < scenePatches.size(); i++ ) {
                    Adaptation.patchComputeLogAreaLum(scenePatches.get(i), toneMapOptions.getColorSpace(), epsilon);
                }
                // Equation [TUMB1993](11): log10(L_wa) = E{log10(L_w)} + 0.84, the
                // 8.4 dB "brightness constancy" contour of Stevens' data. This code,
                // as the original RenderPark code, averages natural logarithms and
                // adds 0.84 to the natural logarithm: L_wa comes out e^0.84 (2.3)
                // times the geometric mean, not 10^0.84 (6.9) times as in [TUMB1993]
                toneMapOptions.setRealWorldAdaptionLuminance(
                    (double)Math.exp((double)logAreaLum / radiometry.getTotalArea() + 0.84));
                break;
            }
            case TMA_MEDIAN: {
                // Area-weighted median of the patch luminances: a RenderPark choice
                // without a published source. [TUMB1999b] (J. Tumblin, J.K. Hodgins,
                // B.K. Guenter. Two Methods for Display of High Contrast Images,
                // ACM Transactions on Graphics, 18:1, 1999), section 5, uses the
                // log average instead
                LuminanceArea[] la = new LuminanceArea[numberOfPatches];
                for ( int i = 0; i < numberOfPatches; i++ ) {
                    la[i] = new LuminanceArea();
                }

                lumArea = la;
                lumAreaIndex = 0;
                numEntries = 0;
                for ( int i = 0; scenePatches != null && i < scenePatches.size(); i++ ) {
                    Adaptation.patchFillLumArea(scenePatches.get(i), toneMapOptions.getColorSpace(), epsilon);
                }
                toneMapOptions.setRealWorldAdaptionLuminance(Adaptation.meanAreaWeightedLuminance(la, numberOfPatches, radiometry.getTotalArea()));
                break;
            }
            default:
                Logger.reportMessage(null, Logger.ERROR, "sceneBuilderComputeStats", String.format("unknown static adaptation method %s", toneMapOptions.getStaticAdaptationMethod()));
        }
    }

    /**
Same as Adaptation::estimateSceneAdaptation, but uses some a-priori estimate for the radiance emitted by a patch.
Used when loading a new scene
*/
    public static void initSceneAdaptation(
        ArrayList<Patch> scenePatches,
        SceneRadiometry radiometry,
        ToneMappingContext toneMapOptions,
        double epsilon)
    {
        Adaptation.estimateSceneAdaptation(Adaptation::initRadianceEstimate, scenePatches, radiometry, toneMapOptions, epsilon);
    }
}

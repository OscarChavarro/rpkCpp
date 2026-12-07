/**
Estimate static adaptation for tone mapping
*/

#include <cstdlib>

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/material/BsdfComponentInfo.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "vsdk/toolkit/environment/geometry/elements/PatchVisitor.h"
#include "Adaptation.h"
#include "LuminanceArea.h"

int Adaptation::numEntries = 0;
double Adaptation::logAreaLum = 0.0;
LuminanceArea *Adaptation::lumArea = nullptr;
int Adaptation::lumAreaIndex = 0;
double Adaptation::lumMin = java::Double::MAX_VALUE; // Note java::Double::MAX_VALUE; will cause an issue here
double Adaptation::lumMax = 0.0;
Adaptation::PatchRadianceEstimateFn Adaptation::patchRadianceEstimate = nullptr;
const SceneRadiometry *Adaptation::sceneRadiometry = nullptr;

/**
A-priori estimate of a patch's radiance
*/
ColorRgb
Adaptation::initRadianceEstimate(Patch *patch) {
    const ColorRgb E = PatchVisitor::averageEmittance(patch, ScatteringComponent::ALL);
    const ColorRgb R = PatchVisitor::averageNormalAlbedo(patch, BsdfComponentInfo::BSDF_ALL_COMPONENTS);
    const ColorRgb &average = sceneRadiometry->getEstimatedAverageRadiance();
    const double scale = 1.0 / static_cast<double>(M_PI);
    return ColorRgb(R.getR() * average.getR() + scale * E.getR(),
                    R.getG() * average.getG() + scale * E.getG(),
                    R.getB() * average.getB() + scale * E.getB());
}

int
Adaptation::adaptationLumAreaComp(const void *la1, const void *la2) {
    const double l1 = static_cast<const LuminanceArea *>(la1)->luminance;
    const double l2 = static_cast<const LuminanceArea *>(la2)->luminance;

    if ( l1 > l2 ) {
        return 1;
    }

    return l1 == l2 ? 0 : -1;
}

double
Adaptation::patchBrightnessEstimate(Patch *patch, const Cie &colorSpace, double epsilon) {
    const ColorRgb radiance = patchRadianceEstimate(patch);
    double brightness = static_cast<double>(colorSpace.spectrumLuminance(radiance.getR(), radiance.getG(), radiance.getB()));
    if ( brightness < epsilon ) {
        brightness = epsilon;
    }
    return brightness;
}

void
Adaptation::patchComputeLogAreaLum(Patch *patch, const Cie &colorSpace, double epsilon) {
    const double brightness = Adaptation::patchBrightnessEstimate(patch, colorSpace, epsilon);
    // Area-weighted sum of log(L_w) over the patches, for E{log(L_w)} of [TUMB1993](11)
    logAreaLum += patch->getArea() * java::Math::log(brightness);
}

void
Adaptation::patchFillLumArea(Patch *patch, const Cie &colorSpace, double epsilon) {
    const double brightness = Adaptation::patchBrightnessEstimate(patch, colorSpace, epsilon);

    LuminanceArea &entry = lumArea[lumAreaIndex];
    entry.luminance = brightness;
    entry.area = patch->getArea();

    lumMin = java::Math::min(lumMin, entry.luminance);
    lumMax = java::Math::max(lumMax, entry.luminance);

    lumAreaIndex++;
    numEntries++;
}

/**
Computes the static adaptation luminance value choosing the median value
of area-weighted luminance values. Needs a correct
total area of the scene, totalArea.
*/
double
Adaptation::meanAreaWeightedLuminance(LuminanceArea *pairs, int numPairs, double totalArea) {
    if ( numPairs <= 0 ) {
        return 0.0;
    }

    const double areaMax = totalArea / 2.0;
    double areaCnt = 0.0;
    int pairIndex = 0;

    qsort(pairs, numPairs, sizeof(LuminanceArea), Adaptation::adaptationLumAreaComp);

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
void
Adaptation::estimateSceneAdaptation(
    PatchRadianceEstimateFn patchRadiance,
    const java::ArrayList<Patch *> *scenePatches,
    const SceneRadiometry &radiometry,
    ToneMappingContext &toneMapOptions,
    double epsilon)
{
    patchRadianceEstimate = patchRadiance;
    sceneRadiometry = &radiometry;
    const int numberOfPatches = scenePatches != nullptr ? static_cast<int>(scenePatches->size()) : 0;

    switch ( toneMapOptions.staticAdaptationMethod ) {
        case ToneMapAdaptationMethod::TMA_NONE:
            break;
        case ToneMapAdaptationMethod::TMA_AVERAGE: {
            // Static adaptation after [TUMB1993] J. Tumblin, H.E. Rushmeier. Tone
            // Reproduction for Realistic Images, IEEE Computer Graphics and
            // Applications, 13:6, 1993, pp. 42-48 (as the original RenderPark
            // code says, "Gibson's static adaptation after Tumblin[1993]")
            logAreaLum = 0.0;
            for ( int i = 0; scenePatches != nullptr && i < scenePatches->size(); i++ ) {
                Adaptation::patchComputeLogAreaLum(scenePatches->get(i), toneMapOptions.getColorSpace(), epsilon);
            }
            // Equation [TUMB1993](11): log10(L_wa) = E{log10(L_w)} + 0.84, the
            // 8.4 dB "brightness constancy" contour of Stevens' data. This code,
            // as the original RenderPark code, averages natural logarithms and
            // adds 0.84 to the natural logarithm: L_wa comes out e^0.84 (2.3)
            // times the geometric mean, not 10^0.84 (6.9) times as in [TUMB1993]
            toneMapOptions.realWorldAdaptionLuminance = java::Math::exp(static_cast<double>(logAreaLum) / radiometry.getTotalArea() + 0.84);
            break;
        }
        case ToneMapAdaptationMethod::TMA_MEDIAN: {
            // Area-weighted median of the patch luminances: a RenderPark choice
            // without a published source. [TUMB1999b] (J. Tumblin, J.K. Hodgins,
            // B.K. Guenter. Two Methods for Display of High Contrast Images,
            // ACM Transactions on Graphics, 18:1, 1999), section 5, uses the
            // log average instead
            LuminanceArea * const la = new LuminanceArea[numberOfPatches];

            lumArea = la;
            lumAreaIndex = 0;
            numEntries = 0;
            for ( int i = 0; scenePatches != nullptr && i < scenePatches->size(); i++ ) {
                Adaptation::patchFillLumArea(scenePatches->get(i), toneMapOptions.getColorSpace(), epsilon);
            }
            toneMapOptions.realWorldAdaptionLuminance = Adaptation::meanAreaWeightedLuminance(la, numberOfPatches, radiometry.getTotalArea());

            delete[] la;
            break;
        }
        default:
            Logger::reportMessage("Adaptation", Logger::ERROR, "sceneBuilderComputeStats", java::String::format("unknown static adaptation method %d", toneMapOptions.staticAdaptationMethod));
    }
}

/**
Same as Adaptation::estimateSceneAdaptation, but uses some a-priori estimate for the radiance emitted by a patch.
Used when loading a new scene
*/
void
Adaptation::initSceneAdaptation(
    const java::ArrayList<Patch *> *scenePatches,
    const SceneRadiometry &radiometry,
    ToneMappingContext &toneMapOptions,
    double epsilon)
{
    Adaptation::estimateSceneAdaptation(Adaptation::initRadianceEstimate, scenePatches, radiometry, toneMapOptions, epsilon);
}

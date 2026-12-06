/**
Estimate static adaptation luminance in the current scene
*/

#ifndef __ADAPTATION__
#define __ADAPTATION__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/Cie.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/scene/SceneRadiometry.h"
#include "app/LuminanceArea.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"

class Adaptation {
  private:
    typedef ColorRgb (*PatchRadianceEstimateFn)(Patch *);

    static int numEntries;
    static double logAreaLum;
    static LuminanceArea *lumArea;
    static int lumAreaIndex;
    static double lumMin;
    static double lumMax;
    static PatchRadianceEstimateFn patchRadianceEstimate;
    static const SceneRadiometry *sceneRadiometry; // Of the scene being estimated

    static ColorRgb initRadianceEstimate(Patch *patch);
    static int adaptationLumAreaComp(const void *la1, const void *la2);
    static double patchBrightnessEstimate(Patch *patch, const Cie &colorSpace, double epsilon);
    static void patchComputeLogAreaLum(Patch *patch, const Cie &colorSpace, double epsilon);
    static void patchFillLumArea(Patch *patch, const Cie &colorSpace, double epsilon);
    static double meanAreaWeightedLuminance(LuminanceArea *pairs, int numPairs, double totalArea);
    static void estimateSceneAdaptation(
        PatchRadianceEstimateFn patchRadiance,
        const ArrayList<Patch *> *scenePatches,
        const SceneRadiometry &radiometry,
        ToneMappingContext &toneMapOptions,
        double epsilon);

  public:
    static void initSceneAdaptation(
        const ArrayList<Patch *> *scenePatches,
        const SceneRadiometry &radiometry,
        ToneMappingContext &toneMapOptions,
        double epsilon);
};

#endif

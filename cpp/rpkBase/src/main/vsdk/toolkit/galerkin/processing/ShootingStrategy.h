#ifndef __SHOOTING_STRATEGY__
#define __SHOOTING_STRATEGY__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/galerkin/GalerkinState.h"

/**
Reference:
[COHE1993] Cohen, M. Wallace, J. "Radiosity and Realistic Image Synthesis",
     Academic Press Professional, 1993.
*/

/**
See [COHE1993].5.3.3. section
*/
class ShootingStrategy {
  private:
    static inline double
    galerkinGetPotential(const GalerkinState *galerkinState, const Patch *patch);

    static inline double
    galerkinGetUnShotPotential(const GalerkinState *galerkinState, const Patch *patch);

    static Patch *
    chooseRadianceShootingPatch(const java::ArrayList<Patch *> *scenePatches, const DirectPotentialTable *directPotentials, const GalerkinState *galerkinState);

    static void
    clearUnShotRadianceAndPotential(GalerkinElement *elem);

    static void
    patchPropagateUnShotRadianceAndPotential(
        const Scene *scene,
        const Patch *patch,
        GalerkinState *galerkinState,
        double epsilon);

    static double
    shootingPushPullPotential(GalerkinElement *element, double down);

    static void
    patchUpdateRadianceAndPotential(const Patch *patch, GalerkinState *galerkinState, double epsilon);

    static void
    doPropagate(const Scene *scene, const Patch *shootingPatch, GalerkinState *galerkinState, double epsilon);

    static bool
    propagateRadiance(const Scene *scene, GalerkinState *galerkinState, double epsilon);

    static void
    clusterUpdatePotential(GalerkinElement *clusterElement);

    static Patch *
    choosePotentialShootingPatch(const java::ArrayList<Patch *> *scenePatches, const GalerkinState *galerkinState);

    static void propagatePotential(const Scene *scene, GalerkinState *galerkinState, double epsilon);

    static void
    shootingUpdateDirectPotential(GalerkinElement *galerkinElement, double potentialIncrement);

  public:
    static bool doShootingStep(Scene *scene, GalerkinState *galerkinState, const RendererConfiguration *renderOptions, double epsilon);
};

inline double
ShootingStrategy::galerkinGetPotential(const GalerkinState *galerkinState, const Patch *patch) {
    return galerkinState->topLevelElement(patch)->getPotential();
}

inline double
ShootingStrategy::galerkinGetUnShotPotential(const GalerkinState *galerkinState, const Patch *patch) {
    return galerkinState->topLevelElement(patch)->getUnShotPotential();
}

#endif

#ifndef __SHOOTING_STRATEGY__
#define __SHOOTING_STRATEGY__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"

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
    galerkinGetPotential(const GalerkinState *galerkinState, int patch);

    static inline double
    galerkinGetUnShotPotential(const GalerkinState *galerkinState, int patch);

    // The face index of the shooting face, or -1
    static int
    chooseRadianceShootingPatch(const GalerkinDirectPotentials *directPotentials, const GalerkinState *galerkinState);

    static void
    clearUnShotRadianceAndPotential(GalerkinElement *elem);

    static void
    ptchPropUnShotRadnAPot(
        int patch,
        GalerkinState *galerkinState,
        double epsilon);

    static double
    shootingPushPullPotential(GalerkinElement *element, double down);

    static void
    patchUpdateRadianceAndPotential(int patch, GalerkinState *galerkinState, double epsilon);

    static void
    doPropagate(int shootingPatch, GalerkinState *galerkinState, double epsilon);

    static BOOLEAN
    propagateRadiance(GalerkinState *galerkinState, double epsilon);

    static void
    clusterUpdatePotential(GalerkinElement *clusterElement);

    // The face index of the shooting face, or -1
    static int
    choosePotentialShootingPatch(const GalerkinState *galerkinState);

    static void propagatePotential(GalerkinState *galerkinState, double epsilon);

    static void
    shootingUpdateDirectPotential(GalerkinElement *galerkinElement, double potentialIncrement);

  public:
    /**
    One step of progressive refinement radiosity. directPotentialsUpdated
    tells that the host rewrote the direct potentials of the faces
    (importance-driven solves) since the previous step. Sets
    galerkinState->isRadianceChanged() when the radiance of the faces changed.
    Returns true when converged
    */
    static BOOLEAN doShootingStep(GalerkinState *galerkinState, BOOLEAN directPotentialsUpdated, double epsilon);
};

inline double
ShootingStrategy::galerkinGetPotential(const GalerkinState *galerkinState, const int patch) {
    return galerkinState->topLevelElement(patch)->getPotential();
}

inline double
ShootingStrategy::galerkinGetUnShotPotential(const GalerkinState *galerkinState, const int patch) {
    return galerkinState->topLevelElement(patch)->getUnShotPotential();
}

#endif

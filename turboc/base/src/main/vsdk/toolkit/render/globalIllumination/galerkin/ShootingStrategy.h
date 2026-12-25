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
    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static inline double
    galerkinGetPotential(const GalerkinState *galerkinStateRef, int patch);

    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static inline double
    galerkinGetUnShotPotential(const GalerkinState *galerkinStateRef, int patch);

    // The face index of the shooting face, or -1
    /// BORROW: `directPotentialsRef`, `galerkinStateRef`: valid during the call; never deleted
    /// here.
    static int
    chooseRadianceShootingPatch(const GalerkinDirectPotentials *directPotentialsRef, const GalerkinState *galerkinStateRef);

    /// BORROW: `elemRef`: valid during the call; never deleted here.
    static void
    clearUnShotRadianceAndPotential(GalerkinElement *elemRef);

    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static void
    ptchPropUnShotRadnAPot(
        int patch,
        GalerkinState *galerkinStateRef,
        double epsilon);

    /// BORROW: `elementRef`: valid during the call; never deleted here.
    static double
    shootingPushPullPotential(GalerkinElement *elementRef, double down);

    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static void
    patchUpdateRadianceAndPotential(int patch, GalerkinState *galerkinStateRef, double epsilon);

    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static void
    doPropagate(int shootingPatch, GalerkinState *galerkinStateRef, double epsilon);

    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static BOOLEAN
    propagateRadiance(GalerkinState *galerkinStateRef, double epsilon);

    /// BORROW: `clusterElementRef`: valid during the call; never deleted here.
    static void
    clusterUpdatePotential(GalerkinElement *clusterElementRef);

    // The face index of the shooting face, or -1
    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static int
    choosePotentialShootingPatch(const GalerkinState *galerkinStateRef);

    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static void propagatePotential(GalerkinState *galerkinStateRef, double epsilon);

    /// BORROW: `galerkinElementRef`: valid during the call; never deleted here.
    static void
    shootingUpdateDirectPotential(GalerkinElement *galerkinElementRef, double potentialIncrement);

  public:
    /**
    One step of progressive refinement radiosity. directPotentialsUpdated
    tells that the host rewrote the direct potentials of the faces
    (importance-driven solves) since the previous step. Sets
    galerkinState->isRadianceChanged() when the radiance of the faces changed.
    Returns true when converged
    */
    /// BORROW: `galerkinStateRef`: valid during the call; never deleted here.
    static BOOLEAN doShootingStep(GalerkinState *galerkinStateRef, BOOLEAN directPotentialsUpdated, double epsilon);
};

inline double
ShootingStrategy::galerkinGetPotential(const GalerkinState *galerkinStateRef, const int patch) {
    return galerkinStateRef->topLevelElement(patch)->getPotential();
}

inline double
ShootingStrategy::galerkinGetUnShotPotential(const GalerkinState *galerkinStateRef, const int patch) {
    return galerkinStateRef->topLevelElement(patch)->getUnShotPotential();
}

#endif

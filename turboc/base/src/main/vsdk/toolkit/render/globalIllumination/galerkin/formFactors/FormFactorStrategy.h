/**
All kind of form factor computations
*/

#ifndef __FORM_FACTOR_STRATEGY__
#define __FORM_FACTOR_STRATEGY__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinCandidateList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinRayExclusions.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityWorkspace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRole.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShadowCache.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/FormFactorWorkspace.h"

class FormFactorStrategy {
  private:
    // Start of the search of the minimum and maximum of the kernel over the cubature nodes
    static const double KERNEL_BOUND_START;

    static int
    shadowTestDiscretization(
        Ray *ray,
        const GalerkinCandidateList *candidates,
        GalerkinVisibilityWorkspace *visibilityWorkspace,
        FormFactorWorkspace *formFactorWorkspace,
        ShadowCache *shadowCache,
        double minimumDistance,
        BOOLEAN isSceneGeometry,
        BOOLEAN isClusteredGeometry,
        const GalerkinState *galerkinState,
        const GalerkinRayExclusions &exclusions,
        double epsilon);

    static void
    determineNodes(
        const GalerkinElement *element,
        GalerkinRole role,
        const GalerkinState *galerkinState,
        const CubatureRule **cr,
        Vector3Dd x[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]);

    static double
    evaluatePointsPairKernel(
        ShadowCache *shadowCache,
        GalerkinVisibilityWorkspace *visibilityWorkspace,
        FormFactorWorkspace *formFactorWorkspace,
        const Vector3Dd *x,
        const Vector3Dd *y,
        const GalerkinElement *receiverElement,
        const GalerkinElement *sourceElement,
        const GalerkinCandidateList *shadowGeometryList,
        BOOLEAN isSceneGeometry,
        BOOLEAN isClusteredGeometry,
        const GalerkinState *galerkinState,
        const GalerkinRayExclusions &exclusions,
        double epsilon);

    static void
    dHighOrdAreaTAreaFormFactor(
        Interaction *twoPatchesInteraction,
        const CubatureRule *receiverCubatureRule,
        const CubatureRule *sourceCubatureRule,
        const double Gxy[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES],
        const GalerkinState *galerkinState);

    static inline void
    computeInteractionError(
        const CubatureRule *receiverCubatureRule,
        const GalerkinElement *receiverElement,
        double gMin,
        double gMax,
        const ColorRgb *sourceRadiance,
        double deltaRadiance[][3],
        Interaction *link);

    static void
    boundPointToAreaFormFactors(
        const CubatureRule *receiverCubatureRule,
        const CubatureRule *sourceCubatureRule,
        double sourceArea,
        double Gxy[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]);

    static inline void
    computeInteractionFormFactor(
        const CubatureRule *receiverCubatureRule,
        const CubatureRule *sourceCubatureRule,
        const double Gxy[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES],
        const GalerkinElement *sourceElement,
        const GalerkinElement *receiverElement,
        const GalerkinBasis *sourceBasis,
        const GalerkinBasis *receiverBasis,
        const ColorRgb *sourceRadiance,
        double *gMin,
        double *gMax,
        double deltaRadiance[][3],
        Interaction *twoPatchesInteraction);

  public:
    /**
    Warns that two cubature nodes of an element pair are too close to interact
    */
    static void
    reportNodesTooClose(const GalerkinElement *receiverElement, const GalerkinElement *sourceElement);

    static void
    cmptAreaTAreaFormFactorVis(
        GalerkinVisibilityWorkspace *visibilityWorkspace,
        FormFactorWorkspace *formFactorWorkspace,
        const GalerkinCandidateList *geometryShadowList,
        BOOLEAN isSceneGeometry,
        BOOLEAN isClusteredGeometry,
        Interaction *link,
        const GalerkinState *galerkinState,
        double epsilon);
};

#endif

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

    /// BORROW: `rayRef`, `candidatesRef`, `visibilityWorkspaceRef`, `formFactorWorkspaceRef`,
    /// `shadowCacheRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static int
    shadowTestDiscretization(
        Ray *rayRef,
        const GalerkinCandidateList *candidatesRef,
        GalerkinVisibilityWorkspace *visibilityWorkspaceRef,
        FormFactorWorkspace *formFactorWorkspaceRef,
        ShadowCache *shadowCacheRef,
        double minimumDistance,
        BOOLEAN isSceneGeometry,
        BOOLEAN isClusteredGeometry,
        const GalerkinState *galerkinStateRef,
        const GalerkinRayExclusions &exclusions,
        double epsilon);

    /// BORROW: `elementRef`, `galerkinStateRef`, `crRef`, `xRef`: valid during the call; never
    /// deleted here.
    static void
    determineNodes(
        const GalerkinElement *elementRef,
        GalerkinRole role,
        const GalerkinState *galerkinStateRef,
        const CubatureRule **crRef,
        Vector3Dd xRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]);

    /// BORROW: `shadowCacheRef`, `visibilityWorkspaceRef`, `formFactorWorkspaceRef`, `xRef`,
    /// `yRef`, `shadowGeometryListRef`, `galerkinStateRef`: valid during the call; never deleted
    /// here.
    /// ARENA: `receiverElementRef`, `sourceElementRef`: element of the `GalerkinElementTable` of
    /// the state; deleted with its tree by the solver.
    static double
    evaluatePointsPairKernel(
        ShadowCache *shadowCacheRef,
        GalerkinVisibilityWorkspace *visibilityWorkspaceRef,
        FormFactorWorkspace *formFactorWorkspaceRef,
        const Vector3Dd *xRef,
        const Vector3Dd *yRef,
        const GalerkinElement *receiverElementRef,
        const GalerkinElement *sourceElementRef,
        const GalerkinCandidateList *shadowGeometryListRef,
        BOOLEAN isSceneGeometry,
        BOOLEAN isClusteredGeometry,
        const GalerkinState *galerkinStateRef,
        const GalerkinRayExclusions &exclusions,
        double epsilon);

    /// BORROW: `twoPatchesInteractionRef`, `receiverCubatureRuleRef`, `sourceCubatureRuleRef`,
    /// `GxyRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    dHighOrdAreaTAreaFormFactor(
        Interaction *twoPatchesInteractionRef,
        const CubatureRule *receiverCubatureRuleRef,
        const CubatureRule *sourceCubatureRuleRef,
        const double GxyRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES],
        const GalerkinState *galerkinStateRef);

    /// BORROW: `receiverCubatureRuleRef`, `receiverElementRef`, `sourceRadianceRef`,
    /// `deltaRadianceRef`, `linkRef`: valid during the call; never deleted here.
    static inline void
    computeInteractionError(
        const CubatureRule *receiverCubatureRuleRef,
        const GalerkinElement *receiverElementRef,
        double gMin,
        double gMax,
        const ColorRgb *sourceRadianceRef,
        double deltaRadianceRef[][3],
        Interaction *linkRef);

    /// BORROW: `receiverCubatureRuleRef`, `sourceCubatureRuleRef`, `GxyRef`: valid during the call;
    /// never deleted here.
    static void
    boundPointToAreaFormFactors(
        const CubatureRule *receiverCubatureRuleRef,
        const CubatureRule *sourceCubatureRuleRef,
        double sourceArea,
        double GxyRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]);

    /// BORROW: `receiverCubatureRuleRef`, `sourceCubatureRuleRef`, `GxyRef`, `sourceElementRef`,
    /// `receiverElementRef`, `sourceBasisRef`, `receiverBasisRef`, `sourceRadianceRef`, `gMinRef`,
    /// `gMaxRef`, `deltaRadianceRef`, `twoPatchesInteractionRef`: valid during the call; never
    /// deleted here.
    static inline void
    computeInteractionFormFactor(
        const CubatureRule *receiverCubatureRuleRef,
        const CubatureRule *sourceCubatureRuleRef,
        const double GxyRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES],
        const GalerkinElement *sourceElementRef,
        const GalerkinElement *receiverElementRef,
        const GalerkinBasis *sourceBasisRef,
        const GalerkinBasis *receiverBasisRef,
        const ColorRgb *sourceRadianceRef,
        double *gMinRef,
        double *gMaxRef,
        double deltaRadianceRef[][3],
        Interaction *twoPatchesInteractionRef);

  public:
    /**
    Warns that two cubature nodes of an element pair are too close to interact
    */
    /// BORROW: `receiverElementRef`, `sourceElementRef`: valid during the call; never deleted here.
    static void
    reportNodesTooClose(const GalerkinElement *receiverElementRef, const GalerkinElement *sourceElementRef);

    /// BORROW: `visibilityWorkspaceRef`, `formFactorWorkspaceRef`, `geometryShadowListRef`,
    /// `linkRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    cmptAreaTAreaFormFactorVis(
        GalerkinVisibilityWorkspace *visibilityWorkspaceRef,
        FormFactorWorkspace *formFactorWorkspaceRef,
        const GalerkinCandidateList *geometryShadowListRef,
        BOOLEAN isSceneGeometry,
        BOOLEAN isClusteredGeometry,
        Interaction *linkRef,
        const GalerkinState *galerkinStateRef,
        double epsilon);
};

#endif

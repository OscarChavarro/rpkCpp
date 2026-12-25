#ifndef __FORM_FACTOR_CLUSTERED_STRAT__
#define __FORM_FACTOR_CLUSTERED_STRAT__

#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinCandidateList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinRayExclusions.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShadowCache.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/FormFactorWorkspace.h"

class GalerkinState;

class FormFactorClusteredStrategy {
  private:
    // Start of the search of the minimum and maximum of the kernel over the cubature nodes
    static const double KERNEL_BOUND_START;

    /**
    Visibility through one occluder: a node of the geometry table (with its
    cluster element, if any) or, when node is -1, the face set of an entry of
    a candidate list (entry of candidates)
    */
    /// BORROW: `shadowCacheRef`, `candidatesRef`, `rayRef`, `galerkinStateRef`: valid during the
    /// call; never deleted here.
    static double
    occluderMultiResVis(
        ShadowCache *shadowCacheRef,
        int node,
        const GalerkinCandidateList *candidatesRef,
        int entry,
        Ray *rayRef,
        double rcvDist,
        double srcSize,
        double minimumFeatureSize,
        const GalerkinState *galerkinStateRef,
        const GalerkinRayExclusions &exclusions,
        double epsilon);

  public:
    /// BORROW: `linkRef`, `cubatureRuleRcvRef`, `cubatureRuleSrcRef`, `GxyRef`: valid during the
    /// call; never deleted here.
    static void
    doConstantAreaToAreaFormFactor(
        Interaction *linkRef,
        const CubatureRule *cubatureRuleRcvRef,
        const CubatureRule *cubatureRuleSrcRef,
        double GxyRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]);

    /// BORROW: `geometryOccluderListRef`, `shadowCacheRef`, `rayRef`, `galerkinStateRef`: valid
    /// during the call; never deleted here.
    static double
    geomListMultiResVis(
        const GalerkinCandidateList *geometryOccluderListRef,
        ShadowCache *shadowCacheRef,
        Ray *rayRef,
        double rcvDist,
        double srcSize,
        double minimumFeatureSize,
        const GalerkinState *galerkinStateRef,
        const GalerkinRayExclusions &exclusions,
        double epsilon);
};

#endif

#ifndef __FORM_FACTOR_CLUSTERED_STRATEGY__
#define __FORM_FACTOR_CLUSTERED_STRATEGY__

#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/skin/RpkGeometry.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/galerkin/shaftCulling/ShadowCache.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/FormFactorWorkspace.h"

class FormFactorClusteredStrategy {
  public:
    static void
    doConstantAreaToAreaFormFactor(
        Interaction *link,
        const CubatureRule *cubatureRuleRcv,
        const CubatureRule *cubatureRuleSrc,
        double Gxy[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]);

    static double
    geomListMultiResolutionVisibility(
        const java::ArrayList<RpkGeometry *> *geometryOccluderList,
        ShadowCache *shadowCache,
        Ray *ray,
        double rcvDist,
        double srcSize,
        double minimumFeatureSize,
        const RayExclusionSet &exclusions,
        double epsilon);

    static double
    geometryMultiResolutionVisibility(
        ShadowCache *shadowCache,
        RpkGeometry *geometry,
        Ray *ray,
        double rcvDist,
        double srcSize,
        double minimumFeatureSize,
        const RayExclusionSet &exclusions,
        double epsilon);
};

#endif

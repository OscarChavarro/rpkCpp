/**
All kind of form factor computations
*/

#ifndef __FORM_FACTOR_STRATEGY__
#define __FORM_FACTOR_STRATEGY__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/skin/RpkGeometry.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinRole.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/galerkin/shaftCulling/ShadowCache.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/FormFactorWorkspace.h"

class FormFactorStrategy {
  private:
    static RpkRayHit *
    shadowTestDiscretization(
        Ray *ray,
        const ArrayList<RpkGeometry *> *geometrySceneList,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneQueryWorkspace,
        FormFactorWorkspace *formFactorWorkspace,
        ShadowCache *shadowCache,
        double minimumDistance,
        RpkRayHit *hitStore,
        bool isSceneGeometry,
        bool isClusteredGeometry,
        const RayExclusionSet &exclusions,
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
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneQueryWorkspace,
        FormFactorWorkspace *formFactorWorkspace,
        const Vector3Dd *x,
        const Vector3Dd *y,
        const GalerkinElement *receiverElement,
        const GalerkinElement *sourceElement,
        const ArrayList<RpkGeometry *> *shadowGeometryList,
        bool isSceneGeometry,
        bool isClusteredGeometry,
        const GalerkinState *galerkinState,
        const RayExclusionSet &exclusions,
        double epsilon);

    static void
    dHighOrdAreaTAreaFormFactor(
        Interaction *twoPatchesInteraction,
        const CubatureRule *receiverCubatureRule,
        const CubatureRule *sourceCubatureRule,
        const double Gxy[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES],
        const GalerkinState *galerkinState);

    static void
    boundPointToAreaFormFactors(
        const CubatureRule *receiverCubatureRule,
        const CubatureRule *sourceCubatureRule,
        double sourceArea,
        double Gxy[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]);

    static inline void
    computeInteractionError(
        const CubatureRule *receiverCubatureRule,
        const GalerkinElement *receiverElement,
        double gMin,
        double gMax,
        const ColorRgbMutable *sourceRadiance,
        ColorRgbMutable *deltaRadiance,
        Interaction *link);

    static inline void
    computeInteractionFormFactor(
        const CubatureRule *receiverCubatureRule,
        const CubatureRule *sourceCubatureRule,
        const double Gxy[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES],
        const GalerkinElement *sourceElement,
        const GalerkinElement *receiverElement,
        const GalerkinBasis *sourceBasis,
        const GalerkinBasis *receiverBasis,
        const ColorRgbMutable *sourceRadiance,
        double *gMin,
        double *gMax,
        ColorRgbMutable *deltaRadiance,
        Interaction *twoPatchesInteraction);

  public:
    /**
    Warns that two cubature nodes of an element pair are too close to interact
    */
    static void
    reportNodesTooClose(const GalerkinElement *receiverElement, const GalerkinElement *sourceElement);

    static void
    cmptAreaTAreaFormFactorVis(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneQueryWorkspace,
        FormFactorWorkspace *formFactorWorkspace,
        const ArrayList<RpkGeometry *> *geometryShadowList,
        bool isSceneGeometry,
        bool isClusteredGeometry,
        Interaction *link,
        const GalerkinState *galerkinState,
        double epsilon);
};

#endif

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/statistics/Statistics.h"
#include "vsdk/toolkit/render/Potential.h"
#include "vsdk/toolkit/galerkin/GalerkinBasis.h"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/galerkin/processing/GatheringSimpleStrategy.h"
#include "vsdk/toolkit/galerkin/processing/HierarchicalRefinementStrategy.h"
#include "vsdk/toolkit/galerkin/processing/LinkingSimpleStrategy.h"

/**
Lazy linking: delay creating the initial links for a patch until it has
radiance to distribute in the environment. Leads to faster feedback to the
user during the first Jacobi iterations. During the first iteration, only
interactions with light sources are created. See Holschuch, EGRW '94
(Darmstadt - EuroGraphics Rendering Workshop).
*/
void
GatheringSimpleStrategy::patchLazyCreateInteractions(
    const Scene *scene,
    const Patch *patch,
    const GalerkinState *galerkinState,
    double epsilon)
{
    GalerkinElement *topLevelElement = GalerkinElement::fromPatch(galerkinState, patch);

    if ( !topLevelElement->getRadiance()[0].isBlack()
      && !(topLevelElement->getFlags() & ElementFlags::INTERACTIONS_CREATED_MASK) ) {
        LinkingSimpleStrategy::createInitialLinks(
            scene,
            galerkinState,
            GalerkinRole::SOURCE,
            topLevelElement,
            epsilon);
        topLevelElement->setFlags(topLevelElement->getFlags() | (ElementFlags::INTERACTIONS_CREATED_MASK));
    }
}

GatheringSimpleStrategy::GatheringSimpleStrategy() {
}

GatheringSimpleStrategy::~GatheringSimpleStrategy() {
}

/**
Converts the accumulated received radiance into exitant radiance, making the
hierarchical representation consistent and computes a new color for the patch
*/
void
GatheringSimpleStrategy::patchUpdateRadiance(Patch *patch, GalerkinState *galerkinState, FaceColorTable *faceColors, double epsilon) {
    GalerkinElement *topLevelElement = GalerkinElement::fromPatch(galerkinState, patch);
    GalerkinBasis::pushPullRadiance(topLevelElement, galerkinState, epsilon);
    GalerkinRadianceMethod::recomputePatchColor(patch, faceColors);
}

/**
Creates initial interactions if necessary, recursively refines the interactions
of the toplevel element, gathers radiance over the resulting lowest level
interactions and updates the radiance for the patch if doing
Gauss-Seidel iterations
*/
void
GatheringSimpleStrategy::patchGather(
    Patch *patch,
    const Scene *scene,
    GalerkinState *galerkinState,
    double epsilon)
{
    GalerkinElement *topLevelElement = GalerkinElement::fromPatch(galerkinState, patch);

    // Don't gather to patches without importance. This optimisation can not
    // be combined with lazy linking based on radiance
    if ( galerkinState->importanceDriven &&
         topLevelElement->getPotential() < Statistics::instance().potential.maxDirectPotential * epsilon ) {
        return;
    }

    // The form factors have been computed and stored with the source patch
    // already before when doing non-importance-driven Jacobi iterations with lazy
    // linking
    if ( (galerkinState->galerkinIterationMethod == GalerkinIterationMethod::GAUSS_SEIDEL
      || !galerkinState->lazyLinking || galerkinState->importanceDriven)
        && !(topLevelElement->getFlags() & ElementFlags::INTERACTIONS_CREATED_MASK) ) {
        LinkingSimpleStrategy::createInitialLinks(
            scene,
            galerkinState,
            GalerkinRole::RECEIVER,
            topLevelElement,
            epsilon);
        topLevelElement->setFlags(topLevelElement->getFlags() | (ElementFlags::INTERACTIONS_CREATED_MASK));
    }

    // Refine the interactions and compute light transport at the leaves
    HierarchicalRefinementStrategy::refineInteractions(scene, topLevelElement, galerkinState, epsilon);

    // Immediately convert received radiance into radiance, make the representation
    // consistent and recompute the color of the patch when doing Gauss-Seidel.
    // The new radiance values are immediately used in subsequent steps of
    // the current iteration
    if ( galerkinState->galerkinIterationMethod == GalerkinIterationMethod::GAUSS_SEIDEL ) {
        GatheringSimpleStrategy::patchUpdateRadiance(patch, galerkinState, scene->getFaceColors(), epsilon);
    }
}

void
GatheringSimpleStrategy::patchUpdatePotential(const Patch *patch, const DirectPotentialTable *directPotentials, const GalerkinState *galerkinState) {
    GalerkinElement *topLevelElement = GalerkinElement::fromPatch(galerkinState, patch);
    GatheringStrategy::pushPullPotential(topLevelElement, 0.0, directPotentials);
}

/**
Does one step of the radiance computations, returns true if the computations have converged and false if not
*/
bool
GatheringSimpleStrategy::doGatheringIteration(
    const Scene *scene,
    GalerkinState *galerkinState,
    RendererConfiguration *renderOptions,
    double epsilon)
{
    if ( galerkinState->importanceDriven &&
         ( galerkinState->iterationNumber <= 1 || scene->camera->changed ) ) {
        Potential::updateDirectPotential(scene, renderOptions, epsilon);
        scene->camera->changed = false;
    }

    // Not importance-driven Jacobi iterations with lazy linking
    if ( galerkinState->galerkinIterationMethod != GalerkinIterationMethod::GAUSS_SEIDEL
         && galerkinState->lazyLinking
         && !galerkinState->importanceDriven ) {
        for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
            GatheringSimpleStrategy::patchLazyCreateInteractions(
                scene,
                scene->patchList->get(i),
                galerkinState,
                epsilon);
        }
    }

    // No visualisation with ambient term for gathering radiosity algorithms
    galerkinState->ambientRadiance = ColorRgb(0.0, 0.0, 0.0);

    // One iteration = gather to all patches
    for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
        GatheringSimpleStrategy::patchGather(scene->patchList->get(i), scene, galerkinState, epsilon);
    }

    // Update the radiosity after gathering to all patches with Jacobi, immediately
    // update with Gauss-Seidel so the new radiosity are already used for the
    // still-to-be-processed patches in the same iteration
    if ( galerkinState->isJacobi() ) {
        for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
            GatheringSimpleStrategy::patchUpdateRadiance(scene->patchList->get(i), galerkinState, scene->getFaceColors(), epsilon);
        }
    }

    if ( galerkinState->importanceDriven ) {
        for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
            GatheringSimpleStrategy::patchUpdatePotential(scene->patchList->get(i), scene->getDirectPotentials(), galerkinState);
        }
    }

    return false; // Never done, until we have a better criteria
}

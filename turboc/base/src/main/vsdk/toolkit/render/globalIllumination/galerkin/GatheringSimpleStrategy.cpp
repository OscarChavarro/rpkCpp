#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringSimpleStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/HierarchicalRefinementStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/linking/LinkingSimpleStrategy.h"

/**
Lazy linking: delay creating the initial links for a patch until it has
radiance to distribute in the environment. Leads to faster feedback to the
user during the first Jacobi iterations. During the first iteration, only
interactions with light sources are created. See Holschuch, EGRW '94
(Darmstadt - EuroGraphics Rendering Workshop).
*/
void
GatheringSimpleStrategy::patchLazyCreateInteractions(
    const int patch,
    const GalerkinState *galerkinState,
    double epsilon)
{
    GalerkinElement *topLevelElement = galerkinState->topLevelElement(patch);

    if ( !topLevelElement->getRadiance()[0].isBlack()
      && !(topLevelElement->getFlags() & GalerkinElementFlags::INTERACTIONS_CREATED_MASK) ) {
        LinkingSimpleStrategy::createInitialLinks(
            galerkinState,
            SOURCE,
            topLevelElement,
            epsilon);
        topLevelElement->setFlags(topLevelElement->getFlags() | (GalerkinElementFlags::INTERACTIONS_CREATED_MASK));
    }
}

GatheringSimpleStrategy::GatheringSimpleStrategy() {
}

GatheringSimpleStrategy::~GatheringSimpleStrategy() {
}

/**
Converts the accumulated received radiance into exitant radiance, making the
hierarchical representation consistent and marks the radiance of the solution as changed
*/
void
GatheringSimpleStrategy::patchUpdateRadiance(const int patch, GalerkinState *galerkinState, double epsilon) {
    GalerkinElement *topLevelElement = galerkinState->topLevelElement(patch);
    GalerkinBasis::pushPullRadiance(topLevelElement, galerkinState, epsilon);
    galerkinState->setRadianceChanged(TRUE);
}

/**
Creates initial interactions if necessary, recursively refines the interactions
of the toplevel element, gathers radiance over the resulting lowest level
interactions and updates the radiance for the patch if doing
Gauss-Seidel iterations
*/
void
GatheringSimpleStrategy::patchGather(
    const int patch,
    GalerkinState *galerkinState,
    double epsilon)
{
    GalerkinElement *topLevelElement = galerkinState->topLevelElement(patch);

    // Don't gather to patches without importance. This optimisation can not
    // be combined with lazy linking based on radiance
    if ( galerkinState->importanceDriven &&
         topLevelElement->getPotential() < galerkinState->getDirectPotentials()->getMaximumPotential() * epsilon ) {
        return;
    }

    // The form factors have been computed and stored with the source patch
    // already before when doing non-importance-driven Jacobi iterations with lazy
    // linking
    if ( (galerkinState->galerkinIterationMethod == GAUSS_SEIDEL
      || !galerkinState->lazyLinking || galerkinState->importanceDriven)
        && !(topLevelElement->getFlags() & GalerkinElementFlags::INTERACTIONS_CREATED_MASK) ) {
        LinkingSimpleStrategy::createInitialLinks(
            galerkinState,
            RECEIVER,
            topLevelElement,
            epsilon);
        topLevelElement->setFlags(topLevelElement->getFlags() | (GalerkinElementFlags::INTERACTIONS_CREATED_MASK));
    }

    // Refine the interactions and compute light transport at the leaves
    HierarchicalRefinementStrategy::refineInteractions(topLevelElement, galerkinState, epsilon);

    // Immediately convert received radiance into radiance, make the representation
    // consistent and recompute the color of the patch when doing Gauss-Seidel.
    // The new radiance values are immediately used in subsequent steps of
    // the current iteration
    if ( galerkinState->galerkinIterationMethod == GAUSS_SEIDEL ) {
        GatheringSimpleStrategy::patchUpdateRadiance(patch, galerkinState, epsilon);
    }
}

void
GatheringSimpleStrategy::patchUpdatePotential(const int patch, const GalerkinDirectPotentials *directPotentials, const GalerkinState *galerkinState) {
    GalerkinElement *topLevelElement = galerkinState->topLevelElement(patch);
    GatheringStrategy::pushPullPotential(topLevelElement, 0.0, directPotentials);
}

/**
Does one step of the radiance computations, returns true if the computations have converged and false if not
*/
BOOLEAN
GatheringSimpleStrategy::doGatheringIteration(
    GalerkinState *galerkinState,
    BOOLEAN /*directPotentialsUpdated*/,
    double epsilon)
{

    const GalerkinFaceTable *faces = galerkinState->getFaces();

    // Not importance-driven Jacobi iterations with lazy linking
    if ( galerkinState->galerkinIterationMethod != GAUSS_SEIDEL
         && galerkinState->lazyLinking
         && !galerkinState->importanceDriven ) {
        for ( int i = 0; i < faces->getNumberOfOrderedFaces(); i++ ) {
            GatheringSimpleStrategy::patchLazyCreateInteractions(
                faces->getFaceInOrder(i),
                galerkinState,
                epsilon);
        }
    }

    // No visualisation with ambient term for gathering radiosity algorithms
    galerkinState->ambientRadiance = ColorRgb(0.0, 0.0, 0.0);

    // One iteration = gather to all patches
    for ( int i = 0; i < faces->getNumberOfOrderedFaces(); i++ ) {
        GatheringSimpleStrategy::patchGather(faces->getFaceInOrder(i), galerkinState, epsilon);
    }

    // Update the radiosity after gathering to all patches with Jacobi, immediately
    // update with Gauss-Seidel so the new radiosity are already used for the
    // still-to-be-processed patches in the same iteration
    if ( galerkinState->isJacobi() ) {
        for ( int i = 0; i < faces->getNumberOfOrderedFaces(); i++ ) {
            GatheringSimpleStrategy::patchUpdateRadiance(faces->getFaceInOrder(i), galerkinState, epsilon);
        }
    }

    if ( galerkinState->importanceDriven ) {
        for ( int i = 0; i < faces->getNumberOfOrderedFaces(); i++ ) {
            GatheringSimpleStrategy::patchUpdatePotential(faces->getFaceInOrder(i), galerkinState->getDirectPotentials(), galerkinState);
        }
    }

    return FALSE; // Never done, until we have a better criteria
}

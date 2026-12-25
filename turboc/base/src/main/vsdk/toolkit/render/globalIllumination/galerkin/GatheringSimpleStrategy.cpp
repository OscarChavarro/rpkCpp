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
    const GalerkinState *galerkinStateRef,
    double epsilon)
{
    /// BORROW: result of `GalerkinState::topLevelElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *topLevelElementRef = galerkinStateRef->topLevelElement(patch);

    if ( !topLevelElementRef->getRadiance()[0].isBlack()
      && !(topLevelElementRef->getFlags() & GalerkinElementFlags::INTERACTIONS_CREATED_MASK) ) {
        LinkingSimpleStrategy::createInitialLinks(
            galerkinStateRef,
            SOURCE,
            topLevelElementRef,
            epsilon);
        topLevelElementRef->setFlags(topLevelElementRef->getFlags() | (GalerkinElementFlags::INTERACTIONS_CREATED_MASK));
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
GatheringSimpleStrategy::patchUpdateRadiance(const int patch, GalerkinState *galerkinStateRef, double epsilon) {
    /// BORROW: result of `GalerkinState::topLevelElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *topLevelElementRef = galerkinStateRef->topLevelElement(patch);
    GalerkinBasis::pushPullRadiance(topLevelElementRef, galerkinStateRef, epsilon);
    galerkinStateRef->setRadianceChanged(TRUE);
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
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    /// BORROW: result of `GalerkinState::topLevelElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *topLevelElementRef = galerkinStateRef->topLevelElement(patch);

    // Don't gather to patches without importance. This optimisation can not
    // be combined with lazy linking based on radiance
    if ( galerkinStateRef->getImportanceDriven() &&
         topLevelElementRef->getPotential() < galerkinStateRef->getDirectPotentials()->getMaximumPotential() * epsilon ) {
        return;
    }

    // The form factors have been computed and stored with the source patch
    // already before when doing non-importance-driven Jacobi iterations with lazy
    // linking
    if ( (galerkinStateRef->getGalerkinIterationMethod() == GAUSS_SEIDEL
      || !galerkinStateRef->getLazyLinking() || galerkinStateRef->getImportanceDriven())
        && !(topLevelElementRef->getFlags() & GalerkinElementFlags::INTERACTIONS_CREATED_MASK) ) {
        LinkingSimpleStrategy::createInitialLinks(
            galerkinStateRef,
            RECEIVER,
            topLevelElementRef,
            epsilon);
        topLevelElementRef->setFlags(topLevelElementRef->getFlags() | (GalerkinElementFlags::INTERACTIONS_CREATED_MASK));
    }

    // Refine the interactions and compute light transport at the leaves
    HierarchicalRefinementStrategy::refineInteractions(topLevelElementRef, galerkinStateRef, epsilon);

    // Immediately convert received radiance into radiance, make the representation
    // consistent and recompute the color of the patch when doing Gauss-Seidel.
    // The new radiance values are immediately used in subsequent steps of
    // the current iteration
    if ( galerkinStateRef->getGalerkinIterationMethod() == GAUSS_SEIDEL ) {
        GatheringSimpleStrategy::patchUpdateRadiance(patch, galerkinStateRef, epsilon);
    }
}

void
GatheringSimpleStrategy::patchUpdatePotential(const int patch, const GalerkinDirectPotentials *directPotentialsRef, const GalerkinState *galerkinStateRef) {
    /// BORROW: result of `GalerkinState::topLevelElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *topLevelElementRef = galerkinStateRef->topLevelElement(patch);
    GatheringStrategy::pushPullPotential(topLevelElementRef, 0.0, directPotentialsRef);
}

/**
Does one step of the radiance computations, returns true if the computations have converged and false if not
*/
BOOLEAN
GatheringSimpleStrategy::doGatheringIteration(
    GalerkinState *galerkinStateRef,
    BOOLEAN /*directPotentialsUpdated*/,
    double epsilon)
{

    /// BORROW: result of `GalerkinState::getFaces`; valid in this function; never deleted here.
    const GalerkinFaceTable *facesRef = galerkinStateRef->getFaces();

    // Not importance-driven Jacobi iterations with lazy linking
    if ( galerkinStateRef->getGalerkinIterationMethod() != GAUSS_SEIDEL
         && galerkinStateRef->getLazyLinking()
         && !galerkinStateRef->getImportanceDriven() ) {
        for ( int i = 0; i < facesRef->getNumberOfOrderedFaces(); i++ ) {
            GatheringSimpleStrategy::patchLazyCreateInteractions(
                facesRef->getFaceInOrder(i),
                galerkinStateRef,
                epsilon);
        }
    }

    // No visualisation with ambient term for gathering radiosity algorithms
    galerkinStateRef->setAmbientRadiance(ColorRgb(0.0, 0.0, 0.0));

    // One iteration = gather to all patches
    for ( int i = 0; i < facesRef->getNumberOfOrderedFaces(); i++ ) {
        GatheringSimpleStrategy::patchGather(facesRef->getFaceInOrder(i), galerkinStateRef, epsilon);
    }

    // Update the radiosity after gathering to all patches with Jacobi, immediately
    // update with Gauss-Seidel so the new radiosity are already used for the
    // still-to-be-processed patches in the same iteration
    if ( galerkinStateRef->isJacobi() ) {
        for ( int i = 0; i < facesRef->getNumberOfOrderedFaces(); i++ ) {
            GatheringSimpleStrategy::patchUpdateRadiance(facesRef->getFaceInOrder(i), galerkinStateRef, epsilon);
        }
    }

    if ( galerkinStateRef->getImportanceDriven() ) {
        for ( int i = 0; i < facesRef->getNumberOfOrderedFaces(); i++ ) {
            GatheringSimpleStrategy::patchUpdatePotential(facesRef->getFaceInOrder(i), galerkinStateRef->getDirectPotentials(), galerkinStateRef);
        }
    }

    return FALSE; // Never done, until we have a better criteria
}

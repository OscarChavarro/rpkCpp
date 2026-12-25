/**
Southwell Galerkin radiosity (progressive refinement radiosity)
*/

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/HierarchicalRefinementStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/linking/LinkingClusteredStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/linking/LinkingSimpleStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/ShootingStrategy.h"

/**
Returns the patch with highest un-shot power, weighted with indirect
importance if importance-driven (see Bekaert & Willems, "Importance-driven
Progressive refinement radiosity", EGRW'95, Dublin).
*/
int
ShootingStrategy::chooseRadianceShootingPatch(const GalerkinDirectPotentials *directPotentialsRef, const GalerkinState *galerkinStateRef) {
    /// BORROW: result of `GalerkinState::getFaces`; valid in this function; never deleted here.
    const GalerkinFaceTable *facesRef = galerkinStateRef->getFaces();
    int shooting_patch;
    int pot_shooting_patch;
    double power;
    double maximumPower;
    double powerImportance;
    double maximumPowerImportance;

    maximumPower = maximumPowerImportance = 0.0;
    shooting_patch = pot_shooting_patch = -1;
    for ( int i = 0; i < facesRef->getNumberOfOrderedFaces(); i++ ) {
        const int patch = facesRef->getFaceInOrder(i);

        power = ((double)(M_PI)) * facesRef->getFace(patch).getArea() * galerkinStateRef->topLevelElement(patch)->getUnShotRadiance()[0].sumAbsComponents();
        if ( power > maximumPower ) {
            shooting_patch = patch;
            maximumPower = power;
        }

        if ( galerkinStateRef->getImportanceDriven() ) {
            // For importance-driven progressive refinement radiosity, choose the patch
            // with highest indirectly received potential times power
            powerImportance = (galerkinGetPotential(galerkinStateRef, patch) - directPotentialsRef->get(patch)) * power;
            if ( powerImportance > maximumPowerImportance ) {
                pot_shooting_patch = patch;
                maximumPowerImportance = powerImportance;
            }
        }
    }

    if ( galerkinStateRef->getImportanceDriven() && pot_shooting_patch >= 0 ) {
        return pot_shooting_patch;
    }
    return shooting_patch;
}

void
ShootingStrategy::clearUnShotRadianceAndPotential(GalerkinElement *elemRef) {
    if ( elemRef->getRegularSubElements() != NULL ) {
        for ( int i = 0; i < 4; i++) {
            clearUnShotRadianceAndPotential(((GalerkinElement *)(elemRef->getRegularSubElements()[i])));
        }
    }

    int i;
    for ( i = 0; elemRef->getIrregularSubElements() != NULL && i < elemRef->getIrregularSubElements()->size(); i++ ) {
        clearUnShotRadianceAndPotential(((GalerkinElement *)(elemRef->getIrregularSubElements()->get(i))));
    }

    for ( i = 0; i < elemRef->getBasisSize(); i++ ) {
        elemRef->getUnShotRadiance()[i] = ColorRgb(0.0, 0.0, 0.0);
    }
    elemRef->setUnShotPotential(0.0);
}

/**
Creates initial links if necessary. Propagates the un-shot radiance of
the patch into the environment. Finally clears the un-shot radiance
at all levels of the element hierarchy for the patch
*/
void
ShootingStrategy::ptchPropUnShotRadnAPot(
    const int patch,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    /// BORROW: result of `GalerkinState::topLevelElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *topLevelElementRef = galerkinStateRef->topLevelElement(patch);

    if ( !(topLevelElementRef->getFlags() & GalerkinElementFlags::INTERACTIONS_CREATED_MASK) ) {
        if ( galerkinStateRef->getClustered() ) {
            LinkingClusteredStrategy::createInitialLinks(topLevelElementRef, SOURCE, galerkinStateRef);
        } else {
            LinkingSimpleStrategy::createInitialLinks(
                galerkinStateRef,
                SOURCE,
                topLevelElementRef,
                epsilon);
        }
        topLevelElementRef->setFlags(topLevelElementRef->getFlags() | (GalerkinElementFlags::INTERACTIONS_CREATED_MASK));
    }

    // Recursively refines the interactions of the shooting patch
    // and computes radiance and potential transport
    HierarchicalRefinementStrategy::refineInteractions(
        topLevelElementRef,
        galerkinStateRef,
        epsilon);

    // Clear the un-shot radiance at all levels
    clearUnShotRadianceAndPotential(topLevelElementRef);
}

/**
Makes the hierarchical representation of potential consistent over all
all levels
*/
double
ShootingStrategy::shootingPushPullPotential(GalerkinElement *elementRef, double down) {
    down += elementRef->getReceivedPotential() / elementRef->getArea();
    elementRef->setReceivedPotential(0.0);

    double up = 0.0;

    if ( !elementRef->getRegularSubElements() && !elementRef->getIrregularSubElements() ) {
        up = down;
    }

    if ( elementRef->getRegularSubElements() ) {
        for ( int i = 0; i < 4; i++ ) {
            up += 0.25 * shootingPushPullPotential(((GalerkinElement *)(elementRef->getRegularSubElements()[i])), down);
        }
    }

    if ( elementRef->getIrregularSubElements() ) {
        for ( int j = 0; elementRef->getIrregularSubElements() != NULL && j < elementRef->getIrregularSubElements()->size(); j++ ) {
            /// BORROW: element of a list; valid in this function; never deleted here.
            GalerkinElement *subElementRef = ((GalerkinElement *)(elementRef->getIrregularSubElements()->get(j)));
            if ( !elementRef->isCluster() ) {
                down = 0.0;
            }
            // Don't push to irregular surface sub-elements
            up += subElementRef->getArea() / elementRef->getArea() * shootingPushPullPotential(subElementRef, down);
        }
    }

    elementRef->setPotential(elementRef->getPotential() + (up));
    elementRef->setUnShotPotential(elementRef->getUnShotPotential() + (up));
    return up;
}

void
ShootingStrategy::patchUpdateRadianceAndPotential(const int patch, GalerkinState *galerkinStateRef, double epsilon) {
    /// BORROW: result of `GalerkinState::topLevelElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *topLevelElementRef = galerkinStateRef->topLevelElement(patch);
    if ( galerkinStateRef->getImportanceDriven() ) {
        shootingPushPullPotential(topLevelElementRef, 0.0);
    }
    GalerkinBasis::pushPullRadiance(topLevelElementRef, galerkinStateRef, epsilon);

    galerkinStateRef->setAmbientRadiance(galerkinStateRef->getAmbientRadiance().addScaled(galerkinStateRef->getFaces()->getFace(patch).getArea(), galerkinStateRef->topLevelElement(patch)->getUnShotRadiance()[0]));
}

void
ShootingStrategy::doPropagate(const int shootingPatch, GalerkinState *galerkinStateRef, double epsilon) {
    /// BORROW: result of `GalerkinState::getFaces`; valid in this function; never deleted here.
    const GalerkinFaceTable *facesRef = galerkinStateRef->getFaces();

    // Propagate the un-shot power of the shooting patch into the environment
    ptchPropUnShotRadnAPot(shootingPatch, galerkinStateRef, epsilon);

    // Recompute the colors of all patches, not only the patches that received
    // radiance from the shooting patch, since the ambient term has also changed
    if ( galerkinStateRef->getClustered() ) {
        if ( galerkinStateRef->getImportanceDriven() ) {
            shootingPushPullPotential(galerkinStateRef->getTopCluster(), 0.0);
        }
        GalerkinBasis::pushPullRadiance(galerkinStateRef->getTopCluster(), galerkinStateRef, epsilon);
        galerkinStateRef->setAmbientRadiance(galerkinStateRef->getTopCluster()->getUnShotRadiance()[0]);
    } else {
        galerkinStateRef->setAmbientRadiance(ColorRgb(0.0, 0.0, 0.0));
        for ( int i = 0; i < facesRef->getNumberOfOrderedFaces(); i++ ) {
            patchUpdateRadianceAndPotential(facesRef->getFaceInOrder(i), galerkinStateRef, epsilon);
        }
        galerkinStateRef->setAmbientRadiance(galerkinStateRef->getAmbientRadiance().multiply(1.0 / galerkinStateRef->getRadiometry().getTotalArea()));
    }

    galerkinStateRef->setRadianceChanged(TRUE);
}

BOOLEAN
ShootingStrategy::propagateRadiance(
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    // Choose a shooting patch. also accumulates the total un-shot power into
    // galerkinState->ambientRadiance
    const int shootingPatch = chooseRadianceShootingPatch(galerkinStateRef->getDirectPotentials(), galerkinStateRef);
    if ( shootingPatch < 0 ) {
        return TRUE;
    }

    doPropagate(
        shootingPatch,
        galerkinStateRef,
        epsilon);

    return FALSE;
}

/**
Recomputes the potential and un-shot potential of the cluster and its sub-clusters
based on the potential of the contained patches
*/
void
ShootingStrategy::clusterUpdatePotential(GalerkinElement *clusterElementRef) {
    if ( clusterElementRef->isCluster() ) {
        clusterElementRef->setPotential(0.0);
        clusterElementRef->setUnShotPotential(0.0);
        for ( int i = 0; clusterElementRef->getIrregularSubElements() != NULL && i < clusterElementRef->getIrregularSubElements()->size(); i++ ) {
            /// BORROW: element of a list; valid in this function; never deleted here.
            GalerkinElement *subClusterRef = ((GalerkinElement *)(clusterElementRef->getIrregularSubElements()->get(i)));
            clusterUpdatePotential(subClusterRef);
            clusterElementRef->setPotential(clusterElementRef->getPotential() + (subClusterRef->getArea() * subClusterRef->getPotential()));
            clusterElementRef->setUnShotPotential(clusterElementRef->getUnShotPotential() + (subClusterRef->getArea() * subClusterRef->getUnShotPotential()));
        }
        clusterElementRef->setPotential(clusterElementRef->getPotential() / (clusterElementRef->getArea()));
        clusterElementRef->setUnShotPotential(clusterElementRef->getUnShotPotential() / (clusterElementRef->getArea()));
    }
}

/**
Chooses the patch with highest un-shot importance (potential times
area), see Bekaert & Willems, EGRW'95 (Dublin)
*/
int
ShootingStrategy::choosePotentialShootingPatch(const GalerkinState *galerkinStateRef) {
    /// BORROW: result of `GalerkinState::getFaces`; valid in this function; never deleted here.
    const GalerkinFaceTable *facesRef = galerkinStateRef->getFaces();
    double maximumImportance = 0.0;
    int shootingPatch = -1;

    for ( int i = 0; i < facesRef->getNumberOfOrderedFaces(); i++ ) {
        const int patch = facesRef->getFaceInOrder(i);
        double imp = facesRef->getFace(patch).getArea() * Math::abs(galerkinGetUnShotPotential(galerkinStateRef, patch));

        if ( imp > maximumImportance ) {
            shootingPatch = patch;
            maximumImportance = imp;
        }
    }

    return shootingPatch;
}

void
ShootingStrategy::propagatePotential(
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    const int shootingPatch = choosePotentialShootingPatch(galerkinStateRef);
    if ( shootingPatch >= 0 ) {
        doPropagate(shootingPatch, galerkinStateRef, epsilon);
    } else {
        System::err.printf("No patches with un-shot potential??\n");
    }
}

/**
Called for each patch after direct potential has changed (because the
virtual camera has changed)
*/
void
ShootingStrategy::shootingUpdateDirectPotential(GalerkinElement *galerkinElementRef, double potentialIncrement) {
    if ( galerkinElementRef->getRegularSubElements() ) {
        for ( int i = 0; i < 4; i++ ) {
            shootingUpdateDirectPotential(((GalerkinElement *)(galerkinElementRef->getRegularSubElements()[i])), potentialIncrement);
        }
    }
    galerkinElementRef->setDirectPotential(galerkinElementRef->getDirectPotential() + (potentialIncrement));
    galerkinElementRef->setPotential(galerkinElementRef->getPotential() + (potentialIncrement));
    galerkinElementRef->setUnShotPotential(galerkinElementRef->getUnShotPotential() + (potentialIncrement));
}

/**
One step of the progressive refinement radiosity algorithm

Returns true when converged and false if not
*/
BOOLEAN
ShootingStrategy::doShootingStep(GalerkinState *galerkinStateRef, const BOOLEAN directPotentialsUpdated, double epsilon) {
    if ( galerkinStateRef->getImportanceDriven() ) {
        if ( directPotentialsUpdated ) {
            /// BORROW: result of `GalerkinState::getFaces`; valid in this function; never deleted
            /// here.
            const GalerkinFaceTable *facesRef = galerkinStateRef->getFaces();
            for ( int i = 0; i < facesRef->getNumberOfOrderedFaces(); i++ ) {
                const int patch = facesRef->getFaceInOrder(i);
                /// BORROW: result of `GalerkinState::topLevelElement`; valid in this function;
                /// never deleted here.
                GalerkinElement *topLevelElementRef = galerkinStateRef->topLevelElement(patch);
                double potential_increment = galerkinStateRef->getDirectPotentials()->get(patch) - topLevelElementRef->getDirectPotential();
                shootingUpdateDirectPotential(topLevelElementRef, potential_increment);
            }
            if ( galerkinStateRef->getClustered() ) {
                clusterUpdatePotential(galerkinStateRef->getTopCluster());
            }
        }
        propagatePotential(galerkinStateRef, epsilon);
    }
    return propagateRadiance(galerkinStateRef, epsilon);
}

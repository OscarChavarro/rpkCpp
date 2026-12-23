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
ShootingStrategy::chooseRadianceShootingPatch(const GalerkinDirectPotentials *directPotentials, const GalerkinState *galerkinState) {
    const GalerkinFaceTable *faces = galerkinState->getFaces();
    int shooting_patch;
    int pot_shooting_patch;
    double power;
    double maximumPower;
    double powerImportance;
    double maximumPowerImportance;

    maximumPower = maximumPowerImportance = 0.0;
    shooting_patch = pot_shooting_patch = -1;
    for ( int i = 0; i < faces->getNumberOfOrderedFaces(); i++ ) {
        const int patch = faces->getFaceInOrder(i);

        power = ((double)(M_PI)) * faces->getFace(patch).getArea() * galerkinState->topLevelElement(patch)->getUnShotRadiance()[0].sumAbsComponents();
        if ( power > maximumPower ) {
            shooting_patch = patch;
            maximumPower = power;
        }

        if ( galerkinState->importanceDriven ) {
            // For importance-driven progressive refinement radiosity, choose the patch
            // with highest indirectly received potential times power
            powerImportance = (galerkinGetPotential(galerkinState, patch) - directPotentials->get(patch)) * power;
            if ( powerImportance > maximumPowerImportance ) {
                pot_shooting_patch = patch;
                maximumPowerImportance = powerImportance;
            }
        }
    }

    if ( galerkinState->importanceDriven && pot_shooting_patch >= 0 ) {
        return pot_shooting_patch;
    }
    return shooting_patch;
}

void
ShootingStrategy::clearUnShotRadianceAndPotential(GalerkinElement *elem) {
    if ( elem->getRegularSubElements() != NULL ) {
        for ( int i = 0; i < 4; i++) {
            clearUnShotRadianceAndPotential(((GalerkinElement *)(elem->getRegularSubElements()[i])));
        }
    }

    int i;
    for ( i = 0; elem->getIrregularSubElements() != NULL && i < elem->getIrregularSubElements()->size(); i++ ) {
        clearUnShotRadianceAndPotential(((GalerkinElement *)(elem->getIrregularSubElements()->get(i))));
    }

    for ( i = 0; i < elem->getBasisSize(); i++ ) {
        elem->getUnShotRadiance()[i] = ColorRgb(0.0, 0.0, 0.0);
    }
    elem->setUnShotPotential(0.0);
}

/**
Creates initial links if necessary. Propagates the un-shot radiance of
the patch into the environment. Finally clears the un-shot radiance
at all levels of the element hierarchy for the patch
*/
void
ShootingStrategy::ptchPropUnShotRadnAPot(
    const int patch,
    GalerkinState *galerkinState,
    double epsilon)
{
    GalerkinElement *topLevelElement = galerkinState->topLevelElement(patch);

    if ( !(topLevelElement->getFlags() & GalerkinElementFlags::INTERACTIONS_CREATED_MASK) ) {
        if ( galerkinState->clustered ) {
            LinkingClusteredStrategy::createInitialLinks(topLevelElement, SOURCE, galerkinState);
        } else {
            LinkingSimpleStrategy::createInitialLinks(
                galerkinState,
                SOURCE,
                topLevelElement,
                epsilon);
        }
        topLevelElement->setFlags(topLevelElement->getFlags() | (GalerkinElementFlags::INTERACTIONS_CREATED_MASK));
    }

    // Recursively refines the interactions of the shooting patch
    // and computes radiance and potential transport
    HierarchicalRefinementStrategy::refineInteractions(
        topLevelElement,
        galerkinState,
        epsilon);

    // Clear the un-shot radiance at all levels
    clearUnShotRadianceAndPotential(topLevelElement);
}

/**
Makes the hierarchical representation of potential consistent over all
all levels
*/
double
ShootingStrategy::shootingPushPullPotential(GalerkinElement *element, double down) {
    down += element->getReceivedPotential() / element->getArea();
    element->setReceivedPotential(0.0);

    double up = 0.0;

    if ( !element->getRegularSubElements() && !element->getIrregularSubElements() ) {
        up = down;
    }

    if ( element->getRegularSubElements() ) {
        for ( int i = 0; i < 4; i++ ) {
            up += 0.25 * shootingPushPullPotential(((GalerkinElement *)(element->getRegularSubElements()[i])), down);
        }
    }

    if ( element->getIrregularSubElements() ) {
        for ( int j = 0; element->getIrregularSubElements() != NULL && j < element->getIrregularSubElements()->size(); j++ ) {
            GalerkinElement *subElement = ((GalerkinElement *)(element->getIrregularSubElements()->get(j)));
            if ( !element->isCluster() ) {
                down = 0.0;
            }
            // Don't push to irregular surface sub-elements
            up += subElement->getArea() / element->getArea() * shootingPushPullPotential(subElement, down);
        }
    }

    element->setPotential(element->getPotential() + (up));
    element->setUnShotPotential(element->getUnShotPotential() + (up));
    return up;
}

void
ShootingStrategy::patchUpdateRadianceAndPotential(const int patch, GalerkinState *galerkinState, double epsilon) {
    GalerkinElement *topLevelElement = galerkinState->topLevelElement(patch);
    if ( galerkinState->importanceDriven ) {
        shootingPushPullPotential(topLevelElement, 0.0);
    }
    GalerkinBasis::pushPullRadiance(topLevelElement, galerkinState, epsilon);

    galerkinState->ambientRadiance = galerkinState->ambientRadiance.addScaled(galerkinState->getFaces()->getFace(patch).getArea(), galerkinState->topLevelElement(patch)->getUnShotRadiance()[0]);
}

void
ShootingStrategy::doPropagate(const int shootingPatch, GalerkinState *galerkinState, double epsilon) {
    const GalerkinFaceTable *faces = galerkinState->getFaces();

    // Propagate the un-shot power of the shooting patch into the environment
    ptchPropUnShotRadnAPot(shootingPatch, galerkinState, epsilon);

    // Recompute the colors of all patches, not only the patches that received
    // radiance from the shooting patch, since the ambient term has also changed
    if ( galerkinState->clustered ) {
        if ( galerkinState->importanceDriven ) {
            shootingPushPullPotential(galerkinState->topCluster, 0.0);
        }
        GalerkinBasis::pushPullRadiance(galerkinState->topCluster, galerkinState, epsilon);
        galerkinState->ambientRadiance = galerkinState->topCluster->getUnShotRadiance()[0];
    } else {
        galerkinState->ambientRadiance = ColorRgb(0.0, 0.0, 0.0);
        for ( int i = 0; i < faces->getNumberOfOrderedFaces(); i++ ) {
            patchUpdateRadianceAndPotential(faces->getFaceInOrder(i), galerkinState, epsilon);
        }
        galerkinState->ambientRadiance = galerkinState->ambientRadiance.multiply(1.0 / galerkinState->getRadiometry().getTotalArea());
    }

    galerkinState->setRadianceChanged(TRUE);
}

BOOLEAN
ShootingStrategy::propagateRadiance(
    GalerkinState *galerkinState,
    double epsilon)
{
    // Choose a shooting patch. also accumulates the total un-shot power into
    // galerkinState->ambientRadiance
    const int shootingPatch = chooseRadianceShootingPatch(galerkinState->getDirectPotentials(), galerkinState);
    if ( shootingPatch < 0 ) {
        return TRUE;
    }

    doPropagate(
        shootingPatch,
        galerkinState,
        epsilon);

    return FALSE;
}

/**
Recomputes the potential and un-shot potential of the cluster and its sub-clusters
based on the potential of the contained patches
*/
void
ShootingStrategy::clusterUpdatePotential(GalerkinElement *clusterElement) {
    if ( clusterElement->isCluster() ) {
        clusterElement->setPotential(0.0);
        clusterElement->setUnShotPotential(0.0);
        for ( int i = 0; clusterElement->getIrregularSubElements() != NULL && i < clusterElement->getIrregularSubElements()->size(); i++ ) {
            GalerkinElement *subCluster = ((GalerkinElement *)(clusterElement->getIrregularSubElements()->get(i)));
            clusterUpdatePotential(subCluster);
            clusterElement->setPotential(clusterElement->getPotential() + (subCluster->getArea() * subCluster->getPotential()));
            clusterElement->setUnShotPotential(clusterElement->getUnShotPotential() + (subCluster->getArea() * subCluster->getUnShotPotential()));
        }
        clusterElement->setPotential(clusterElement->getPotential() / (clusterElement->getArea()));
        clusterElement->setUnShotPotential(clusterElement->getUnShotPotential() / (clusterElement->getArea()));
    }
}

/**
Chooses the patch with highest un-shot importance (potential times
area), see Bekaert & Willems, EGRW'95 (Dublin)
*/
int
ShootingStrategy::choosePotentialShootingPatch(const GalerkinState *galerkinState) {
    const GalerkinFaceTable *faces = galerkinState->getFaces();
    double maximumImportance = 0.0;
    int shootingPatch = -1;

    for ( int i = 0; i < faces->getNumberOfOrderedFaces(); i++ ) {
        const int patch = faces->getFaceInOrder(i);
        double imp = faces->getFace(patch).getArea() * Math::abs(galerkinGetUnShotPotential(galerkinState, patch));

        if ( imp > maximumImportance ) {
            shootingPatch = patch;
            maximumImportance = imp;
        }
    }

    return shootingPatch;
}

void
ShootingStrategy::propagatePotential(
    GalerkinState *galerkinState,
    double epsilon)
{
    const int shootingPatch = choosePotentialShootingPatch(galerkinState);
    if ( shootingPatch >= 0 ) {
        doPropagate(shootingPatch, galerkinState, epsilon);
    } else {
        System::err.printf("No patches with un-shot potential??\n");
    }
}

/**
Called for each patch after direct potential has changed (because the
virtual camera has changed)
*/
void
ShootingStrategy::shootingUpdateDirectPotential(GalerkinElement *galerkinElement, double potentialIncrement) {
    if ( galerkinElement->getRegularSubElements() ) {
        for ( int i = 0; i < 4; i++ ) {
            shootingUpdateDirectPotential(((GalerkinElement *)(galerkinElement->getRegularSubElements()[i])), potentialIncrement);
        }
    }
    galerkinElement->setDirectPotential(galerkinElement->getDirectPotential() + (potentialIncrement));
    galerkinElement->setPotential(galerkinElement->getPotential() + (potentialIncrement));
    galerkinElement->setUnShotPotential(galerkinElement->getUnShotPotential() + (potentialIncrement));
}

/**
One step of the progressive refinement radiosity algorithm

Returns true when converged and false if not
*/
BOOLEAN
ShootingStrategy::doShootingStep(GalerkinState *galerkinState, const BOOLEAN directPotentialsUpdated, double epsilon) {
    if ( galerkinState->importanceDriven ) {
        if ( directPotentialsUpdated ) {
            const GalerkinFaceTable *faces = galerkinState->getFaces();
            for ( int i = 0; i < faces->getNumberOfOrderedFaces(); i++ ) {
                const int patch = faces->getFaceInOrder(i);
                GalerkinElement *topLevelElement = galerkinState->topLevelElement(patch);
                double potential_increment = galerkinState->getDirectPotentials()->get(patch) - topLevelElement->getDirectPotential();
                shootingUpdateDirectPotential(topLevelElement, potential_increment);
            }
            if ( galerkinState->clustered ) {
                clusterUpdatePotential(galerkinState->topCluster);
            }
        }
        propagatePotential(galerkinState, epsilon);
    }
    return propagateRadiance(galerkinState, epsilon);
}

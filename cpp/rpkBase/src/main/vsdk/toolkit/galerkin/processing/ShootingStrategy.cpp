/**
Southwell Galerkin radiosity (progressive refinement radiosity)
*/

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/statistics/Statistics.h"
#include "vsdk/toolkit/render/Potential.h"
#include "vsdk/toolkit/galerkin/GalerkinBasis.h"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/galerkin/processing/HierarchicalRefinementStrategy.h"
#include "vsdk/toolkit/galerkin/processing/LinkingClusteredStrategy.h"
#include "vsdk/toolkit/galerkin/processing/LinkingSimpleStrategy.h"
#include "vsdk/toolkit/galerkin/processing/ShootingStrategy.h"

/**
Returns the patch with highest un-shot power, weighted with indirect
importance if importance-driven (see Bekaert & Willems, "Importance-driven
Progressive refinement radiosity", EGRW'95, Dublin).
*/
Patch *
ShootingStrategy::chooseRadianceShootingPatch(const java::ArrayList<Patch *> *scenePatches, const DirectPotentialTable *directPotentials, const GalerkinState *galerkinState) {
    Patch *shooting_patch;
    Patch *pot_shooting_patch;
    double power;
    double maximumPower;
    double powerImportance;
    double maximumPowerImportance;

    maximumPower = maximumPowerImportance = 0.0;
    shooting_patch = pot_shooting_patch = nullptr;
    for ( int i = 0; scenePatches != nullptr && i < scenePatches->size(); i++ ) {
        Patch *patch = scenePatches->get(i);

        power = static_cast<double>(M_PI) * patch->getArea() * galerkinState->topLevelElement(patch)->getUnShotRadiance()[0].sumAbsComponents();
        if ( power > maximumPower ) {
            shooting_patch = patch;
            maximumPower = power;
        }

        if ( galerkinState->importanceDriven ) {
            // For importance-driven progressive refinement radiosity, choose the patch
            // with highest indirectly received potential times power
            powerImportance = (galerkinGetPotential(galerkinState, patch) - directPotentials->get(patch->getFaceIndex())) * power;
            if ( powerImportance > maximumPowerImportance ) {
                pot_shooting_patch = patch;
                maximumPowerImportance = powerImportance;
            }
        }
    }

    if ( galerkinState->importanceDriven && pot_shooting_patch ) {
        return pot_shooting_patch;
    }
    return shooting_patch;
}

void
ShootingStrategy::clearUnShotRadianceAndPotential(GalerkinElement *elem) {
    if ( elem->getRegularSubElements() != nullptr ) {
        for ( int i = 0; i < 4; i++) {
            clearUnShotRadianceAndPotential(static_cast<GalerkinElement *>(elem->getRegularSubElements()[i]));
        }
    }

    for ( int i = 0; elem->getIrregularSubElements() != nullptr && i < elem->getIrregularSubElements()->size(); i++ ) {
        clearUnShotRadianceAndPotential(static_cast<GalerkinElement *>(elem->getIrregularSubElements()->get(i)));
    }

    for ( int i = 0; i < elem->getBasisSize(); i++ ) {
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
ShootingStrategy::patchPropagateUnShotRadianceAndPotential(
    const Scene *scene,
    const Patch *patch,
    GalerkinState *galerkinState,
    double epsilon)
{
    GalerkinElement *topLevelElement = GalerkinElement::fromPatch(galerkinState, patch);

    if ( !(topLevelElement->getFlags() & ElementFlags::INTERACTIONS_CREATED_MASK) ) {
        if ( galerkinState->clustered ) {
            LinkingClusteredStrategy::createInitialLinks(topLevelElement, GalerkinRole::SOURCE, galerkinState);
        } else {
            LinkingSimpleStrategy::createInitialLinks(
                scene,
                galerkinState,
                GalerkinRole::SOURCE,
                topLevelElement,
                epsilon);
        }
        topLevelElement->setFlags(topLevelElement->getFlags() | (ElementFlags::INTERACTIONS_CREATED_MASK));
    }

    // Recursively refines the interactions of the shooting patch
    // and computes radiance and potential transport
    HierarchicalRefinementStrategy::refineInteractions(
        scene,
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
            up += 0.25 * shootingPushPullPotential(static_cast<GalerkinElement *>(element->getRegularSubElements()[i]), down);
        }
    }

    if ( element->getIrregularSubElements() ) {
        for ( int j = 0; element->getIrregularSubElements() != nullptr && j < element->getIrregularSubElements()->size(); j++ ) {
            GalerkinElement *subElement = static_cast<GalerkinElement *>(element->getIrregularSubElements()->get(j));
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
ShootingStrategy::patchUpdateRadianceAndPotential(const Patch *patch, GalerkinState *galerkinState, double epsilon) {
    GalerkinElement *topLevelElement = GalerkinElement::fromPatch(galerkinState, patch);
    if ( galerkinState->importanceDriven ) {
        shootingPushPullPotential(topLevelElement, 0.0);
    }
    GalerkinBasis::pushPullRadiance(topLevelElement, galerkinState, epsilon);

    galerkinState->ambientRadiance = galerkinState->ambientRadiance.addScaled(patch->getArea(), galerkinState->topLevelElement(patch)->getUnShotRadiance()[0]);
}

void
ShootingStrategy::doPropagate(const Scene *scene, const Patch *shootingPatch, GalerkinState *galerkinState, double epsilon) {
    // Propagate the un-shot power of the shooting patch into the environment
    patchPropagateUnShotRadianceAndPotential(scene, shootingPatch, galerkinState, epsilon);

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
        for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
            patchUpdateRadianceAndPotential(scene->patchList->get(i), galerkinState, epsilon);
        }
        galerkinState->ambientRadiance = galerkinState->ambientRadiance.multiply(1.0 / Statistics::instance().radiance.totalArea);
    }

    for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
        GalerkinRadianceMethod::recomputePatchColor(scene->patchList->get(i), scene->getFaceColors());
    }
}

bool
ShootingStrategy::propagateRadiance(
    const Scene *scene,
    GalerkinState *galerkinState,
    double epsilon)
{
    // Choose a shooting patch. also accumulates the total un-shot power into
    // galerkinState->ambientRadiance
    const Patch *shootingPatch = chooseRadianceShootingPatch(scene->patchList, scene->getDirectPotentials(), galerkinState);
    if ( !shootingPatch ) {
        return true;
    }

    doPropagate(
        scene,
        shootingPatch,
        galerkinState,
        epsilon);

    return false;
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
        for ( int i = 0; clusterElement->getIrregularSubElements() != nullptr && i < clusterElement->getIrregularSubElements()->size(); i++ ) {
            GalerkinElement *subCluster = static_cast<GalerkinElement *>(clusterElement->getIrregularSubElements()->get(i));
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
Patch *
ShootingStrategy::choosePotentialShootingPatch(const java::ArrayList<Patch *> *scenePatches, const GalerkinState *galerkinState) {
    double maximumImportance = 0.0;
    Patch *shootingPatch = nullptr;

    for ( int i = 0; scenePatches != nullptr && i < scenePatches->size(); i++ ) {
        Patch *patch = scenePatches->get(i);
        double imp = patch->getArea() * java::Math::abs(galerkinGetUnShotPotential(galerkinState, patch));

        if ( imp > maximumImportance ) {
            shootingPatch = patch;
            maximumImportance = imp;
        }
    }

    return shootingPatch;
}

void
ShootingStrategy::propagatePotential(
    const Scene *scene,
    GalerkinState *galerkinState,
    double epsilon)
{
    const Patch *shootingPatch;

    shootingPatch = choosePotentialShootingPatch(scene->patchList, galerkinState);
    if ( shootingPatch ) {
        doPropagate(scene, shootingPatch, galerkinState, epsilon);
    } else {
        java::System::err.printf("No patches with un-shot potential??\n");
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
            shootingUpdateDirectPotential(static_cast<GalerkinElement *>(galerkinElement->getRegularSubElements()[i]), potentialIncrement);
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
bool
ShootingStrategy::doShootingStep(Scene *scene, GalerkinState *galerkinState, const RendererConfiguration *renderOptions, double epsilon) {
        if ( galerkinState->importanceDriven ) {
        if ( galerkinState->iterationNumber <= 1 || scene->camera->changed ) {
            Potential::updateDirectPotential(scene, renderOptions, epsilon);
            for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
                const Patch *patch = scene->patchList->get(i);
                GalerkinElement *topLevelElement = GalerkinElement::fromPatch(galerkinState, patch);
                double potential_increment = scene->getDirectPotentials()->get(patch->getFaceIndex()) - topLevelElement->getDirectPotential();
                shootingUpdateDirectPotential(topLevelElement, potential_increment);
            }
            scene->camera->changed = false;
            if ( galerkinState->clustered ) {
                clusterUpdatePotential(galerkinState->topCluster);
            }
        }
        propagatePotential(scene, galerkinState, epsilon);
    }
    return propagateRadiance(scene, galerkinState, epsilon);
}

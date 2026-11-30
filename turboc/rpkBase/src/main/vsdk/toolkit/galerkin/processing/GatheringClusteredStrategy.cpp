#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/Potential.h"
#include "vsdk/toolkit/galerkin/GalerkinBasis.h"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/galerkin/processing/GatheringClusteredStrategy.h"
#include "vsdk/toolkit/galerkin/processing/HierarchicalRefinementStrategy.h"
#include "vsdk/toolkit/galerkin/processing/LinkingClusteredStrategy.h"

GatheringClusteredStrategy::GatheringClusteredStrategy() {
}

GatheringClusteredStrategy::~GatheringClusteredStrategy() {
}

/**
Updates the potential of the element after a change of the camera, and as such
a potential change in directly received potential
*/
void
GatheringClusteredStrategy::updateClusterDirectPotential(GalerkinElement *element, double potential_increment) {
    if ( element->getRegularSubElements() != NULL ) {
        for ( int i = 0; i < 4; i++ ) {
            GatheringClusteredStrategy::updateClusterDirectPotential(((GalerkinElement *)(element->getRegularSubElements()[i])), potential_increment);
        }
    }
    element->setDirectPotential(element->getDirectPotential() + (potential_increment));
    element->setPotential(element->getPotential() + (potential_increment));
}

/**
Recomputes the potential of the cluster and its sub-clusters based on the
potential of the contained patches
*/
double
GatheringClusteredStrategy::updatePotential(GalerkinElement *cluster) {
    if ( cluster->getFlags() & IS_CLUSTER_MASK ) {
        cluster->setPotential(0.0);
        for ( int i = 0; cluster->getIrregularSubElements() != NULL && i < cluster->getIrregularSubElements()->size(); i++ ) {
            GalerkinElement *subCluster = ((GalerkinElement *)(cluster->getIrregularSubElements()->get(i)));
            cluster->setPotential(cluster->getPotential() + (subCluster->getArea() * GatheringClusteredStrategy::updatePotential(subCluster)));
        }
        cluster->setPotential(cluster->getPotential() / (cluster->getArea()));
    }
    return cluster->getPotential();
}

/**
Note: clustering should not be turned off during the calculations
*/
bool
GatheringClusteredStrategy::doGatheringIteration(const Scene *scene, GalerkinState *galerkinState, RenderOptions *renderOptions, double epsilon) {
    if ( galerkinState->importanceDriven &&
        ( galerkinState->iterationNumber <= 1 || scene->camera->changed ) ) {
        Potential::updateDirectPotential(scene, renderOptions, epsilon);
        for ( int i = 0; scene->patchList != NULL && i < scene->patchList->size(); i++ ) {
            Patch *patch = scene->patchList->get(i);
            GalerkinElement *top = galerkinState->topLevelElement(patch);
            double potentialIncrement = scene->getDirectPotentials()->get(patch->getFaceIndex()) - top->getDirectPotential();
            GatheringClusteredStrategy::updateClusterDirectPotential(top, potentialIncrement);
        }
        GatheringClusteredStrategy::updatePotential(galerkinState->topCluster);
        scene->camera->changed = false;
    }

    System::out.printf("Galerkin (clustered) iteration %i\n", galerkinState->iterationNumber);

    // Initial linking stage is replaced by the creation of a self-link between
    // the whole scene and itself
    if ( galerkinState->iterationNumber <= 1 ) {
        LinkingClusteredStrategy::createInitialLinks(galerkinState->topCluster, RECEIVER, galerkinState);
    }

    double userErrorThreshold = galerkinState->relLinkErrorThreshold;

    // Refines and computes light transport over the refined links
    HierarchicalRefinementStrategy::refineInteractions(scene, galerkinState->topCluster, galerkinState, epsilon);

    // TODO: This makes galerkinState non const. Check if this can be changed
    galerkinState->relLinkErrorThreshold = ((double)(userErrorThreshold));

    // Push received radiance down the hierarchy to the leaf elements, where
    // it is multiplied with the reflectivity and the self-emitted radiance added,
    // and finally pulls back up for a consistent multi-resolution representation
    // of radiance over all levels
    GalerkinBasis::pushPullRadiance(galerkinState->topCluster, galerkinState, epsilon);

    if ( galerkinState->importanceDriven ) {
        GatheringStrategy::pushPullPotential(galerkinState->topCluster, 0.0, scene->getDirectPotentials());
    }

    // No visualisation with ambient term for gathering radiosity algorithms
    galerkinState->ambientRadiance = ColorRgbMutable(0.0, 0.0, 0.0);

    // Update the display colors of the patches
    for ( int i = 0; scene->patchList != NULL && i < scene->patchList->size(); i++ ) {
        GalerkinRadianceMethod::recomputePatchColor(scene->patchList->get(i), scene->getFaceColors());
    }

    return false; // Never done
}

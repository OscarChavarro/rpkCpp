#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GatheringClusteredStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/HierarchicalRefinementStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/linking/LinkingClusteredStrategy.h"

GatheringClusteredStrategy::GatheringClusteredStrategy() {
}

GatheringClusteredStrategy::~GatheringClusteredStrategy() {
}

/**
Updates the potential of the element after a change of the camera, and as such
a potential change in directly received potential
*/
void
GatheringClusteredStrategy::updateClusterDirectPotential(GalerkinElement *elementRef, double potential_increment) {
    if ( elementRef->getRegularSubElements() != NULL ) {
        for ( int i = 0; i < 4; i++ ) {
            GatheringClusteredStrategy::updateClusterDirectPotential(((GalerkinElement *)(elementRef->getRegularSubElements()[i])), potential_increment);
        }
    }
    elementRef->setDirectPotential(elementRef->getDirectPotential() + (potential_increment));
    elementRef->setPotential(elementRef->getPotential() + (potential_increment));
}

/**
Recomputes the potential of the cluster and its sub-clusters based on the
potential of the contained patches
*/
double
GatheringClusteredStrategy::updatePotential(GalerkinElement *clusterRef) {
    if ( clusterRef->getFlags() & GalerkinElementFlags::IS_CLUSTER_MASK ) {
        clusterRef->setPotential(0.0);
        for ( int i = 0; clusterRef->getIrregularSubElements() != NULL && i < clusterRef->getIrregularSubElements()->size(); i++ ) {
            /// BORROW: element of a list; valid in this function; never deleted here.
            GalerkinElement *subClusterRef = ((GalerkinElement *)(clusterRef->getIrregularSubElements()->get(i)));
            clusterRef->setPotential(clusterRef->getPotential() + (subClusterRef->getArea() * GatheringClusteredStrategy::updatePotential(subClusterRef)));
        }
        clusterRef->setPotential(clusterRef->getPotential() / (clusterRef->getArea()));
    }
    return clusterRef->getPotential();
}

/**
Note: clustering should not be turned off during the calculations
*/
BOOLEAN
GatheringClusteredStrategy::doGatheringIteration(GalerkinState *galerkinStateRef, const BOOLEAN directPotentialsUpdated, double epsilon) {
    if ( directPotentialsUpdated ) {
        /// BORROW: result of `GalerkinState::getFaces`; valid in this function; never deleted here.
        const GalerkinFaceTable *facesRef = galerkinStateRef->getFaces();
        for ( int i = 0; i < facesRef->getNumberOfOrderedFaces(); i++ ) {
            const int patch = facesRef->getFaceInOrder(i);
            /// BORROW: result of `GalerkinState::topLevelElement`; valid in this function; never
            /// deleted here.
            GalerkinElement *topRef = galerkinStateRef->topLevelElement(patch);
            double potentialIncrement = galerkinStateRef->getDirectPotentials()->get(patch) - topRef->getDirectPotential();
            GatheringClusteredStrategy::updateClusterDirectPotential(topRef, potentialIncrement);
        }
        GatheringClusteredStrategy::updatePotential(galerkinStateRef->getTopCluster());
    }

    System::out.printf("Galerkin (clustered) iteration %i\n", galerkinStateRef->getIterationNumber());

    // Initial linking stage is replaced by the creation of a self-link between
    // the whole scene and itself
    if ( galerkinStateRef->getIterationNumber() <= 1 ) {
        LinkingClusteredStrategy::createInitialLinks(galerkinStateRef->getTopCluster(), RECEIVER, galerkinStateRef);
    }

    double userErrorThreshold = galerkinStateRef->getRelLinkErrorThreshold();

    // Refines and computes light transport over the refined links
    HierarchicalRefinementStrategy::refineInteractions(galerkinStateRef->getTopCluster(), galerkinStateRef, epsilon);

    // TODO: This makes galerkinState non const. Check if this can be changed
    galerkinStateRef->setRelLinkErrorThreshold(((double)(userErrorThreshold)));

    // Push received radiance down the hierarchy to the leaf elements, where
    // it is multiplied with the reflectivity and the self-emitted radiance added,
    // and finally pulls back up for a consistent multi-resolution representation
    // of radiance over all levels
    GalerkinBasis::pushPullRadiance(galerkinStateRef->getTopCluster(), galerkinStateRef, epsilon);

    if ( galerkinStateRef->getImportanceDriven() ) {
        GatheringStrategy::pushPullPotential(galerkinStateRef->getTopCluster(), 0.0, galerkinStateRef->getDirectPotentials());
    }

    // No visualisation with ambient term for gathering radiosity algorithms
    galerkinStateRef->setAmbientRadiance(ColorRgb(0.0, 0.0, 0.0));

    // The radiance of every face may have changed
    galerkinStateRef->setRadianceChanged(TRUE);

    return FALSE; // Never done
}

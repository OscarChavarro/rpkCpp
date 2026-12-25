#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterCreationStrategy.h"

/**
The irregular sub-element list of the cluster, created when it has none yet
*/
ArrayList<GalerkinElement *> *
ClusterCreationStrategy::irregularSubElementsOf(GalerkinElement *galerkinElementRef) {
    if ( galerkinElementRef->getIrregularSubElements() == NULL ) {
        galerkinElementRef->setIrregularSubElements(new ArrayList<GalerkinElement *>());
    }
    return galerkinElementRef->getIrregularSubElements();
}

/**
Creates a cluster hierarchy for the node and adds it to the sub-cluster list of the
given parent cluster
*/
void
ClusterCreationStrategy::nodeAddClusterChild(const int node, GalerkinElement *galerkinElementRef, GalerkinState *galerkinStateRef) {
    /// ARENA: cluster of the tree of the top cluster; deleted by
    /// `ClusterCreationStrategy::destroyClusterHierarchy`.
    GalerkinElement *clusterRef = ClusterCreationStrategy::createClusterHierarchy(node, galerkinStateRef);
    irregularSubElementsOf(galerkinElementRef)->add(clusterRef);
    if ( clusterRef != NULL ) {
        clusterRef->setParent(galerkinElementRef);
    }
}

/**
Adds the toplevel (surface) element of the face to the list of irregular
sub-elements of the galerkinElement
*/
void
ClusterCreationStrategy::faceAddClusterChild(const int face, GalerkinElement *galerkinElementRef) {
    /// BORROW: result of `GalerkinState::topLevelElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *surfaceElementRef = galerkinElementRef->getGalerkinState()->topLevelElement(face);
    irregularSubElementsOf(galerkinElementRef)->add(surfaceElementRef);
    surfaceElementRef->setParent(galerkinElementRef);
}

/**
Initializes the galerkinElement element. Called bottom-up: first the
lowest level clusters and so up
*/
void
ClusterCreationStrategy::clusterInit(GalerkinElement *galerkinElementRef, const GalerkinState *galerkinStateRef) {
    // Total area of surfaces inside the galerkinElement is sum of the areas of the sub-clusters + pull radiance
    galerkinElementRef->setArea(0.0);
    galerkinElementRef->setNumberOfPatches(0);
    galerkinElementRef->setMinimumArea(Double::MAX_VALUE);
    int i;
    for ( i = 0; i < galerkinElementRef->getBasisSize(); i++ ) {
        galerkinElementRef->getRadiance()[i] = ColorRgb(0.0, 0.0, 0.0);
    }
    double emittance[3] = {galerkinElementRef->getEd().getR(), galerkinElementRef->getEd().getG(), galerkinElementRef->getEd().getB()};
    for ( i = 0;
          galerkinElementRef->getIrregularSubElements() != NULL && i < galerkinElementRef->getIrregularSubElements()->size();
          i++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        const GalerkinElement *subClusterRef = ((GalerkinElement *)(galerkinElementRef->getIrregularSubElements()->get(i)));
        galerkinElementRef->setArea(galerkinElementRef->getArea() + (subClusterRef->getArea()));
        galerkinElementRef->setNumberOfPatches(galerkinElementRef->getNumberOfPatches() + (subClusterRef->getNumberOfPatches()));
        galerkinElementRef->getRadiance()[0] = galerkinElementRef->getRadiance()[0].addScaled(subClusterRef->getArea(), subClusterRef->getRadiance()[0]);
        if ( subClusterRef->getMinimumArea() < galerkinElementRef->getMinimumArea() ) {
            galerkinElementRef->setMinimumArea(subClusterRef->getMinimumArea());
        }
        galerkinElementRef->setFlags(galerkinElementRef->getFlags() | ((subClusterRef->getFlags() & GalerkinElementFlags::IS_LIGHT_SOURCE_MASK)));
        emittance[0] += subClusterRef->getArea() * subClusterRef->getEd().getR();
        emittance[1] += subClusterRef->getArea() * subClusterRef->getEd().getG();
        emittance[2] += subClusterRef->getArea() * subClusterRef->getEd().getB();
    }
    galerkinElementRef->getRadiance()[0] = galerkinElementRef->getRadiance()[0].multiply(1.0 / galerkinElementRef->getArea());
    const double emittanceScale = 1.0 / galerkinElementRef->getArea();
    galerkinElementRef->setEd(ColorRgb(emittance[0] * emittanceScale, emittance[1] * emittanceScale, emittance[2] * emittanceScale));

    // Also pull un-shot radiance for the "shooting" methods
    if ( galerkinStateRef->getGalerkinIterationMethod() == SOUTH_WELL ) {
        int i;
        for ( i = 0; i < galerkinElementRef->getBasisSize(); i++ ) {
            galerkinElementRef->getUnShotRadiance()[i] = ColorRgb(0.0, 0.0, 0.0);
        }
        for ( i = 0;
              galerkinElementRef->getIrregularSubElements() != NULL && i < galerkinElementRef->getIrregularSubElements()->size();
              i++ ) {
            /// BORROW: element of a list; valid in this function; never deleted here.
            const GalerkinElement *subClusterRef = ((GalerkinElement *)(galerkinElementRef->getIrregularSubElements()->get(i)));
            galerkinElementRef->getUnShotRadiance()[0] = galerkinElementRef->getUnShotRadiance()[0].addScaled(subClusterRef->getArea(), subClusterRef->getUnShotRadiance()[0]);
        }
        galerkinElementRef->getUnShotRadiance()[0] = galerkinElementRef->getUnShotRadiance()[0].multiply(1.0 / galerkinElementRef->getArea());
    }

    // Compute equivalent blocker (or blocker complement) size for multi-resolution visibility
    galerkinElementRef->setBlockerSize(galerkinElementRef->getClusterBounds().maxExtent());
}

/**
Creates a cluster for the node, recurse for the children nodes, initializes and
returns the created cluster.
Note that the node is always an aggregate or a face set.
*/
GalerkinElement *
ClusterCreationStrategy::createClusterHierarchy(const int node, GalerkinState *galerkinStateRef) {
    if ( node < 0 ) {
        return NULL;
    }

    // Parent element
    /// OWN: handed to list `clusterElements`, handed to `parentRef`, returned to the caller.
    GalerkinElement *newGalerkinElement = GalerkinElement::createCluster(galerkinStateRef, node);
    galerkinStateRef->setClusterElement(node, newGalerkinElement);

    // Recursively creates list of sub-clusters
    /// BORROW: result of `GalerkinState::getGeometries`; valid in this function; never deleted
    /// here.
    const GalerkinGeometryTable *geometriesRef = galerkinStateRef->getGeometries();
    if ( geometriesRef->isAggregate(node) ) {
        for ( int i = 0; i < geometriesRef->getNumberOfItems(node); i++ ) {
            nodeAddClusterChild(geometriesRef->getItem(node, i), newGalerkinElement, galerkinStateRef);
        }
    } else {
        for ( int i = 0; i < geometriesRef->getNumberOfItems(node); i++ ) {
            faceAddClusterChild(geometriesRef->getItem(node, i), newGalerkinElement);
        }
    }

    ClusterCreationStrategy::clusterInit(newGalerkinElement, galerkinStateRef);

    return newGalerkinElement;
}

void
ClusterCreationStrategy::destroyClusterHierarchy(GalerkinElement *clusterElement) {
    if ( clusterElement == NULL || !clusterElement->isCluster() ) {
        return;
    }

    /// BORROW: result of `GalerkinElement::getIrregularSubElements`; valid in this function; never
    /// deleted here.
    ArrayList<GalerkinElement *> *subElementsRef = clusterElement->getIrregularSubElements();
    for ( int i = 0; subElementsRef != NULL && i < subElementsRef->size(); i++ ) {
        /// ARENA: cluster of this tree, deleted below, or surface element of the state; may be null.
        GalerkinElement *subElementRef = subElementsRef->get(i);
        if ( subElementRef != NULL && !subElementRef->isCluster() ) {
            // The surface element outlives its cluster
            subElementRef->setParent(NULL);
        } else {
            ClusterCreationStrategy::destroyClusterHierarchy(subElementRef);
        }
    }
    // The destructor deletes the list too
    delete clusterElement;
}

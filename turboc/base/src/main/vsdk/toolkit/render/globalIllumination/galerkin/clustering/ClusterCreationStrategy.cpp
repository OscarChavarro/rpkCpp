#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterCreationStrategy.h"

/**
The irregular sub-element list of the cluster, created when it has none yet
*/
ArrayList<GalerkinElement *> *
ClusterCreationStrategy::irregularSubElementsOf(GalerkinElement *galerkinElement) {
    if ( galerkinElement->getIrregularSubElements() == NULL ) {
        galerkinElement->setIrregularSubElements(new ArrayList<GalerkinElement *>());
    }
    return galerkinElement->getIrregularSubElements();
}

/**
Creates a cluster hierarchy for the node and adds it to the sub-cluster list of the
given parent cluster
*/
void
ClusterCreationStrategy::nodeAddClusterChild(const int node, GalerkinElement *galerkinElement, GalerkinState *galerkinState) {
    GalerkinElement *cluster = ClusterCreationStrategy::createClusterHierarchy(node, galerkinState);
    irregularSubElementsOf(galerkinElement)->add(cluster);
    if ( cluster != NULL ) {
        cluster->setParent(galerkinElement);
    }
}

/**
Adds the toplevel (surface) element of the face to the list of irregular
sub-elements of the galerkinElement
*/
void
ClusterCreationStrategy::faceAddClusterChild(const int face, GalerkinElement *galerkinElement) {
    GalerkinElement *surfaceElement = galerkinElement->getGalerkinState()->topLevelElement(face);
    irregularSubElementsOf(galerkinElement)->add(surfaceElement);
    surfaceElement->setParent(galerkinElement);
}

/**
Initializes the galerkinElement element. Called bottom-up: first the
lowest level clusters and so up
*/
void
ClusterCreationStrategy::clusterInit(GalerkinElement *galerkinElement, const GalerkinState *galerkinState) {
    // Total area of surfaces inside the galerkinElement is sum of the areas of the sub-clusters + pull radiance
    galerkinElement->setArea(0.0);
    galerkinElement->setNumberOfPatches(0);
    galerkinElement->setMinimumArea(Double::MAX_VALUE);
    int i;
    for ( i = 0; i < galerkinElement->getBasisSize(); i++ ) {
        galerkinElement->getRadiance()[i] = ColorRgb(0.0, 0.0, 0.0);
    }
    double emittance[3] = {galerkinElement->getEd().getR(), galerkinElement->getEd().getG(), galerkinElement->getEd().getB()};
    for ( i = 0;
          galerkinElement->getIrregularSubElements() != NULL && i < galerkinElement->getIrregularSubElements()->size();
          i++ ) {
        const GalerkinElement *subCluster = ((GalerkinElement *)(galerkinElement->getIrregularSubElements()->get(i)));
        galerkinElement->setArea(galerkinElement->getArea() + (subCluster->getArea()));
        galerkinElement->setNumberOfPatches(galerkinElement->getNumberOfPatches() + (subCluster->getNumberOfPatches()));
        galerkinElement->getRadiance()[0] = galerkinElement->getRadiance()[0].addScaled(subCluster->getArea(), subCluster->getRadiance()[0]);
        if ( subCluster->getMinimumArea() < galerkinElement->getMinimumArea() ) {
            galerkinElement->setMinimumArea(subCluster->getMinimumArea());
        }
        galerkinElement->setFlags(galerkinElement->getFlags() | ((subCluster->getFlags() & GalerkinElementFlags::IS_LIGHT_SOURCE_MASK)));
        emittance[0] += subCluster->getArea() * subCluster->getEd().getR();
        emittance[1] += subCluster->getArea() * subCluster->getEd().getG();
        emittance[2] += subCluster->getArea() * subCluster->getEd().getB();
    }
    galerkinElement->getRadiance()[0] = galerkinElement->getRadiance()[0].multiply(1.0 / galerkinElement->getArea());
    const double emittanceScale = 1.0 / galerkinElement->getArea();
    galerkinElement->setEd(ColorRgb(emittance[0] * emittanceScale, emittance[1] * emittanceScale, emittance[2] * emittanceScale));

    // Also pull un-shot radiance for the "shooting" methods
    if ( galerkinState->galerkinIterationMethod == SOUTH_WELL ) {
        int i;
        for ( i = 0; i < galerkinElement->getBasisSize(); i++ ) {
            galerkinElement->getUnShotRadiance()[i] = ColorRgb(0.0, 0.0, 0.0);
        }
        for ( i = 0;
              galerkinElement->getIrregularSubElements() != NULL && i < galerkinElement->getIrregularSubElements()->size();
              i++ ) {
            const GalerkinElement *subCluster = ((GalerkinElement *)(galerkinElement->getIrregularSubElements()->get(i)));
            galerkinElement->getUnShotRadiance()[0] = galerkinElement->getUnShotRadiance()[0].addScaled(subCluster->getArea(), subCluster->getUnShotRadiance()[0]);
        }
        galerkinElement->getUnShotRadiance()[0] = galerkinElement->getUnShotRadiance()[0].multiply(1.0 / galerkinElement->getArea());
    }

    // Compute equivalent blocker (or blocker complement) size for multi-resolution visibility
    galerkinElement->setBlockerSize(galerkinElement->getClusterBounds().maxExtent());
}

/**
Creates a cluster for the node, recurse for the children nodes, initializes and
returns the created cluster.
Note that the node is always an aggregate or a face set.
*/
GalerkinElement *
ClusterCreationStrategy::createClusterHierarchy(const int node, GalerkinState *galerkinState) {
    if ( node < 0 ) {
        return NULL;
    }

    // Parent element
    GalerkinElement *newGalerkinElement = GalerkinElement::createCluster(galerkinState, node);
    galerkinState->setClusterElement(node, newGalerkinElement);

    // Recursively creates list of sub-clusters
    const GalerkinGeometryTable *geometries = galerkinState->getGeometries();
    if ( geometries->isAggregate(node) ) {
        for ( int i = 0; i < geometries->getNumberOfItems(node); i++ ) {
            nodeAddClusterChild(geometries->getItem(node, i), newGalerkinElement, galerkinState);
        }
    } else {
        for ( int i = 0; i < geometries->getNumberOfItems(node); i++ ) {
            faceAddClusterChild(geometries->getItem(node, i), newGalerkinElement);
        }
    }

    ClusterCreationStrategy::clusterInit(newGalerkinElement, galerkinState);

    return newGalerkinElement;
}

void
ClusterCreationStrategy::destroyClusterHierarchy(GalerkinElement *clusterElement) {
    if ( clusterElement == NULL || !clusterElement->isCluster() ) {
        return;
    }

    ArrayList<GalerkinElement *> *subElements = clusterElement->getIrregularSubElements();
    for ( int i = 0; subElements != NULL && i < subElements->size(); i++ ) {
        ClusterCreationStrategy::destroyClusterHierarchy(((GalerkinElement *)(subElements->get(i))));
    }
    clusterElement->setIrregularSubElements(NULL);
    delete subElements;
    delete clusterElement;
}

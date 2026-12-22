#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/galerkin/clustering/ClusterCreationStrategy.h"

ArrayList<GalerkinElement *> *ClusterCreationStrategy::irregularElementsToDelete = NULL;
ArrayList<GalerkinElement *> *ClusterCreationStrategy::hierarchyElements = NULL;

void
ClusterCreationStrategy::addElemTIrrChildrenDltnCch(GalerkinElement *galerkinElement) {
    if ( irregularElementsToDelete == NULL ) {
        irregularElementsToDelete = new ArrayList<GalerkinElement *>();
    }
    irregularElementsToDelete->add(galerkinElement);
}

void
ClusterCreationStrategy::addElemTHrrchDltnCch(GalerkinElement *galerkinElement) {
    if ( hierarchyElements == NULL ) {
        hierarchyElements = new ArrayList<GalerkinElement *>();
    }
    hierarchyElements->add(galerkinElement);
}

/**
Creates a cluster hierarchy for the RpkGeometry and adds it to the sub-cluster list of the
given parent cluster
*/
void
ClusterCreationStrategy::geomAddClusterChild(RpkGeometry *geometry, GalerkinElement *galerkinElement, GalerkinState *galerkinState) {
    GalerkinElement *cluster = ClusterCreationStrategy::createClusterHierarchy(geometry, galerkinState);

    if ( galerkinElement->getIrregularSubElements() == NULL ) {
        galerkinElement->setIrregularSubElements(new ArrayList<RpkElement *>());
        ClusterCreationStrategy::addElemTIrrChildrenDltnCch(galerkinElement);
    }
    galerkinElement->getIrregularSubElements()->add(cluster);
    if ( cluster != NULL ) {
        cluster->setParent(galerkinElement);
    }
}

/**
Adds the toplevel (surface) element of the patch to the list of irregular
sub-elements of the galerkinElement
*/
void
ClusterCreationStrategy::patchAddClusterChild(Patch *patch, GalerkinElement *galerkinElement) {
    GalerkinElement *surfaceElement = galerkinElement->getGalerkinState()->topLevelElement(patch);

    if ( galerkinElement->getIrregularSubElements() == NULL ) {
        galerkinElement->setIrregularSubElements(new ArrayList<RpkElement *>());
        ClusterCreationStrategy::addElemTIrrChildrenDltnCch(galerkinElement);
    }
    galerkinElement->getIrregularSubElements()->add(surfaceElement);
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
    ColorRgbMutable::arrayClear(galerkinElement->getRadiance(), galerkinElement->getBasisSize());
    for ( int i = 0;
          galerkinElement->getIrregularSubElements() != NULL && i < galerkinElement->getIrregularSubElements()->size();
          i++ ) {
        const GalerkinElement *subCluster = ((GalerkinElement *)(galerkinElement->getIrregularSubElements()->get(i)));
        galerkinElement->setArea(galerkinElement->getArea() + (subCluster->getArea()));
        galerkinElement->setNumberOfPatches(galerkinElement->getNumberOfPatches() + (subCluster->getNumberOfPatches()));
        galerkinElement->getRadiance()[0].addScaled(galerkinElement->getRadiance()[0], subCluster->getArea(), subCluster->getRadiance()[0]);
        if ( subCluster->getMinimumArea() < galerkinElement->getMinimumArea() ) {
            galerkinElement->setMinimumArea(subCluster->getMinimumArea());
        }
        galerkinElement->setFlags(galerkinElement->getFlags() | ((subCluster->getFlags() & IS_LIGHT_SOURCE_MASK)));
        ColorRgbMutable emittance = galerkinElement->getEd();
        emittance.addScaled(emittance, subCluster->getArea(), subCluster->getEd());
        galerkinElement->setEd(emittance);
    }
    galerkinElement->getRadiance()[0].scale(1.0 / galerkinElement->getArea());
    ColorRgbMutable emittance = galerkinElement->getEd();
    emittance.scale(1.0 / galerkinElement->getArea());
    galerkinElement->setEd(emittance);

    // Also pull un-shot radiance for the "shooting" methods
    if ( galerkinState->galerkinIterationMethod == SOUTH_WELL ) {
        ColorRgbMutable::arrayClear(galerkinElement->getUnShotRadiance(), galerkinElement->getBasisSize());
        for ( int i = 0;
              galerkinElement->getIrregularSubElements() != NULL && i < galerkinElement->getIrregularSubElements()->size();
              i++ ) {
            const GalerkinElement *subCluster = ((GalerkinElement *)(galerkinElement->getIrregularSubElements()->get(i)));
            galerkinElement->getUnShotRadiance()[0].addScaled(
                galerkinElement->getUnShotRadiance()[0], subCluster->getArea(), subCluster->getUnShotRadiance()[0]);
        }
        galerkinElement->getUnShotRadiance()[0].scale(1.0 / galerkinElement->getArea());
    }

    // Compute equivalent blocker (or blocker complement) size for multi-resolution visibility
    galerkinElement->setBlockerSize(galerkinElement->getGeometry()->boundingBox.maxExtent());
}

/**
Creates a cluster for the RpkGeometry, recurse for the children geometries, initializes and
returns the created cluster.

Note that geometry is always of types Compound or PatchSet.
*/
GalerkinElement *
ClusterCreationStrategy::createClusterHierarchy(RpkGeometry *geometry, GalerkinState *galerkinState) {
    if ( geometry == NULL ) {
        return NULL;
    }

    // Parent element
    GalerkinElement *newGalerkinElement = new GalerkinElement(geometry, galerkinState);
    ClusterCreationStrategy::addElemTHrrchDltnCch(newGalerkinElement);

    geometry->radianceData = newGalerkinElement;

    // Recursively creates list of sub-clusters
    if ( geometry->isCompound() ) {
        ArrayList<RpkGeometry *> *geometryList = RpkGeometry::primitiveListCopy(geometry);
        for ( int i = 0; geometryList != NULL && i < geometryList->size(); i++ ) {
            geomAddClusterChild(geometryList->get(i), newGalerkinElement, galerkinState);
        }
        delete geometryList;
    } else {
        const ArrayList<Patch *> *patchList = RpkGeometry::patchListReference(geometry);
        for ( int i = 0; patchList != NULL && i < patchList->size(); i++ ) {
            patchAddClusterChild(patchList->get(i), newGalerkinElement);
        }
    }

    ClusterCreationStrategy::clusterInit(newGalerkinElement, galerkinState);

    return newGalerkinElement;
}

void
ClusterCreationStrategy::freeClusterElements() {
    if ( irregularElementsToDelete != NULL ) {
        for ( int i = 0; i < irregularElementsToDelete->size(); i++ ) {
            GalerkinElement *element = irregularElementsToDelete->get(i);
            delete element->getIrregularSubElements();
        }

        delete irregularElementsToDelete;
        irregularElementsToDelete = NULL;
    }

    if ( hierarchyElements != NULL ) {
        for ( int i = 0; i < hierarchyElements->size(); i++ ) {
            GalerkinElement *element = hierarchyElements->get(i);
            delete element;
        }
        delete hierarchyElements;
        hierarchyElements = NULL;
    }
}

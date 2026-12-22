#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/galerkin/clustering/ClusterCreationStrategy.h"

java::ArrayList<GalerkinElement *> *ClusterCreationStrategy::irregularElementsToDelete = nullptr;
java::ArrayList<GalerkinElement *> *ClusterCreationStrategy::hierarchyElements = nullptr;

void
ClusterCreationStrategy::addElementToIrregularChildrenDeletionCache(GalerkinElement *galerkinElement) {
    if ( irregularElementsToDelete == nullptr ) {
        irregularElementsToDelete = new java::ArrayList<GalerkinElement *>();
    }
    irregularElementsToDelete->add(galerkinElement);
}

void
ClusterCreationStrategy::addElementToHierarchiesDeletionCache(GalerkinElement *galerkinElement) {
    if ( hierarchyElements == nullptr ) {
        hierarchyElements = new java::ArrayList<GalerkinElement *>();
    }
    hierarchyElements->add(galerkinElement);
}

/**
Creates a cluster hierarchy for the Geometry and adds it to the sub-cluster list of the
given parent cluster
*/
void
ClusterCreationStrategy::geomAddClusterChild(RpkGeometry *geometry, GalerkinElement *galerkinElement, GalerkinState *galerkinState) {
    GalerkinElement *cluster = ClusterCreationStrategy::createClusterHierarchy(geometry, galerkinState);

    if ( galerkinElement->getIrregularSubElements() == nullptr ) {
        galerkinElement->setIrregularSubElements(new java::ArrayList<RpkElement *>());
        ClusterCreationStrategy::addElementToIrregularChildrenDeletionCache(galerkinElement);
    }
    galerkinElement->getIrregularSubElements()->add(cluster);
    if ( cluster != nullptr ) {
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

    if ( galerkinElement->getIrregularSubElements() == nullptr ) {
        galerkinElement->setIrregularSubElements(new java::ArrayList<RpkElement *>());
        ClusterCreationStrategy::addElementToIrregularChildrenDeletionCache(galerkinElement);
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
    galerkinElement->setMinimumArea(java::Double::MAX_VALUE);
    for ( int i = 0; i < galerkinElement->getBasisSize(); i++ ) {
        galerkinElement->getRadiance()[i] = ColorRgb(0.0, 0.0, 0.0);
    }
    double emittance[3] = {galerkinElement->getEd().getR(), galerkinElement->getEd().getG(), galerkinElement->getEd().getB()};
    for ( int i = 0;
          galerkinElement->getIrregularSubElements() != nullptr && i < galerkinElement->getIrregularSubElements()->size();
          i++ ) {
        const GalerkinElement *subCluster = static_cast<GalerkinElement *>(galerkinElement->getIrregularSubElements()->get(i));
        galerkinElement->setArea(galerkinElement->getArea() + (subCluster->getArea()));
        galerkinElement->setNumberOfPatches(galerkinElement->getNumberOfPatches() + (subCluster->getNumberOfPatches()));
        galerkinElement->getRadiance()[0] = galerkinElement->getRadiance()[0].addScaled(subCluster->getArea(), subCluster->getRadiance()[0]);
        if ( subCluster->getMinimumArea() < galerkinElement->getMinimumArea() ) {
            galerkinElement->setMinimumArea(subCluster->getMinimumArea());
        }
        galerkinElement->setFlags(galerkinElement->getFlags() | ((subCluster->getFlags() & ElementFlags::IS_LIGHT_SOURCE_MASK)));
        emittance[0] += subCluster->getArea() * subCluster->getEd().getR();
        emittance[1] += subCluster->getArea() * subCluster->getEd().getG();
        emittance[2] += subCluster->getArea() * subCluster->getEd().getB();
    }
    galerkinElement->getRadiance()[0] = galerkinElement->getRadiance()[0].multiply(1.0 / galerkinElement->getArea());
    const double emittanceScale = 1.0 / galerkinElement->getArea();
    galerkinElement->setEd(ColorRgb(emittance[0] * emittanceScale, emittance[1] * emittanceScale, emittance[2] * emittanceScale));

    // Also pull un-shot radiance for the "shooting" methods
    if ( galerkinState->galerkinIterationMethod == GalerkinIterationMethod::SOUTH_WELL ) {
        for ( int i = 0; i < galerkinElement->getBasisSize(); i++ ) {
            galerkinElement->getUnShotRadiance()[i] = ColorRgb(0.0, 0.0, 0.0);
        }
        for ( int i = 0;
              galerkinElement->getIrregularSubElements() != nullptr && i < galerkinElement->getIrregularSubElements()->size();
              i++ ) {
            const GalerkinElement *subCluster = static_cast<GalerkinElement *>(galerkinElement->getIrregularSubElements()->get(i));
            galerkinElement->getUnShotRadiance()[0] = galerkinElement->getUnShotRadiance()[0].addScaled(subCluster->getArea(), subCluster->getUnShotRadiance()[0]);
        }
        galerkinElement->getUnShotRadiance()[0] = galerkinElement->getUnShotRadiance()[0].multiply(1.0 / galerkinElement->getArea());
    }

    // Compute equivalent blocker (or blocker complement) size for multi-resolution visibility
    galerkinElement->setBlockerSize(galerkinElement->getGeometry()->boundingBox.maxExtent());
}

/**
Creates a cluster for the Geometry, recurse for the children geometries, initializes and
returns the created cluster.

Note that geometry is always of types Compound or PatchSet.
*/
GalerkinElement *
ClusterCreationStrategy::createClusterHierarchy(RpkGeometry *geometry, GalerkinState *galerkinState) {
    if ( geometry == nullptr ) {
        return nullptr;
    }

    // Parent element
    GalerkinElement *newGalerkinElement = new GalerkinElement(geometry, galerkinState);
    ClusterCreationStrategy::addElementToHierarchiesDeletionCache(newGalerkinElement);

    geometry->radianceData = newGalerkinElement;

    // Recursively creates list of sub-clusters
    if ( geometry->isCompound() ) {
        java::ArrayList<RpkGeometry *> *geometryList = RpkGeometry::primitiveListCopy(geometry);
        for ( int i = 0; geometryList != nullptr && i < geometryList->size(); i++ ) {
            geomAddClusterChild(geometryList->get(i), newGalerkinElement, galerkinState);
        }
        delete geometryList;
    } else {
        const java::ArrayList<Patch *> *patchList = RpkGeometry::patchListReference(geometry);
        for ( int i = 0; patchList != nullptr && i < patchList->size(); i++ ) {
            patchAddClusterChild(patchList->get(i), newGalerkinElement);
        }
    }

    ClusterCreationStrategy::clusterInit(newGalerkinElement, galerkinState);

    return newGalerkinElement;
}

void
ClusterCreationStrategy::freeClusterElements() {
    if ( irregularElementsToDelete != nullptr ) {
        for ( int i = 0; i < irregularElementsToDelete->size(); i++ ) {
            GalerkinElement *element = irregularElementsToDelete->get(i);
            delete element->getIrregularSubElements();
        }

        delete irregularElementsToDelete;
        irregularElementsToDelete = nullptr;
    }

    if ( hierarchyElements != nullptr ) {
        for ( int i = 0; i < hierarchyElements->size(); i++ ) {
            GalerkinElement *element = hierarchyElements->get(i);
            delete element;
        }
        delete hierarchyElements;
        hierarchyElements = nullptr;
    }
}

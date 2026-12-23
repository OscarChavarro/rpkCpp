#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/elements/PatchRadiometry.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/galerkin/GalerkinSceneTables.h"

void
GalerkinSceneTables::addFace(GalerkinFaceTable *faces, const Patch *patch) {
    const PhongMaterial *material = patch->getMaterial();
    faces->addFace(
        patch->getFaceIndex(),
        patch->getFace(),
        PatchRadiometry::averageNormalAlbedo(patch, ScatteringComponent::REFLECTION_DIFFUSE),
        PatchRadiometry::averageEmittance(patch, ScatteringComponent::DIFFUSE),
        material != nullptr && material->hasEmission(),
        patch->getTwin() != nullptr ? patch->getTwin()->getFaceIndex() : -1);
}

/**
Adds the node of a geometry and, depth first, the nodes of its children to
the table, and returns the node: an aggregate for a Compound, a face set for
a PatchSet (or a geometry of another class, without faces), a mesh for a
MeshSurface
*/

int
GalerkinSceneTables::addGeometryNode(GalerkinGeometryTable *table, const RpkGeometry *geometry) {
    GalerkinGeometryNodeKind kind = GalerkinGeometryNodeKind::FACE_SET;
    if ( geometry->isCompound() ) {
        kind = GalerkinGeometryNodeKind::AGGREGATE;
    } else if ( geometry->className == GeometryClassId::SURFACE_MESH ) {
        kind = GalerkinGeometryNodeKind::MESH;
    }
    const int node = table->addNode(
        kind,
        geometry->bounded != 0,
        geometry->getBoundingBox(),
        geometry->getFirstFaceIndex(),
        geometry->getLastFaceIndex());

    java::ArrayList<int> items;
    if ( kind == GalerkinGeometryNodeKind::AGGREGATE ) {
        java::ArrayList<RpkGeometry *> *children = RpkGeometry::primitiveListCopy(geometry);
        for ( int i = 0; children != nullptr && i < children->size(); i++ ) {
            items.add(addGeometryNode(table, children->get(i)));
        }
        delete children;
    } else {
        const java::ArrayList<Patch *> *patches = RpkGeometry::patchListReference(geometry);
        for ( int i = 0; patches != nullptr && i < patches->size(); i++ ) {
            items.add(patches->get(i)->getFaceIndex());
        }
    }
    table->setItems(node, items);
    return node;
}

GalerkinRadiometry
GalerkinSceneTables::radiometry(const Scene *scene) {
    const SceneRadiometry &sceneRadiometry = scene->getRadiometry();
    return GalerkinRadiometry(
        sceneRadiometry.getTotalArea(),
        sceneRadiometry.getMaxSelfEmittedRadiance(),
        sceneRadiometry.getMaxSelfEmittedPower(),
        sceneRadiometry.getEstimatedAverageRadiance());
}

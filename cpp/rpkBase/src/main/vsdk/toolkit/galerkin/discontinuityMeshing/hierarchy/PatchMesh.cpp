#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/elements/PatchRadiometry.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkVertex.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/geometry/PlanarClipping.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/reconstruction/LocalMesh.h"

PatchMesh::PatchMesh(Patch *inPatch, int inIndex, int *nextElementId):
    patch(inPatch),
    index(inIndex),
    frame(inPatch),
    reflectance(PatchRadiometry::averageNormalAlbedo(inPatch, ScatteringComponent::REFLECTION_DIFFUSE)),
    selfEmittedRadiance(),
    roots(),
    numberOfRoots(0),
    outline(),
    size(0.0),
    sourceLevel(0),
    directlyLit(false),
    sourcePolygonIndex(-1),
    discontinuities(),
    localMesh(nullptr),
    clusterNode(nullptr)
{
    if ( patch->getMaterial() != nullptr && patch->getMaterial()->hasEmission() ) {
        selfEmittedRadiance = PatchRadiometry::averageEmittance(patch, ScatteringComponent::DIFFUSE).scaleInverse(M_PI);
    }

    Vector2Dd p[4];
    const int n = patch->getNumberOfVertices();
    for ( int i = 0; i < n && i < 4; i++ ) {
        p[i] = frame.toPlane(*patch->getVertices()[i]->point);
        outline.add(p[i]);
    }
    PlanarClipping::makeCounterClockwise(&outline);
    for ( int i = 0; i < n && i < 4; i++ ) {
        for ( int j = i + 1; j < n && j < 4; j++ ) {
            const double d = p[j].subtract(p[i]).length();
            size = d > size ? d : size;
        }
    }
    if ( n == 3 ) {
        roots[0] = new TriangleElement((*nextElementId)++, this, nullptr, p[0], p[1], p[2]);
        numberOfRoots = 1;
    } else {
        // Shorter diagonal
        if ( p[2].subtract(p[0]).lengthSquared() <= p[3].subtract(p[1]).lengthSquared() ) {
            roots[0] = new TriangleElement((*nextElementId)++, this, nullptr, p[0], p[1], p[2]);
            roots[1] = new TriangleElement((*nextElementId)++, this, nullptr, p[0], p[2], p[3]);
        } else {
            roots[0] = new TriangleElement((*nextElementId)++, this, nullptr, p[0], p[1], p[3]);
            roots[1] = new TriangleElement((*nextElementId)++, this, nullptr, p[1], p[2], p[3]);
        }
        numberOfRoots = 2;
    }
    for ( int i = 0; i < numberOfRoots; i++ ) {
        roots[i]->setRadiance(selfEmittedRadiance);
    }
}

PatchMesh::~PatchMesh() {
    for ( int i = 0; i < numberOfRoots; i++ ) {
        delete roots[i];
    }
    delete localMesh;
}

Patch *
PatchMesh::getPatch() const {
    return patch;
}

ClusterNode *PatchMesh::getClusterNode() const { return clusterNode; }
void PatchMesh::setClusterNode(ClusterNode *node) { clusterNode = node; }

int
PatchMesh::getIndex() const {
    return index;
}

const PatchFrame &
PatchMesh::getFrame() const {
    return frame;
}

const ColorRgb &
PatchMesh::getReflectance() const {
    return reflectance;
}

const ColorRgb &
PatchMesh::getSelfEmittedRadiance() const {
    return selfEmittedRadiance;
}

int
PatchMesh::getNumberOfRoots() const {
    return numberOfRoots;
}

TriangleElement *
PatchMesh::getRoot(int i) const {
    return roots[i];
}

const TriangleElement *
PatchMesh::leafAt(const Vector2Dd &point) const {
    const double tolerance = patch->getTolerance();
    for ( int i = 0; i < numberOfRoots; i++ ) {
        const TriangleElement *leaf = roots[i]->leafAt(point, tolerance);
        if ( leaf != nullptr ) {
            return leaf;
        }
    }
    // Outside by rounding: retry with a wider tolerance, then give the first root's leaf
    for ( int i = 0; i < numberOfRoots; i++ ) {
        const TriangleElement *leaf = roots[i]->leafAt(point, 1.0e3 * tolerance);
        if ( leaf != nullptr ) {
            return leaf;
        }
    }
    const TriangleElement *element = roots[0];
    while ( !element->isLeaf() ) {
        element = element->getChild(0);
    }
    return element;
}

const java::ArrayList<Vector2Dd> &
PatchMesh::getOutline() const {
    return outline;
}

double
PatchMesh::getSize() const {
    return size;
}

int
PatchMesh::getSourceLevel() const {
    return sourceLevel;
}

void
PatchMesh::setSourceLevel(int level) {
    sourceLevel = level;
}

bool
PatchMesh::isDirectlyLit() const {
    return directlyLit;
}

void
PatchMesh::setDirectlyLit(bool value) {
    directlyLit = value;
}

int
PatchMesh::getSourcePolygonIndex() const {
    return sourcePolygonIndex;
}

void
PatchMesh::setSourcePolygonIndex(int index) {
    sourcePolygonIndex = index;
}

const DiscontinuityTable &
PatchMesh::getDiscontinuities() const {
    return discontinuities;
}

DiscontinuityTable *
PatchMesh::getDiscontinuitiesForUpdate() {
    return &discontinuities;
}

double
PatchMesh::getLengthTolerance() const {
    return RELATIVE_TOLERANCE * size;
}

void
PatchMesh::assignSegmentsToRoots() {
    java::ArrayList<DiscontinuitySegment> segments;
    for ( int i = 0; i < discontinuities.getNumberOfSegments(); i++ ) {
        segments.add(discontinuities.getSegment(i));
    }
    for ( int i = 0; i < numberOfRoots; i++ ) {
        roots[i]->setSegments(segments, getLengthTolerance());
    }
}

const LocalMesh *
PatchMesh::getLocalMesh() const {
    return localMesh;
}

LocalMesh *
PatchMesh::getLocalMeshForUpdate() {
    return localMesh;
}

void
PatchMesh::setLocalMesh(LocalMesh *value) {
    delete localMesh;
    localMesh = value;
}

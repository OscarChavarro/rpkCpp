#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/PlanarClipping.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/LocalMesh.h"

const double PatchMesh::RELATIVE_TOLERANCE = 1.0e-7;

PatchMesh::PatchMesh(
    const GalerkinFaceTable &faces,
    const int inFaceIndex,
    const int inMaterialId,
    const int inIndex,
    int *nextElementIdRef):
    face(faces.getFace(inFaceIndex)),
    faceIndex(inFaceIndex),
    twinFaceIndex(faces.getTwin(inFaceIndex)),
    materialId(inMaterialId),
    index(inIndex),
    frame(faces.getFace(inFaceIndex)),
    reflectance(faces.getRd(inFaceIndex)),
    selfEmittedRadiance(),
    roots(),
    numberOfRoots(0),
    outline(),
    size(0.0),
    sourceLevel(0),
    directlyLit(FALSE),
    sourcePolygonIndex(-1),
    discontinuities(),
    localMesh(NULL),
    clusterNodeRef(NULL)
{
    // The face table keeps the emittance of the light sources (in units of power per area)
    if ( faces.isLightSource(faceIndex) ) {
        selfEmittedRadiance = faces.getEd(faceIndex).scaleInverse(M_PI);
    }

    Vector2Dd p[4];
    const int n = face.getNumberOfVertices();
    int i;
    for ( i = 0; i < n && i < 4; i++ ) {
        p[i] = frame.toPlane(face.getPosition(i));
        outline.add(p[i]);
    }
    PlanarClipping::makeCounterClockwise(&outline);
    for ( i = 0; i < n && i < 4; i++ ) {
        for ( int j = i + 1; j < n && j < 4; j++ ) {
            const double d = p[j].subtract(p[i]).length();
            size = d > size ? d : size;
        }
    }
    if ( n == 3 ) {
        roots[0] = new TriangleElement((*nextElementIdRef)++, this, NULL, p[0], p[1], p[2]);
        numberOfRoots = 1;
    } else {
        // Shorter diagonal
        if ( p[2].subtract(p[0]).lengthSquared() <= p[3].subtract(p[1]).lengthSquared() ) {
            roots[0] = new TriangleElement((*nextElementIdRef)++, this, NULL, p[0], p[1], p[2]);
            roots[1] = new TriangleElement((*nextElementIdRef)++, this, NULL, p[0], p[2], p[3]);
        } else {
            roots[0] = new TriangleElement((*nextElementIdRef)++, this, NULL, p[0], p[1], p[3]);
            roots[1] = new TriangleElement((*nextElementIdRef)++, this, NULL, p[1], p[2], p[3]);
        }
        numberOfRoots = 2;
    }
    for ( i = 0; i < numberOfRoots; i++ ) {
        roots[i]->setRadiance(selfEmittedRadiance);
    }
}

PatchMesh::~PatchMesh() {
    for ( int i = 0; i < numberOfRoots; i++ ) {
        delete roots[i];
    }
    delete localMesh;
}

const PlanarFace &
PatchMesh::getFace() const {
    return face;
}

int
PatchMesh::getFaceIndex() const {
    return faceIndex;
}

int
PatchMesh::getTwinFaceIndex() const {
    return twinFaceIndex;
}

int
PatchMesh::getMaterialId() const {
    return materialId;
}

ClusterNode *PatchMesh::getClusterNode() const { return clusterNodeRef; }
void PatchMesh::setClusterNode(ClusterNode *nodeRef) { clusterNodeRef = nodeRef; }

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
    const double tolerance = face.getTolerance();
    int i;
    for ( i = 0; i < numberOfRoots; i++ ) {
        /// BORROW: result of `TriangleElement::leafAt`; valid in this function; never deleted here.
        const TriangleElement *leafRef = roots[i]->leafAt(point, tolerance);
        if ( leafRef != NULL ) {
            return leafRef;
        }
    }
    // Outside by rounding: retry with a wider tolerance, then give the first root's leaf
    for ( i = 0; i < numberOfRoots; i++ ) {
        /// BORROW: result of `TriangleElement::leafAt`; valid in this function; never deleted here.
        const TriangleElement *leafRef = roots[i]->leafAt(point, 1.0e3 * tolerance);
        if ( leafRef != NULL ) {
            return leafRef;
        }
    }
    /// BORROW: result of `TriangleElement::getChild`, element of `roots`; valid in this function;
    /// never deleted here.
    const TriangleElement *elementRef = roots[0];
    while ( !elementRef->isLeaf() ) {
        elementRef = elementRef->getChild(0);
    }
    return elementRef;
}

const ArrayList<Vector2Dd> &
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

BOOLEAN
PatchMesh::isDirectlyLit() const {
    return directlyLit;
}

void
PatchMesh::setDirectlyLit(BOOLEAN value) {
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
    ArrayList<DiscontinuitySegment> segments;
    int i;
    for ( i = 0; i < discontinuities.getNumberOfSegments(); i++ ) {
        segments.add(discontinuities.getSegment(i));
    }
    for ( i = 0; i < numberOfRoots; i++ ) {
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

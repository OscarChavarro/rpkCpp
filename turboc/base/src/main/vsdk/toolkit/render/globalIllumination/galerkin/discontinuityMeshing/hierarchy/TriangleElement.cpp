#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/PlanarClipping.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/TriangleLink.h"

TriangleElement::TriangleElement(
    int inId,
    PatchMesh *inMeshRef,
    TriangleElement *inParentRef,
    const Vector2Dd &a,
    const Vector2Dd &b,
    const Vector2Dd &c):
    id(inId),
    meshRef(inMeshRef),
    parentRef(inParentRef),
    children(),
    numberOfChildren(0),
    planeVertex(),
    spaceVertex(),
    area(0.0),
    radiance(),
    receivedRadiance(),
    clusterReceived(),
    splitRequested(FALSE),
    segments(),
    links()
{
    planeVertex[0] = a;
    planeVertex[1] = b;
    planeVertex[2] = c;
    int i;
    for ( i = 0; i < 3; i++ ) {
        spaceVertex[i] = meshRef->getFrame().toSpace(planeVertex[i]);
    }
    const Vector2Dd ab = b.subtract(a);
    const Vector2Dd ac = c.subtract(a);
    area = 0.5 * Math::abs(ab.x() * ac.y() - ab.y() * ac.x());
    for ( i = 0; i < MAXIMUM_CHILDREN; i++ ) {
        children[i] = NULL;
    }
}

TriangleElement::~TriangleElement() {
    int i;
    for ( i = 0; i < numberOfChildren; i++ ) {
        delete children[i];
    }
    for ( i = 0; i < links.size(); i++ ) {
        delete links.get(i);
    }
}

int
TriangleElement::getId() const {
    return id;
}

PatchMesh *
TriangleElement::getMesh() const {
    return meshRef;
}

TriangleElement *
TriangleElement::getParent() const {
    return parentRef;
}

BOOLEAN
TriangleElement::isLeaf() const {
    return numberOfChildren == 0;
}

int
TriangleElement::getNumberOfChildren() const {
    return numberOfChildren;
}

TriangleElement *
TriangleElement::getChild(int index) const {
    return children[index];
}

void
TriangleElement::setChildren(TriangleElement *const newChildrenRef[], int count) {
    for ( int i = 0; i < count && i < MAXIMUM_CHILDREN; i++ ) {
        children[i] = newChildrenRef[i];
    }
    numberOfChildren = count < MAXIMUM_CHILDREN ? count : MAXIMUM_CHILDREN;
}

const Vector2Dd &
TriangleElement::getPlaneVertex(int index) const {
    return planeVertex[index];
}

const Vector3Dd &
TriangleElement::getSpaceVertex(int index) const {
    return spaceVertex[index];
}

double
TriangleElement::getArea() const {
    return area;
}

Vector3Dd
TriangleElement::spacePointAt(double u, double v) const {
    return spaceVertex[0]
        .add(spaceVertex[1].subtract(spaceVertex[0]).multiply(u))
        .add(spaceVertex[2].subtract(spaceVertex[0]).multiply(v));
}

BOOLEAN
TriangleElement::contains(const Vector2Dd &point, double tolerance) const {
    // Signed areas of the point against each edge, relative to the triangle size
    for ( int i = 0; i < 3; i++ ) {
        const Vector2Dd &p = planeVertex[i];
        const Vector2Dd &q = planeVertex[(i + 1) % 3];
        const Vector2Dd edge = q.subtract(p);
        const Vector2Dd toPoint = point.subtract(p);
        const double cross = edge.x() * toPoint.y() - edge.y() * toPoint.x();
        if ( cross < -tolerance * edge.length() ) {
            return FALSE;
        }
    }
    return TRUE;
}

const TriangleElement *
TriangleElement::leafAt(const Vector2Dd &point, double tolerance) const {
    if ( !contains(point, tolerance) ) {
        return NULL;
    }
    /// BORROW: `nextRef`, this object; valid in this function; never deleted here.
    const TriangleElement *elementRef = this;
    while ( !elementRef->isLeaf() ) {
        /// BORROW: element of `children`; valid in this function; never deleted here.
        const TriangleElement *nextRef = NULL;
        for ( int i = 0; i < elementRef->numberOfChildren && nextRef == NULL; i++ ) {
            if ( elementRef->children[i]->contains(point, tolerance) ) {
                nextRef = elementRef->children[i];
            }
        }
        if ( nextRef == NULL ) {
            // On a shared edge, out by rounding: the first child is as good as any
            nextRef = elementRef->children[0];
        }
        elementRef = nextRef;
    }
    return elementRef;
}

const ColorRgb &
TriangleElement::getRadiance() const {
    return radiance;
}

void
TriangleElement::setRadiance(const ColorRgb &value) {
    radiance = value;
}

const ColorRgb &
TriangleElement::getReceivedRadiance() const {
    return receivedRadiance;
}

void
TriangleElement::setReceivedRadiance(const ColorRgb &value) {
    receivedRadiance = value;
}

const ColorRgb &TriangleElement::getClusterReceived() const { return clusterReceived; }
void TriangleElement::setClusterReceived(const ColorRgb &value) { clusterReceived = value; }

Vector2Dd
TriangleElement::getPlaneCentroid() const {
    return planeVertex[0].add(planeVertex[1]).add(planeVertex[2]).multiply(1.0 / 3.0);
}

int
TriangleElement::getNumberOfSegments() const {
    return ((int)(segments.size()));
}

const DiscontinuitySegment &
TriangleElement::getSegment(int i) const {
    return segments.get(i);
}

BOOLEAN
TriangleElement::hasSegmentsOf(int source) const {
    for ( long i = 0; i < segments.size(); i++ ) {
        if ( segments.get(i).getSource() == source ) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOLEAN
TriangleElement::hasRelevantSegments(int source) const {
    for ( long i = 0; i < segments.size(); i++ ) {
        const DiscontinuitySegment &segment = segments.get(i);
        if ( segment.getType() == DiscontinuitySegment::D0 || (source >= 0 && segment.getSource() == source) ) {
            return TRUE;
        }
    }
    return FALSE;
}

void
TriangleElement::setSegments(const ArrayList<DiscontinuitySegment> &candidates, double tolerance) {
    ArrayList<Vector2Dd> outline;
    for ( int i = 0; i < 3; i++ ) {
        outline.add(planeVertex[i]);
    }
    PlanarClipping::makeCounterClockwise(&outline);
    segments.clear();
    long c;
    for ( c = 0; c < candidates.size(); c++ ) {
        Vector2Dd a = candidates.get(c).getStart();
        Vector2Dd b = candidates.get(c).getEnd();
        if ( !PlanarClipping::clipSegmentToConvex(outline, &a, &b, 0.0) ) {
            continue;
        }
        if ( b.subtract(a).length() <= tolerance || PlanarClipping::liesOnConvexBoundary(outline, a, b, tolerance) ) {
            continue;
        }
        segments.add(candidates.get(c).withEnds(a, b));
    }
}

BOOLEAN
TriangleElement::isSplitRequested() const {
    return splitRequested;
}

void
TriangleElement::setSplitRequested(BOOLEAN value) {
    splitRequested = value;
}

int
TriangleElement::getNumberOfLinks() const {
    return ((int)(links.size()));
}

TriangleLink *
TriangleElement::getLink(int index) const {
    return links.get(index);
}

void
TriangleElement::addLink(TriangleLink *link) {
    links.add(link);
}

void
TriangleElement::releaseLinks(ArrayList<TriangleLink *> *takenRef) {
    for ( int i = 0; i < links.size(); i++ ) {
        takenRef->add(links.get(i));
    }
    links.clear();
}

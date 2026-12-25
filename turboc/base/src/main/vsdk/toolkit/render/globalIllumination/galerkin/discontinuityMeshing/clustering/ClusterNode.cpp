#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"

ClusterNode::ClusterNode(PatchMesh *inMeshRef):
    id(-1), parentRef(NULL), children(), meshRef(inMeshRef), firstFace(-1), lastFace(-1), area(0.0),
    minimum(), maximum(), hasBounds(FALSE), radiance(), minimumRadiance(), maximumRadiance(), maximumReflectance(),
    receivedRadiance(), accumulatedReceived(), samplesRef(), numberOfSamples(0), discontinuities(FALSE),
    sourcePolygons(FALSE)
{
}

ClusterNode::~ClusterNode() {
    for ( int i = 0; i < children.size(); i++ ) delete children.get(i);
    if ( meshRef != NULL && meshRef->getClusterNode() == this ) meshRef->setClusterNode(NULL);
}

void ClusterNode::addChild(ClusterNode *child) {
    child->parentRef = this;
    children.add(child);
}

void ClusterNode::setId(int value) { id = value; }

void ClusterNode::includePoint(const Vector3Dd &p) {
    if ( !hasBounds ) {
        minimum = maximum = p;
        hasBounds = TRUE;
        return;
    }
    minimum = Vector3Dd(p.x() < minimum.x() ? p.x() : minimum.x(),
        p.y() < minimum.y() ? p.y() : minimum.y(), p.z() < minimum.z() ? p.z() : minimum.z());
    maximum = Vector3Dd(p.x() > maximum.x() ? p.x() : maximum.x(),
        p.y() > maximum.y() ? p.y() : maximum.y(), p.z() > maximum.z() ? p.z() : maximum.z());
}

void ClusterNode::includeBounds(const ClusterNode *childRef) {
    if ( childRef->hasBounds ) {
        includePoint(childRef->minimum);
        includePoint(childRef->maximum);
    }
}

void ClusterNode::finish() {
    if ( meshRef != NULL ) {
        firstFace = lastFace = meshRef->getFaceIndex();
        maximumReflectance = meshRef->getReflectance();
        for ( int i = 0; i < meshRef->getNumberOfRoots(); i++ ) {
            /// BORROW: result of `PatchMesh::getRoot`; valid in this function; never deleted here.
            const TriangleElement *triangleRef = meshRef->getRoot(i);
            area += triangleRef->getArea();
            for ( int k = 0; k < 3; k++ ) includePoint(triangleRef->getSpaceVertex(k));
        }
    } else {
        for ( int i = 0; i < children.size(); i++ ) {
            /// BORROW: element of `children`; valid in this function; never deleted here.
            ClusterNode *childRef = children.get(i);
            childRef->finish();
            if ( i == 0 ) firstFace = childRef->firstFace;
            lastFace = childRef->lastFace;
            area += childRef->area;
            maximumReflectance = maximumReflectance.maximum(childRef->maximumReflectance);
            includeBounds(childRef);
        }
    }
    if ( area > 0.0 ) {
        for ( int i = 0; i < NUMBER_OF_SAMPLES; i++ ) {
            samplesRef[i] = triangleAtArea(area * ((i + 0.5) / NUMBER_OF_SAMPLES));
        }
        numberOfSamples = NUMBER_OF_SAMPLES;
    }
}

const TriangleElement *ClusterNode::triangleAtArea(double offset) const {
    if ( meshRef != NULL ) {
        for ( int i = 0; i < meshRef->getNumberOfRoots(); i++ ) {
            /// BORROW: result of `PatchMesh::getRoot`; valid in this function; never deleted here.
            const TriangleElement *triangleRef = meshRef->getRoot(i);
            if ( offset < triangleRef->getArea() ) return triangleRef;
            offset -= triangleRef->getArea();
        }
    } else {
        for ( int i = 0; i < children.size(); i++ ) {
            /// BORROW: element of `children`; valid in this function; never deleted here.
            const ClusterNode *childRef = children.get(i);
            if ( offset < childRef->area ) return childRef->triangleAtArea(offset);
            offset -= childRef->area;
        }
    }
    return NULL;
}

void ClusterNode::leafRange(const TriangleElement *elementRef, ColorRgb *lowRef, ColorRgb *highRef, BOOLEAN *firstRef) {
    if ( elementRef->isLeaf() ) {
        if ( *firstRef ) {
            *lowRef = *highRef = elementRef->getRadiance();
            *firstRef = FALSE;
        } else {
            *lowRef = lowRef->minimum(elementRef->getRadiance());
            *highRef = highRef->maximum(elementRef->getRadiance());
        }
        return;
    }
    for ( int i = 0; i < elementRef->getNumberOfChildren(); i++ ) leafRange(elementRef->getChild(i), lowRef, highRef, firstRef);
}

void ClusterNode::updateRadiance() {
    ColorRgb sum;
    BOOLEAN first = TRUE;
    if ( meshRef != NULL ) {
        for ( int i = 0; i < meshRef->getNumberOfRoots(); i++ ) {
            /// BORROW: result of `PatchMesh::getRoot`; valid in this function; never deleted here.
            const TriangleElement *triangleRef = meshRef->getRoot(i);
            if ( triangleRef->getArea() <= 0.0 ) continue;
            sum = sum.addScaled(triangleRef->getArea(), triangleRef->getRadiance());
            leafRange(triangleRef, &minimumRadiance, &maximumRadiance, &first);
        }
    } else {
        for ( int i = 0; i < children.size(); i++ ) {
            /// BORROW: element of `children`; valid in this function; never deleted here.
            ClusterNode *childRef = children.get(i);
            childRef->updateRadiance();
            if ( childRef->area <= 0.0 ) continue;
            sum = sum.addScaled(childRef->area, childRef->radiance);
            if ( first ) {
                minimumRadiance = childRef->minimumRadiance;
                maximumRadiance = childRef->maximumRadiance;
                first = FALSE;
            } else {
                minimumRadiance = minimumRadiance.minimum(childRef->minimumRadiance);
                maximumRadiance = maximumRadiance.maximum(childRef->maximumRadiance);
            }
        }
    }
    if ( area > 0.0 ) {
        radiance = sum.multiply(1.0 / area);
    } else {
        radiance = ColorRgb();
    }
    if ( first ) minimumRadiance = maximumRadiance = ColorRgb();
}

void ClusterNode::pushReceived(const ColorRgb &incoming) {
    accumulatedReceived = incoming.add(receivedRadiance);
    for ( int i = 0; i < children.size(); i++ ) {
        children.get(i)->pushReceived(accumulatedReceived);
    }
}

int ClusterNode::getId() const { return id; }
ClusterNode *ClusterNode::getParent() const { return parentRef; }
int ClusterNode::getNumberOfChildren() const { return ((int)(children.size())); }
ClusterNode *ClusterNode::getChild(int i) const { return children.get(i); }
PatchMesh *ClusterNode::getMesh() const { return meshRef; }
int ClusterNode::getFirstFace() const { return firstFace; }
int ClusterNode::getLastFace() const { return lastFace; }
double ClusterNode::getArea() const { return area; }
BOOLEAN ClusterNode::hasBoundingBox() const { return hasBounds; }
const Vector3Dd &ClusterNode::getMinimum() const { return minimum; }
const Vector3Dd &ClusterNode::getMaximum() const { return maximum; }
const ColorRgb &ClusterNode::getRadiance() const { return radiance; }
const ColorRgb &ClusterNode::getMinimumRadiance() const { return minimumRadiance; }
const ColorRgb &ClusterNode::getMaximumRadiance() const { return maximumRadiance; }
const ColorRgb &ClusterNode::getMaximumReflectance() const { return maximumReflectance; }
const ColorRgb &ClusterNode::getReceivedRadiance() const { return receivedRadiance; }
const ColorRgb &ClusterNode::getAccumulatedReceived() const { return accumulatedReceived; }
void ClusterNode::setReceivedRadiance(const ColorRgb &value) { receivedRadiance = value; }
int ClusterNode::getNumberOfSamples() const { return numberOfSamples; }
const TriangleElement *ClusterNode::getSample(int index) const { return samplesRef[index]; }

void ClusterNode::markDiscontinuities() {
    discontinuities = FALSE;
    sourcePolygons = FALSE;
    if ( meshRef != NULL ) {
        discontinuities = meshRef->getDiscontinuities().getNumberOfSegments() > 0;
        sourcePolygons = meshRef->getSourcePolygonIndex() >= 0;
    }
    for ( int i = 0; i < children.size(); i++ ) {
        /// BORROW: element of `children`; valid in this function; never deleted here.
        ClusterNode *childRef = children.get(i);
        childRef->markDiscontinuities();
        discontinuities = discontinuities || childRef->discontinuities;
        sourcePolygons = sourcePolygons || childRef->sourcePolygons;
    }
}

BOOLEAN ClusterNode::hasDiscontinuities() const { return discontinuities; }
BOOLEAN ClusterNode::containsSourcePolygon() const { return sourcePolygons; }

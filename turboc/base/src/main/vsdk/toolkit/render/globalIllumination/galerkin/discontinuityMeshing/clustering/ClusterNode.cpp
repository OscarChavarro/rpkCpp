#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"

ClusterNode::ClusterNode(PatchMesh *inMesh):
    id(-1), parent(NULL), children(), mesh(inMesh), firstFace(-1), lastFace(-1), area(0.0),
    minimum(), maximum(), hasBounds(FALSE), radiance(), minimumRadiance(), maximumRadiance(), maximumReflectance(),
    receivedRadiance(), accumulatedReceived(), samples(), numberOfSamples(0), discontinuities(FALSE),
    sourcePolygons(FALSE)
{
}

ClusterNode::~ClusterNode() {
    for ( int i = 0; i < children.size(); i++ ) delete children.get(i);
    if ( mesh != NULL && mesh->getClusterNode() == this ) mesh->setClusterNode(NULL);
}

void ClusterNode::addChild(ClusterNode *child) {
    child->parent = this;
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

void ClusterNode::includeBounds(const ClusterNode *child) {
    if ( child->hasBounds ) {
        includePoint(child->minimum);
        includePoint(child->maximum);
    }
}

void ClusterNode::finish() {
    if ( mesh != NULL ) {
        firstFace = lastFace = mesh->getFaceIndex();
        maximumReflectance = mesh->getReflectance();
        for ( int i = 0; i < mesh->getNumberOfRoots(); i++ ) {
            const TriangleElement *triangle = mesh->getRoot(i);
            area += triangle->getArea();
            for ( int k = 0; k < 3; k++ ) includePoint(triangle->getSpaceVertex(k));
        }
    } else {
        for ( int i = 0; i < children.size(); i++ ) {
            ClusterNode *child = children.get(i);
            child->finish();
            if ( i == 0 ) firstFace = child->firstFace;
            lastFace = child->lastFace;
            area += child->area;
            maximumReflectance = maximumReflectance.maximum(child->maximumReflectance);
            includeBounds(child);
        }
    }
    if ( area > 0.0 ) {
        for ( int i = 0; i < NUMBER_OF_SAMPLES; i++ ) {
            samples[i] = triangleAtArea(area * ((i + 0.5) / NUMBER_OF_SAMPLES));
        }
        numberOfSamples = NUMBER_OF_SAMPLES;
    }
}

const TriangleElement *ClusterNode::triangleAtArea(double offset) const {
    if ( mesh != NULL ) {
        for ( int i = 0; i < mesh->getNumberOfRoots(); i++ ) {
            const TriangleElement *triangle = mesh->getRoot(i);
            if ( offset < triangle->getArea() ) return triangle;
            offset -= triangle->getArea();
        }
    } else {
        for ( int i = 0; i < children.size(); i++ ) {
            const ClusterNode *child = children.get(i);
            if ( offset < child->area ) return child->triangleAtArea(offset);
            offset -= child->area;
        }
    }
    return NULL;
}

void ClusterNode::leafRange(const TriangleElement *element, ColorRgb *low, ColorRgb *high, BOOLEAN *first) {
    if ( element->isLeaf() ) {
        if ( *first ) {
            *low = *high = element->getRadiance();
            *first = FALSE;
        } else {
            *low = low->minimum(element->getRadiance());
            *high = high->maximum(element->getRadiance());
        }
        return;
    }
    for ( int i = 0; i < element->getNumberOfChildren(); i++ ) leafRange(element->getChild(i), low, high, first);
}

void ClusterNode::updateRadiance() {
    ColorRgb sum;
    BOOLEAN first = TRUE;
    if ( mesh != NULL ) {
        for ( int i = 0; i < mesh->getNumberOfRoots(); i++ ) {
            const TriangleElement *triangle = mesh->getRoot(i);
            if ( triangle->getArea() <= 0.0 ) continue;
            sum = sum.addScaled(triangle->getArea(), triangle->getRadiance());
            leafRange(triangle, &minimumRadiance, &maximumRadiance, &first);
        }
    } else {
        for ( int i = 0; i < children.size(); i++ ) {
            ClusterNode *child = children.get(i);
            child->updateRadiance();
            if ( child->area <= 0.0 ) continue;
            sum = sum.addScaled(child->area, child->radiance);
            if ( first ) {
                minimumRadiance = child->minimumRadiance;
                maximumRadiance = child->maximumRadiance;
                first = FALSE;
            } else {
                minimumRadiance = minimumRadiance.minimum(child->minimumRadiance);
                maximumRadiance = maximumRadiance.maximum(child->maximumRadiance);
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
ClusterNode *ClusterNode::getParent() const { return parent; }
int ClusterNode::getNumberOfChildren() const { return ((int)(children.size())); }
ClusterNode *ClusterNode::getChild(int i) const { return children.get(i); }
PatchMesh *ClusterNode::getMesh() const { return mesh; }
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
const TriangleElement *ClusterNode::getSample(int index) const { return samples[index]; }

void ClusterNode::markDiscontinuities() {
    discontinuities = FALSE;
    sourcePolygons = FALSE;
    if ( mesh != NULL ) {
        discontinuities = mesh->getDiscontinuities().getNumberOfSegments() > 0;
        sourcePolygons = mesh->getSourcePolygonIndex() >= 0;
    }
    for ( int i = 0; i < children.size(); i++ ) {
        ClusterNode *child = children.get(i);
        child->markDiscontinuities();
        discontinuities = discontinuities || child->discontinuities;
        sourcePolygons = sourcePolygons || child->sourcePolygons;
    }
}

BOOLEAN ClusterNode::hasDiscontinuities() const { return discontinuities; }
BOOLEAN ClusterNode::containsSourcePolygon() const { return sourcePolygons; }

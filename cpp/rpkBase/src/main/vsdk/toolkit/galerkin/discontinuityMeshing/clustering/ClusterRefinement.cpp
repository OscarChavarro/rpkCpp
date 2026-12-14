#include <cmath>

#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterRefinement.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterPair.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterTransport.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"

static double areaOf(const ClusterEndpoint &e) {
    return e.getCluster() != nullptr ? e.getCluster()->getArea() : e.getTriangle()->getArea();
}

static bool canSplit(const ClusterEndpoint &e, double minimumArea) {
    return e.getCluster() != nullptr ? e.getNumberOfChildren() > 0
        : (!e.getTriangle()->isLeaf() || e.getTriangle()->getArea() > minimumArea);
}

static bool hasDiscontinuities(const ClusterNode *node) {
    if ( node->getMesh() != nullptr ) {
        return node->getMesh()->getDiscontinuities().getNumberOfSegments() > 0;
    }
    for ( int i = 0; i < node->getNumberOfChildren(); i++ ) {
        if ( hasDiscontinuities(node->getChild(i)) ) return true;
    }
    return false;
}

static bool boxesOverlap(const ClusterEndpoint &a, const ClusterEndpoint &b) {
    Vector3Dd amin, amax, bmin, bmax;
    const ClusterEndpoint *endpoints[2] = { &a, &b };
    Vector3Dd *mins[2] = { &amin, &bmin };
    Vector3Dd *maxs[2] = { &amax, &bmax };
    for ( int e = 0; e < 2; e++ ) {
        if ( endpoints[e]->getCluster() != nullptr ) {
            const ClusterNode *node = endpoints[e]->getCluster();
            if ( !node->hasBoundingBox() ) return false;
            *mins[e] = node->getMinimum();
            *maxs[e] = node->getMaximum();
        } else {
            const TriangleElement *t = endpoints[e]->getTriangle();
            double lo[3], hi[3];
            for ( int k = 0; k < 3; k++ ) lo[k] = hi[k] = t->getSpaceVertex(0).component(k);
            for ( int v = 1; v < 3; v++ ) {
                for ( int k = 0; k < 3; k++ ) {
                    const double x = t->getSpaceVertex(v).component(k);
                    if ( x < lo[k] ) lo[k] = x;
                    if ( x > hi[k] ) hi[k] = x;
                }
            }
            *mins[e] = Vector3Dd(lo[0], lo[1], lo[2]);
            *maxs[e] = Vector3Dd(hi[0], hi[1], hi[2]);
        }
    }
    for ( int k = 0; k < 3; k++ ) {
        if ( amax.component(k) < bmin.component(k) || bmax.component(k) < amin.component(k) ) return false;
    }
    return true;
}

ClusterRefinement::Decision ClusterRefinement::decide(const ClusterPair &pair, const ClusterTransport &transport,
    double minimumArea, double thresholdNumerator)
{
    const ClusterEndpoint &receiver = pair.getReceiver();
    const ClusterEndpoint &source = pair.getSource();
    const double receiverArea = areaOf(receiver);
    if ( receiverArea <= 0.0 || areaOf(source) <= 0.0 ) return KEEP;
    const bool receiverCluster = receiver.getCluster() != nullptr && canSplit(receiver, minimumArea);
    const bool sourceCluster = source.getCluster() != nullptr && canSplit(source, minimumArea);
    const double sourceMaximum = source.getCluster() != nullptr
        ? source.getCluster()->getMaximumRadiance().maximumComponent()
        : source.getTriangle()->getRadiance().maximumComponent();
    // Sampled cluster factors cannot classify a receiver's shadow boundary.
    // Expose its triangles and keep splitting crossed triangles before gathering.
    if ( sourceMaximum > 0.0 ) {
        const bool crossed = receiver.getCluster() != nullptr
            ? hasDiscontinuities(receiver.getCluster())
            : receiver.getTriangle()->getNumberOfSegments() > 0;
        if ( crossed && sourceCluster ) return SPLIT_SOURCE;
        if ( crossed && receiverCluster ) return SPLIT_RECEIVER;
        if ( receiver.getTriangle() != nullptr && receiver.getTriangle()->getNumberOfSegments() > 0
          && canSplit(receiver, minimumArea) ) return SPLIT_RECEIVER;
    }
    if ( transport.hasCoincidentSamples() || boxesOverlap(receiver, source) ) {
        if ( receiverCluster ) return SPLIT_RECEIVER;
        if ( sourceCluster ) return SPLIT_SOURCE;
    }
    if ( sourceCluster && source.getCluster()->getMaximumRadiance().maximumComponent() > 0.0 ) {
        bool anySampleLit = false;
        for ( int i = 0; i < source.getCluster()->getNumberOfSamples(); i++ ) {
            if ( source.getCluster()->getSample(i)->getRadiance().maximumComponent() > 0.0 ) anySampleLit = true;
        }
        if ( !anySampleLit ) return SPLIT_SOURCE;
    }
    if ( transport.getMaximumFactor() <= 0.0 && sourceMaximum > 0.0 ) {
        if ( receiverCluster ) return SPLIT_RECEIVER;
        if ( sourceCluster ) return SPLIT_SOURCE;
    }
    // The sample-based extrema do not establish a mathematical error bound.
    if ( transport.estimateError(pair).maximumComponent() <= thresholdNumerator / (M_PI * receiverArea) ) return KEEP;
    const bool splitReceiver = canSplit(receiver, minimumArea);
    const bool splitSource = canSplit(source, minimumArea);
    if ( splitReceiver && (!splitSource || receiverArea >= areaOf(source)) ) return SPLIT_RECEIVER;
    if ( splitSource ) return SPLIT_SOURCE;
    return KEEP;
}

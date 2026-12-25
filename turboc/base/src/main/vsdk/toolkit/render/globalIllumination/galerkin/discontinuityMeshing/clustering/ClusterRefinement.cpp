#include <cmath>

#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterRefinement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterPair.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterTransport.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"

double
ClusterRefinement::areaOf(const ClusterEndpoint &e) {
    return e.getCluster() != NULL ? e.getCluster()->getArea() : e.getTriangle()->getArea();
}

BOOLEAN
ClusterRefinement::canSplit(const ClusterEndpoint &e, double minimumArea) {
    if ( e.getCluster() != NULL ) return e.getNumberOfChildren() > 0;
    return !e.getTriangle()->isLeaf() || e.getTriangle()->getArea() > minimumArea;
}

/**
Whether the error of the link may be due to a shadow boundary that the
discontinuity location has found on the receiver: the source holds a patch on
a source polygon (or, for a triangle, is on one) and the receiver holds
segments of it (or contact lines)
*/
BOOLEAN
ClusterRefinement::relevantDiscontinuities(const ClusterEndpoint &receiver, const ClusterEndpoint &source) {
    if ( source.getCluster() != NULL ) {
        if ( !source.getCluster()->containsSourcePolygon() ) return FALSE;
        if ( receiver.getCluster() != NULL ) return receiver.getCluster()->hasDiscontinuities();
        return receiver.getTriangle()->getNumberOfSegments() > 0;
    }
    const int sourcePolygon = source.getTriangle()->getMesh()->getSourcePolygonIndex();
    if ( sourcePolygon < 0 ) return FALSE;
    if ( receiver.getCluster() != NULL ) return receiver.getCluster()->hasDiscontinuities();
    return receiver.getTriangle()->hasRelevantSegments(sourcePolygon);
}

BOOLEAN
ClusterRefinement::boxesOverlap(const ClusterEndpoint &a, const ClusterEndpoint &b) {
    Vector3Dd amin, amax, bmin, bmax;
    /// BORROW: parameters `a` and `b`; valid in this function; never deleted here.
    const ClusterEndpoint *endpointsRef[2] = { &a, &b };
    /// BORROW: `amin` and `bmin`; valid in this function; never deleted here.
    Vector3Dd *minsRef[2] = { &amin, &bmin };
    /// BORROW: `amax` and `bmax`; valid in this function; never deleted here.
    Vector3Dd *maxsRef[2] = { &amax, &bmax };
    for ( int e = 0; e < 2; e++ ) {
        if ( endpointsRef[e]->getCluster() != NULL ) {
            /// BORROW: result of `ClusterEndpoint::getCluster`; valid in this function; never
            /// deleted here.
            const ClusterNode *nodeRef = endpointsRef[e]->getCluster();
            if ( !nodeRef->hasBoundingBox() ) return FALSE;
            *minsRef[e] = nodeRef->getMinimum();
            *maxsRef[e] = nodeRef->getMaximum();
        } else {
            /// BORROW: result of `ClusterEndpoint::getTriangle`; valid in this function; never
            /// deleted here.
            const TriangleElement *tRef = endpointsRef[e]->getTriangle();
            double lo[3], hi[3];
            for ( int k = 0; k < 3; k++ ) lo[k] = hi[k] = tRef->getSpaceVertex(0).component(k);
            for ( int v = 1; v < 3; v++ ) {
                for ( int k = 0; k < 3; k++ ) {
                    const double x = tRef->getSpaceVertex(v).component(k);
                    if ( x < lo[k] ) lo[k] = x;
                    if ( x > hi[k] ) hi[k] = x;
                }
            }
            *minsRef[e] = Vector3Dd(lo[0], lo[1], lo[2]);
            *maxsRef[e] = Vector3Dd(hi[0], hi[1], hi[2]);
        }
    }
    for ( int k = 0; k < 3; k++ ) {
        if ( amax.component(k) < bmin.component(k) || bmax.component(k) < amin.component(k) ) return FALSE;
    }
    return TRUE;
}

/**
Refinement of a link with a cluster endpoint, as hierarchical radiosity with
clustering ([SILL1995a]): structural splits first (overlapping endpoints),
then the error estimate decides. A sampled transport of zero gives a zero
estimate, and the link is kept: the sampled extrema are an estimate, not a
mathematical bound (doc/discontinuityMeshing.md, decision 14). When the
estimate is too large and the receiver holds discontinuities relevant to the
source, the endpoints are split towards triangles, so that the triangle
links can use the shadow regions and the discontinuity split
*/
ClusterRefinement::Decision ClusterRefinement::decide(const ClusterPair &pair, const ClusterTransport &transport,
    double minimumArea, double thresholdNumerator)
{
    const ClusterEndpoint &receiver = pair.getReceiver();
    const ClusterEndpoint &source = pair.getSource();
    const double receiverArea = areaOf(receiver);
    if ( receiverArea <= 0.0 || areaOf(source) <= 0.0 ) return KEEP;
    const BOOLEAN receiverCluster = receiver.getCluster() != NULL && canSplit(receiver, minimumArea);
    const BOOLEAN sourceCluster = source.getCluster() != NULL && canSplit(source, minimumArea);
    if ( transport.hasCoincidentSamples() || boxesOverlap(receiver, source) ) {
        if ( receiverCluster ) return SPLIT_RECEIVER;
        if ( sourceCluster ) return SPLIT_SOURCE;
    }
    if ( transport.estimateError(pair).maximumComponent() <= thresholdNumerator / (M_PI * receiverArea) ) return KEEP;
    if ( relevantDiscontinuities(receiver, source) ) {
        if ( sourceCluster ) return SPLIT_SOURCE;
        if ( receiverCluster ) return SPLIT_RECEIVER;
        if ( receiver.getTriangle() != NULL && canSplit(receiver, minimumArea) ) return SPLIT_RECEIVER;
    }
    const BOOLEAN splitReceiver = canSplit(receiver, minimumArea);
    const BOOLEAN splitSource = canSplit(source, minimumArea);
    if ( splitReceiver && (!splitSource || receiverArea >= areaOf(source)) ) return SPLIT_RECEIVER;
    if ( splitSource ) return SPLIT_SOURCE;
    return KEEP;
}

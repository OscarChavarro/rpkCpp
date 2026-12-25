#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinOccluderTest.h"

const double GalerkinOccluderTest::FACE_SET_RELATIVE_MARGIN = 1e-4;

BOOLEAN
GalerkinOccluderTest::boundsPreTest(
    const AxisAlignedBoundingBox &bounds,
    const Ray *rayRef,
    const double minimumDistance,
    const double *maximumDistanceRef,
    const double epsilon)
{
    const Vector3Dd start = rayRef->getOrigin().add(rayRef->getDirection().multiply(((double)(minimumDistance))));
    if ( !bounds.containsPointWithTolerance(start, 0.0) ) {
        double tMinimum = minimumDistance;
        double tMaximum = *maximumDistanceRef;
        if ( !bounds.clipRaySegment(*rayRef, &tMinimum, &tMaximum, epsilon) ) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN
GalerkinOccluderTest::faceHit(
    const GalerkinFaceTable &faces,
    const int face,
    const Ray *rayRef,
    const BOOLEAN acceptFront,
    const BOOLEAN acceptBack,
    const double minimumDistance,
    double *maximumDistanceRef,
    const GalerkinRayExclusions &exclusions)
{
    if ( exclusions.excludesFace(face) ) {
        return FALSE;
    }
    PlanarFace::RayHit hit;
    if ( faces.getFace(face).rayHit(
            rayRef->getOrigin(), rayRef->getDirection(), acceptFront, acceptBack, minimumDistance, *maximumDistanceRef, &hit) ) {
        *maximumDistanceRef = hit.getDistance();
        return TRUE;
    }
    return FALSE;
}

int
GalerkinOccluderTest::nodeFacesFirstHit(
    const GalerkinFaceTable &faces,
    const GalerkinGeometryTable &geometries,
    const int node,
    const Ray *rayRef,
    const double minimumDistance,
    double *maximumDistanceRef,
    const GalerkinRayExclusions &exclusions)
{
    for ( int k = 0; k < geometries.getNumberOfItems(node); k++ ) {
        const int face = geometries.getItem(node, k);
        if ( faceHit(faces, face, rayRef, TRUE, FALSE, minimumDistance, maximumDistanceRef, exclusions) ) {
            return face;
        }
    }
    return -1;
}

/**
As the geometry ray test of RenderPark: an aggregate or a face set is
skipped when excluded or when the ray misses its bounding box; a mesh tests
its faces directly
*/
int
GalerkinOccluderTest::nodeFirstHit(
    const GalerkinFaceTable &faces,
    const GalerkinGeometryTable &geometries,
    const int node,
    const Ray *rayRef,
    const double minimumDistance,
    double *maximumDistanceRef,
    const GalerkinRayExclusions &exclusions,
    const double epsilon)
{
    const GalerkinGeometryNodeKind kind = geometries.getKind(node);
    if ( kind != GalerkinGeometryNodeKind::MESH ) {
        if ( exclusions.excludesNode(node) ) {
            return -1;
        }
        if ( geometries.isBounded(node)
          && !boundsPreTest(geometries.getBounds(node), rayRef, minimumDistance, maximumDistanceRef, epsilon) ) {
            return -1;
        }
    }

    if ( kind == GalerkinGeometryNodeKind::AGGREGATE ) {
        for ( int k = 0; k < geometries.getNumberOfItems(node); k++ ) {
            const int hit = nodeFirstHit(
                faces, geometries, geometries.getItem(node, k), rayRef, minimumDistance, maximumDistanceRef, exclusions, epsilon);
            if ( hit >= 0 ) {
                return hit;
            }
        }
        return -1;
    }
    return nodeFacesFirstHit(faces, geometries, node, rayRef, minimumDistance, maximumDistanceRef, exclusions);
}

int
GalerkinOccluderTest::candidatesFirstHit(
    const GalerkinFaceTable &faces,
    const GalerkinGeometryTable &geometries,
    const GalerkinCandidateList *candidatesRef,
    const Ray *rayRef,
    const double minimumDistance,
    double *maximumDistanceRef,
    const GalerkinRayExclusions &exclusions,
    const double epsilon)
{
    for ( int i = 0; candidatesRef != NULL && i < candidatesRef->size(); i++ ) {
        if ( !candidatesRef->isFaceSet(i) ) {
            const int hit = nodeFirstHit(
                faces, geometries, candidatesRef->getNode(i), rayRef, minimumDistance, maximumDistanceRef, exclusions, epsilon);
            if ( hit >= 0 ) {
                return hit;
            }
            continue;
        }

        // A face set made by shaft culling is never excluded as a whole
        if ( !boundsPreTest(candidatesRef->getBounds(i), rayRef, minimumDistance, maximumDistanceRef, epsilon) ) {
            continue;
        }
        const int hit = faceSetFirstHit(faces, *candidatesRef, i, rayRef, minimumDistance, maximumDistanceRef, exclusions);
        if ( hit >= 0 ) {
            return hit;
        }
    }
    return -1;
}

int
GalerkinOccluderTest::faceSetFirstHit(
    const GalerkinFaceTable &faces,
    const GalerkinCandidateList &candidates,
    const int entry,
    const Ray *rayRef,
    const double minimumDistance,
    double *maximumDistanceRef,
    const GalerkinRayExclusions &exclusions)
{
    for ( int k = 0; k < candidates.getNumberOfFaces(entry); k++ ) {
        const int face = candidates.getFace(entry, k);
        if ( faceHit(faces, face, rayRef, TRUE, FALSE, minimumDistance, maximumDistanceRef, exclusions) ) {
            return face;
        }
    }
    return -1;
}

/**
As the face sets that shaft culling always made: the union of the face bounds,
then enlarged by FACE_SET_RELATIVE_MARGIN (with epsilon as absolute floor)
*/
AxisAlignedBoundingBox
GalerkinOccluderTest::faceSetBounds(
    const GalerkinFaceTable &faces,
    const ArrayList<int> &faceList,
    const double epsilon)
{
    AxisAlignedBoundingBox faceBounds = AxisAlignedBoundingBox::empty();
    for ( int i = 0; i < faceList.size(); i++ ) {
        faceBounds = faceBounds.enclosing(faces.getBounds(faceList.get(i)));
    }
    AxisAlignedBoundingBox bounds = AxisAlignedBoundingBox::empty();
    bounds = bounds.enclosing(faceBounds);
    return bounds.expandedByRelativeMargin(FACE_SET_RELATIVE_MARGIN, epsilon);
}

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinOccluderTest.h"

const double GalerkinOccluderTest::FACE_SET_RELATIVE_MARGIN = 1e-4;

BOOLEAN
GalerkinOccluderTest::boundsPreTest(
    const AxisAlignedBoundingBox &bounds,
    const Ray *ray,
    const double minimumDistance,
    const double *maximumDistance,
    const double epsilon)
{
    const Vector3Dd start = ray->getOrigin().add(ray->getDirection().multiply(((double)(minimumDistance))));
    if ( !bounds.containsPointWithTolerance(start, 0.0) ) {
        double tMinimum = minimumDistance;
        double tMaximum = *maximumDistance;
        if ( !bounds.clipRaySegment(*ray, &tMinimum, &tMaximum, epsilon) ) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN
GalerkinOccluderTest::faceHit(
    const GalerkinFaceTable &faces,
    const int face,
    const Ray *ray,
    const BOOLEAN acceptFront,
    const BOOLEAN acceptBack,
    const double minimumDistance,
    double *maximumDistance,
    const GalerkinRayExclusions &exclusions)
{
    if ( exclusions.excludesFace(face) ) {
        return FALSE;
    }
    PlanarFace::RayHit hit;
    if ( faces.getFace(face).rayHit(
            ray->getOrigin(), ray->getDirection(), acceptFront, acceptBack, minimumDistance, *maximumDistance, &hit) ) {
        *maximumDistance = hit.getDistance();
        return TRUE;
    }
    return FALSE;
}

int
GalerkinOccluderTest::nodeFacesFirstHit(
    const GalerkinFaceTable &faces,
    const GalerkinGeometryTable &geometries,
    const int node,
    const Ray *ray,
    const double minimumDistance,
    double *maximumDistance,
    const GalerkinRayExclusions &exclusions)
{
    for ( int k = 0; k < geometries.getNumberOfItems(node); k++ ) {
        const int face = geometries.getItem(node, k);
        if ( faceHit(faces, face, ray, TRUE, FALSE, minimumDistance, maximumDistance, exclusions) ) {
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
    const Ray *ray,
    const double minimumDistance,
    double *maximumDistance,
    const GalerkinRayExclusions &exclusions,
    const double epsilon)
{
    const GalerkinGeometryNodeKind kind = geometries.getKind(node);
    if ( kind != GalerkinGeometryNodeKind::MESH ) {
        if ( exclusions.excludesNode(node) ) {
            return -1;
        }
        if ( geometries.isBounded(node)
          && !boundsPreTest(geometries.getBounds(node), ray, minimumDistance, maximumDistance, epsilon) ) {
            return -1;
        }
    }

    if ( kind == GalerkinGeometryNodeKind::AGGREGATE ) {
        for ( int k = 0; k < geometries.getNumberOfItems(node); k++ ) {
            const int hit = nodeFirstHit(
                faces, geometries, geometries.getItem(node, k), ray, minimumDistance, maximumDistance, exclusions, epsilon);
            if ( hit >= 0 ) {
                return hit;
            }
        }
        return -1;
    }
    return nodeFacesFirstHit(faces, geometries, node, ray, minimumDistance, maximumDistance, exclusions);
}

int
GalerkinOccluderTest::candidatesFirstHit(
    const GalerkinFaceTable &faces,
    const GalerkinGeometryTable &geometries,
    const GalerkinCandidateList *candidates,
    const Ray *ray,
    const double minimumDistance,
    double *maximumDistance,
    const GalerkinRayExclusions &exclusions,
    const double epsilon)
{
    for ( int i = 0; candidates != NULL && i < candidates->size(); i++ ) {
        if ( !candidates->isFaceSet(i) ) {
            const int hit = nodeFirstHit(
                faces, geometries, candidates->getNode(i), ray, minimumDistance, maximumDistance, exclusions, epsilon);
            if ( hit >= 0 ) {
                return hit;
            }
            continue;
        }

        // A face set made by shaft culling is never excluded as a whole
        if ( !boundsPreTest(candidates->getBounds(i), ray, minimumDistance, maximumDistance, epsilon) ) {
            continue;
        }
        const int hit = faceSetFirstHit(faces, *candidates, i, ray, minimumDistance, maximumDistance, exclusions);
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
    const Ray *ray,
    const double minimumDistance,
    double *maximumDistance,
    const GalerkinRayExclusions &exclusions)
{
    for ( int k = 0; k < candidates.getNumberOfFaces(entry); k++ ) {
        const int face = candidates.getFace(entry, k);
        if ( faceHit(faces, face, ray, TRUE, FALSE, minimumDistance, maximumDistance, exclusions) ) {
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

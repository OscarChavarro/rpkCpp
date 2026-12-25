#include <stddef.h>
#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidPredicates.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "java/lang/Math.h"

static ArrayList<Vector3Dd> buildProbeDirections()
{
    ArrayList<Vector3Dd> probes;
    probes.add(Vector3Dd(0.3172, 0.5490, 0.7725).normalized());
    probes.add(Vector3Dd(0.8030, -0.1399, 0.5793).normalized());
    probes.add(Vector3Dd(-0.4211, 0.7022, 0.5735).normalized());
    probes.add(Vector3Dd(0.6110, 0.4561, -0.6470).normalized());
    probes.add(Vector3Dd(-0.5121, -0.3307, 0.7925).normalized());
    probes.add(Vector3Dd(0.2671, -0.8113, 0.5201).normalized());
    probes.add(Vector3Dd(-0.7402, 0.4517, 0.4983).normalized());
    return probes;
}

static const ArrayList<Vector3Dd>& probeDirections()
{
    static const ArrayList<Vector3Dd> probes = buildProbeDirections();
    return probes;
}

static BOOLEAN containsApproxDistance(
    const ArrayList<double>& values,
    double value,
    double tolerance)
{
    for ( long i = 0; i < values.size(); ++i) {
        if (Cpp98Support::abs(values.get(i) - value) < tolerance) {
            return TRUE;
        }
    }
    return FALSE;
}

/// BORROW: `solidRef`: valid during the call; never deleted here.
static int countBoundaryCrossingsToInfinity(
    PolyhedralBoundedSolid* solidRef,
    const Vector3Dd& point,
    const Vector3Dd& direction,
    double maxT,
    double bigEps)
{
    Ray ray(point, direction);
    ArrayList<double> crossings;
    // Plane of the current face when the solid has no cached planes
    InfinitePlane facePlane(0, 0, 1, 0);

    for (long int i = 0; i < solidRef->getPolygonsList().size(); ++i) {
        if (!solidRef->queryRayReachesFace(
                point,
                direction.x(),
                direction.y(),
                direction.z(),
                maxT,
                ((int)(i)),
                bigEps)) {
            continue;
        }

        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        /// BORROW: plane of the solid or address of `facePlane`; never deleted here.
        InfinitePlane* planeRef = solidRef->cachedFacePlane((int)i, facePlane);
        if (faceRef == 0 || planeRef == 0) {
            continue;
        }

        RayHit planeHit;
        if (!planeRef->doIntersectionFirstHit(ray, &planeHit) || planeHit.getRay() == 0) {
            continue;
        }

        Ray hit = *(planeHit.getRay());
        hit = hit.withDirection(hit.getDirection().normalized());
        double t = hit.getT();
        if (t <= bigEps || t >= maxT) {
            continue;
        }

        Vector3Dd pi = hit.getOrigin().add(hit.getDirection().multiply(t));
        int classification = faceRef->testPointInside(pi, bigEps, planeRef);

        if (classification == Geometry::LIMIT) {
            return -(((int)(crossings.size())) + 1);
        }
        if (classification != Geometry::INSIDE) {
            continue;
        }
        if (!containsApproxDistance(crossings, t, bigEps)) {
            crossings.add(t);
        }
    }

    return ((int)(crossings.size()));
}

/// BORROW: `solidRef`: valid during the call; never deleted here.
static ArrayList<double> collectBoundaryCrossings(
    PolyhedralBoundedSolid* solidRef,
    const Vector3Dd& eye,
    const Vector3Dd& direction,
    double reach,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& context)
{
    Ray ray(eye, direction);
    double bigEps = context.bigEpsilon();
    ArrayList<double> crossings;
    // Plane of the current face when the solid has no cached planes
    InfinitePlane facePlane(0, 0, 1, 0);

    for (long int i = 0; i < solidRef->getPolygonsList().size(); ++i) {
        if (!solidRef->queryRayReachesFace(
                eye,
                direction.x(),
                direction.y(),
                direction.z(),
                reach,
                ((int)(i)),
                bigEps)) {
            continue;
        }

        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        /// BORROW: plane of the solid or address of `facePlane`; never deleted here.
        InfinitePlane* planeRef = solidRef->cachedFacePlane((int)i, facePlane);
        if (faceRef == 0 || planeRef == 0) {
            continue;
        }

        RayHit planeHit;
        if (!planeRef->doIntersectionFirstHit(ray, &planeHit) || planeHit.getRay() == 0) {
            continue;
        }

        Ray hit = *(planeHit.getRay());
        hit = hit.withDirection(hit.getDirection().normalized());
        double t = hit.getT();
        if (t <= bigEps || t >= reach) {
            continue;
        }

        Vector3Dd pi = hit.getOrigin().add(hit.getDirection().multiply(t));
        int classification = faceRef->testPointInside(pi, bigEps, planeRef);
        if (classification == Geometry::OUTSIDE) {
            continue;
        }
        if (!containsApproxDistance(crossings, t, bigEps)) {
            crossings.add(t);
        }
    }

    crossings.sort(_NaturalOrderComparator<double>());
    return crossings;
}


BOOLEAN PolyhedralBoundedSolidPredicates::isPointInside(
    PolyhedralBoundedSolid* solidRef,
    const Vector3Dd& point)
{
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        solidRef->queryToleranceContext();
    double bigEps = context.bigEpsilon();
    double maxT = context.modelScale() * 100.0 + 1.0;
    int lastCrossings = 0;

    const ArrayList<Vector3Dd>& probes = probeDirections();
    for ( long i = 0; i < probes.size(); ++i) {
        int crossings = countBoundaryCrossingsToInfinity(
            solidRef, point, probes.get(i), maxT, bigEps);
        if (crossings >= 0) {
            return (crossings & 1) == 1;
        }
        lastCrossings = -(crossings + 1);
    }

    return (lastCrossings & 1) == 1;
}

int PolyhedralBoundedSolidPredicates::classifyPoint(
    PolyhedralBoundedSolid* solidRef,
    const Vector3Dd& point,
    double distanceTolerance)
{
    double tolerance = Math::max(distanceTolerance,
        solidRef->queryToleranceContext().bigEpsilon());
    // Plane of the current face when the solid has no cached planes
    InfinitePlane facePlane(0, 0, 1, 0);

    for ( int i = 0; i < (int)solidRef->getPolygonsList().size(); i++ ) {
        if ( !solidRef->queryPointNearFace(point, i, tolerance) ) {
            continue;
        }
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        /// BORROW: plane of the solid or address of `facePlane`; never deleted here.
        InfinitePlane* planeRef = solidRef->cachedFacePlane(i, facePlane);
        if ( planeRef == NULL ) {
            continue;
        }
        BOOLEAN onBoundary = Cpp98Support::abs(planeRef->pointDistance(point)) <= tolerance &&
             faceRef->testPointInside(point, tolerance, planeRef) !=
                 Geometry::OUTSIDE;
        if ( onBoundary ) {
            return Geometry::LIMIT;
        }
    }
    return isPointInside(solidRef, point) ? Geometry::INSIDE : Geometry::OUTSIDE;
}

int PolyhedralBoundedSolidPredicates::quantitativeInvisibility(
    PolyhedralBoundedSolid* solidRef,
    const Vector3Dd& eye,
    const Vector3Dd& point)
{
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        solidRef->queryToleranceContext();
    double eps = context.epsilon();
    Vector3Dd direction = point.subtract(eye);
    double distance = direction.length();
    if (distance <= eps) {
        return 0;
    }

    direction = direction.multiply(1.0 / distance);
    double reach = distance - context.bigEpsilon();
    ArrayList<double> crossings =
        collectBoundaryCrossings(solidRef, eye, direction, reach, context);
    if (crossings.isEmpty()) {
        return 0;
    }

    int qi = 0;
    BOOLEAN previousInterior = FALSE;
    double previousBound = 0.0;
    for (long i = 0; i <= crossings.size(); ++i) {
        double upper = i < crossings.size() ? crossings.get(i) : reach;
        if (upper - previousBound > eps) {
            int state = classifyOnSegment(solidRef,
                eye.add(direction.multiply(previousBound)),
                eye.add(direction.multiply(upper)), context);
            BOOLEAN interior = state == INTERIOR;
            if (interior && !previousInterior) {
                qi++;
            }
            previousInterior = interior;
        }
        previousBound = upper;
    }

    return qi;
}

/**
Classifies the interval (from, to) of the line of sight, by its midpoint, as
strictly INTERIOR, strictly OUTSIDE, or ON_SURFACE (the line of sight runs
along a face there).

A midpoint far from every face is decided by the robust point-in-solid test.
One within the tolerance of faces is not, since that test drops the faces that
close to the point: a run that goes along the plane of a face and lies in it
from end to end is ON_SURFACE (a coplanar run must not be counted as
interior), and one that only gets near a single face, as a line of sight that
meets the face of the point at a grazing angle does next to the point, is on
the side of that face where the midpoint is.
*/
int PolyhedralBoundedSolidPredicates::classifyOnSegment(
    PolyhedralBoundedSolid* solidRef,
    const Vector3Dd& from,
    const Vector3Dd& to,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& context)
{
    double bigEps = context.bigEpsilon();
    // Plane of the current face when the solid has no cached planes
    InfinitePlane facePlane(0, 0, 1, 0);
    Vector3Dd point = from.add(to).multiply(0.5);
    Vector3Dd direction = to.subtract(from).normalized();
    int nearFaces = 0;
    double nearDistance = 0.0;

    for (long int i = 0; i < solidRef->getPolygonsList().size(); ++i) {
        if (!solidRef->queryPointNearFace(point, ((int)(i)), bigEps)) {
            continue;
        }

        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(i);
        /// BORROW: plane of the solid or address of `facePlane`; never deleted here.
        InfinitePlane* planeRef = solidRef->cachedFacePlane((int)i, facePlane);
        if (faceRef == 0 || planeRef == 0) {
            continue;
        }

        double distance = planeRef->pointDistance(point);
        BOOLEAN nearFace = Cpp98Support::abs(distance) < bigEps &&
            faceRef->testPointInside(point, bigEps, planeRef) != Geometry::OUTSIDE;
        BOOLEAN alongTheFace = nearFace &&
            Cpp98Support::abs(direction.dotProduct(planeRef->getNormal())) <
                context.coplanarDotTolerance() &&
            Cpp98Support::abs(planeRef->pointDistance(from)) < bigEps &&
            Cpp98Support::abs(planeRef->pointDistance(to)) < bigEps;

        if (alongTheFace) {
            return ON_SURFACE;
        }
        if (nearFace) {
            nearFaces++;
            nearDistance = distance;
        }
    }

    if (nearFaces == 1 && nearDistance != 0.0) {
        return nearDistance < 0.0 ? INTERIOR : OUTSIDE;
    }
    return isPointInside(solidRef, point) ? INTERIOR : OUTSIDE;
}

// Integral constants bound to references (i.e. by `?:`) need a
// definition out of the class in C++98

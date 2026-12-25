#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/PlanarFaceTable.h"

PlanarFaceFilter::~PlanarFaceFilter()
{
}

PlanarFaceTable::PlanarFaceTable() : values(), kinds(), runEnds()
{
}

int
PlanarFaceTable::addFace(const PlanarFace &face)
{
    const Vector3Dd normal = face.getNormal();
    values.add(normal.x());
    values.add(normal.y());
    values.add(normal.z());
    values.add(face.getPlaneConstant());
    const int numberOfVertices = face.getNumberOfVertices();
    for ( int i = 0; i < 4; i++ ) {
        double a = 0.0;
        double b = 0.0;
        if ( i < numberOfVertices ) {
            face.projectedPosition(i, &a, &b);
        }
        values.add(a);
        values.add(b);
    }
    kinds.add((numberOfVertices == 3 ? TRIANGLE_YZ : QUADRILATERAL_YZ) + face.getDominantAxis());
    runEnds.add(getNumberOfFaces());
    return getNumberOfFaces() - 1;
}

void
PlanarFaceTable::close()
{
    for ( int i = getNumberOfFaces() - 2; i >= 0; i-- ) {
        runEnds.set(i, kinds.get(i) == kinds.get(i + 1) ? runEnds.get(i + 1) : i + 1);
    }
}

inline BOOLEAN
PlanarFaceTable::faceHit(const int kind, const double *valueRef, const Vector3Dd &origin, const Vector3Dd &direction,
    const BOOLEAN acceptFront, const BOOLEAN acceptBack, const double minimumDistance, const double maximumDistance,
    PlanarFace::RayHit *hitRef)
{
    const double normalDotDirection = valueRef[0] * direction.x() + valueRef[1] * direction.y() + valueRef[2] * direction.z();
    const BOOLEAN back = normalDotDirection > PlanarFaceParametrization::EPSILON;
    const BOOLEAN front = normalDotDirection < -PlanarFaceParametrization::EPSILON;
    if ( !((back && acceptBack) || (front && acceptFront)) ) {
        return FALSE;
    }
    const double distance =
        -(valueRef[0] * origin.x() + valueRef[1] * origin.y() + valueRef[2] * origin.z() + valueRef[3]) / normalDotDirection;
    if ( distance > maximumDistance || distance < minimumDistance ) {
        return FALSE;
    }
    const double x = origin.x() + distance * direction.x();
    const double y = origin.y() + distance * direction.y();
    const double z = origin.z() + distance * direction.z();
    const BOOLEAN isTriangle = kind < QUADRILATERAL_YZ;
    const int axis = isTriangle ? kind : kind - QUADRILATERAL_YZ;
    const double a = axis == 0 ? y : x;
    const double b = axis == 2 ? y : z;
    Vector2Dd uv;
    if ( !(isTriangle ? PlanarFaceParametrization::triangle(a, b, valueRef + PLANE_VALUES, &uv)
                      : PlanarFaceParametrization::quadrilateral(a, b, valueRef + PLANE_VALUES, &uv)) ) {
        return FALSE;
    }
    hitRef->setSide(back ? PlanarFace::Side::BACK : PlanarFace::Side::FRONT);
    hitRef->setDistance(distance);
    hitRef->setPoint(x, y, z);
    hitRef->setParameters(uv.x(), uv.y());
    return TRUE;
}

int
PlanarFaceTable::runHit(const int kind, const int first, const int end, const Vector3Dd &origin, const Vector3Dd &direction,
    const BOOLEAN acceptFront, const BOOLEAN acceptBack, const double minimumDistance, double &inOutBestDistance,
    const BOOLEAN anyHit, const PlanarFaceFilter &filter, PlanarFace::RayHit *hitRef) const
{
    int found = -1;
    /// BORROW: `get`; valid in this function; never deleted here.
    const double *valueRef = &values.get((long int)STRIDE * first);
    for ( int i = first; i < end; i++, valueRef += STRIDE ) {
        PlanarFace::RayHit candidate;
        if ( faceHit(kind, valueRef, origin, direction, acceptFront, acceptBack, minimumDistance, inOutBestDistance,
                 &candidate) && filter.accepts(i) ) {
            found = i;
            *hitRef = candidate;
            inOutBestDistance = candidate.getDistance();
            if ( anyHit ) {
                break;
            }
        }
    }
    return found;
}

int
PlanarFaceTable::rangeHit(const int first, const int count, const Vector3Dd &origin, const Vector3Dd &direction,
    const BOOLEAN acceptFront, const BOOLEAN acceptBack, const double minimumDistance, double &inOutBestDistance,
    const BOOLEAN anyHit, const PlanarFaceFilter &filter, PlanarFace::RayHit *hitRef) const
{
    int found = -1;
    const int end = first + count;
    for ( int i = first; i < end && !(anyHit && found >= 0); ) {
        const int runEnd = runEnds.get(i) < end ? runEnds.get(i) : end;
        const int face = runHit(kinds.get(i), i, runEnd, origin, direction, acceptFront, acceptBack,
            minimumDistance, inOutBestDistance, anyHit, filter, hitRef);
        found = face >= 0 ? face : found;
        i = runEnd;
    }
    return found;
}

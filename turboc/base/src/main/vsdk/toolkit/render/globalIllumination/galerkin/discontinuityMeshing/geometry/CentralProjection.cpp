#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/CentralProjection.h"

void
CentralProjection::clipByPlane(
    const ArrayList<Vector3Dd> &polygon,
    const Vector3Dd &normal,
    double constant,
    double minimumDistance,
    ArrayList<Vector3Dd> *clippedRef)
{
    clippedRef->clear();
    const long n = polygon.size();
    for ( long i = 0; i < n; i++ ) {
        const Vector3Dd &s = polygon.get(i);
        const Vector3Dd &t = polygon.get((i + 1) % n);
        const double fs = normal.dotProduct(s) + constant - minimumDistance;
        const double ft = normal.dotProduct(t) + constant - minimumDistance;
        if ( fs >= 0.0 ) {
            clippedRef->add(s);
        }
        if ( (fs >= 0.0) != (ft >= 0.0) ) {
            const double u = fs / (fs - ft);
            clippedRef->add(s.add(t.subtract(s).multiply(u)));
        }
    }
}

Vector3Dd
CentralProjection::project(
    const Vector3Dd &center,
    const Vector3Dd &point,
    const Vector3Dd &normal,
    double constant)
{
    const double dc = normal.dotProduct(center) + constant;
    const double dp = normal.dotProduct(point) + constant;
    const double t = dc / (dc - dp);
    return center.add(point.subtract(center).multiply(t));
}

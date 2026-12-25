#include "java/lang/Math.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/PointFormFactor.h"

double
PointFormFactor::toTriangle(
    const Vector3Dd &point,
    const Vector3Dd &normal,
    const Vector3Dd verticesRef[3],
    const Vector3Dd &sourceNormal)
{
    // The point must be in front of the source
    if ( sourceNormal.dotProduct(point.subtract(verticesRef[0])) <= 0.0 ) {
        return 0.0;
    }
    // Clip the triangle to the half space in front of the point's tangent plane
    Vector3Dd clipped[MAXIMUM_VERTICES];
    int n = 0;
    int i;
    for ( i = 0; i < 3; i++ ) {
        const Vector3Dd &s = verticesRef[i];
        const Vector3Dd &t = verticesRef[(i + 1) % 3];
        const double fs = normal.dotProduct(s.subtract(point));
        const double ft = normal.dotProduct(t.subtract(point));
        if ( fs >= 0.0 ) {
            clipped[n++] = s;
        }
        if ( (fs >= 0.0) != (ft >= 0.0) ) {
            clipped[n++] = s.add(t.subtract(s).multiply(fs / (fs - ft)));
        }
    }
    if ( n < 3 ) {
        return 0.0;
    }
    double sum = 0.0;
    for ( i = 0; i < n; i++ ) {
        const Vector3Dd a = clipped[i].subtract(point);
        const Vector3Dd b = clipped[(i + 1) % n].subtract(point);
        const double la = a.length();
        const double lb = b.length();
        if ( la <= 0.0 || lb <= 0.0 ) {
            continue;
        }
        const Vector3Dd cross = a.crossProduct(b);
        const double crossLength = cross.length();
        if ( crossLength <= 0.0 ) {
            continue;
        }
        double cosine = a.dotProduct(b) / (la * lb);
        cosine = cosine > 1.0 ? 1.0 : (cosine < -1.0 ? -1.0 : cosine);
        sum += Math::acos(cosine) * normal.dotProduct(cross) / crossLength;
    }
    const double formFactor = Math::abs(sum) / (2.0 * M_PI);
    return formFactor > 1.0 ? 1.0 : formFactor;
}

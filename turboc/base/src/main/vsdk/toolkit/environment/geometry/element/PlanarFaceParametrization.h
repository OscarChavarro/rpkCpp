#ifndef __PLANAR_FACE_PARAMETRIZATION__
#define __PLANAR_FACE_PARAMETRIZATION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

/**
Point in face tests of a `PlanarFace`, on coordinates already projected along
the dominant axis of the face: the one copy of that arithmetic, shared by
`PlanarFace` and by the flat tables of faces that the ray queries read
(`PlanarFaceTable`). It is inline because it runs in their innermost loop;
every program of the family is compiled without fast-math and without floating
point contraction, so each copy gives the same bits.
*/
class PlanarFaceParametrization {
  private:
    static double determinant(const Vector2Dd &a, const Vector2Dd &b) { return a.x() * b.y() - a.y() * b.x(); }

    static double clipToUnitInterval(const double x)
    {
        if ( x < EPSILON ) {
            return EPSILON;
        }
        return x > (1.0 - EPSILON) ? 1.0 - EPSILON : x;
    }

  public:
    static const double EPSILON;

    /// BORROW: `verticesRef`, `uvRef`: valid during the call; never deleted here.
    static BOOLEAN triangle(double pointA, double pointB, const double *verticesRef, Vector2Dd *uvRef);
    /// BORROW: `verticesRef`, `uvRef`: valid during the call; never deleted here.
    static BOOLEAN quadrilateral(double pointA, double pointB, const double *verticesRef, Vector2Dd *uvRef);
};

/**
Barycentric (u, v) of a point in the triangle. Didier Badouel, Graphics
Gems I, p390
@param verticesRef the two projected coordinates of each vertex
*/
inline BOOLEAN
PlanarFaceParametrization::triangle(const double pointA, const double pointB, const double *verticesRef, Vector2Dd *uvRef)
{
    const double u0 = verticesRef[0];
    const double v0 = verticesRef[1];
    const double a1 = verticesRef[2];
    const double b1 = verticesRef[3];
    const double a2 = verticesRef[4];
    const double b2 = verticesRef[5];
    const Vector2Dd p0(pointA - u0, pointB - v0);
    const Vector2Dd p1(a1 - u0, b1 - v0);
    const Vector2Dd p2(a2 - u0, b2 - v0);

    double alpha;
    double beta;
    if ( p1.x() < -EPSILON || p1.x() > EPSILON ) {
        beta = (p0.y() * p1.x() - p0.x() * p1.y()) / (p2.y() * p1.x() - p2.x() * p1.y());
        if ( beta >= 0.0 && beta <= 1.0 ) {
            alpha = (p0.x() - beta * p2.x()) / p1.x();
        } else {
            return FALSE;
        }
    } else {
        beta = p0.x() / p2.x();
        if ( beta >= 0.0 && beta <= 1.0 ) {
            alpha = (p0.y() - beta * p2.y()) / p1.y();
        } else {
            return FALSE;
        }
    }
    uvRef->setX(alpha);
    uvRef->setY(beta);
    return !(alpha < 0.0 || (alpha + beta) > 1.0);
}

/**
Bi-linear (u, v) of a point in the quadrilateral. Christophe Schlick and
Gilles Subrenat, "Ray Intersection of Tessellated Surfaces: Quadrangles versus
Triangles", Graphics Gems V, pages 232-241
@param verticesRef the two projected coordinates of each vertex
*/
inline BOOLEAN
PlanarFaceParametrization::quadrilateral(const double pointA, const double pointB, const double *verticesRef, Vector2Dd *uvRef)
{
    const Vector2Dd A(verticesRef[0], verticesRef[1]);
    const Vector2Dd B(verticesRef[2], verticesRef[3]);
    const Vector2Dd C(verticesRef[4], verticesRef[5]);
    const Vector2Dd D(verticesRef[6], verticesRef[7]);
    const Vector2Dd M(pointA, pointB);

    const Vector2Dd AB(B.x() - A.x(), B.y() - A.y());
    const Vector2Dd BC(C.x() - B.x(), C.y() - B.y());
    const Vector2Dd CD(D.x() - C.x(), D.y() - C.y());
    const Vector2Dd AD(D.x() - A.x(), D.y() - A.y());
    Vector2Dd AE(CD.x() + AB.x(), CD.y() + AB.y());
    AE = Vector2Dd(-AE.x(), -AE.y());
    const Vector2Dd AM(M.x() - A.x(), M.y() - A.y());

    double u = -1.0;
    double v = -1.0;
    BOOLEAN isInside = FALSE;
    double a;
    double b;
    double c;

    if ( Math::abs(determinant(AB, CD)) < EPSILON ) {
        // AB parallel to CD
        const Vector2Dd vector(AB.x() - CD.x(), AB.y() - CD.y());
        v = determinant(AM, vector) / determinant(AD, vector);
        if ( (v >= 0.0) && (v <= 1.0) ) {
            b = determinant(AB, AD) - determinant(AM, AE);
            c = determinant(AM, AD);
            u = Math::abs(b) < EPSILON ? -1 : c / b;
            isInside = ((u >= 0.0) && (u <= 1.0));
        }
    } else if ( Math::abs(determinant(BC, AD)) < EPSILON ) {
        // AD parallel to BC
        const Vector2Dd vector(AD.x() + BC.x(), AD.y() + BC.y());
        u = determinant(AM, vector) / determinant(AB, vector);
        if ( (u >= 0.0) && (u <= 1.0) ) {
            b = determinant(AD, AB) - determinant(AM, AE);
            c = determinant(AM, AB);
            v = Math::abs(b) < EPSILON ? -1 : c / b;
            isInside = ((v >= 0.0) && (v <= 1.0));
        }
    } else {
        // General case
        a = determinant(AB, AE);
        c = -determinant(AM, AD);
        b = determinant(AB, AD) - determinant(AM, AE);
        a = -0.5 / a;
        b *= a;
        c *= (a + a);
        double sqrtDelta = b * b + c;
        if ( sqrtDelta >= 0.0 ) {
            sqrtDelta = Math::sqrt(sqrtDelta);
            u = b - sqrtDelta;
            if ( (u < 0.0) || (u > 1.0) ) {
                // To choose u between 0 and 1
                u = b + sqrtDelta;
            }
            if ( (u >= 0.0) && (u <= 1.0) ) {
                v = AD.x() + u * AE.x();
                if ( Math::abs(v) < EPSILON ) {
                    v = (AM.y() - u * AB.y()) / (AD.y() + u * AE.y());
                } else {
                    v = (AM.x() - u * AB.x()) / v;
                }
                isInside = ((v >= 0.0) && (v <= 1.0));
            }
        } else {
            u = v = -1.0;
        }
    }

    uvRef->setX(clipToUnitInterval(u));
    uvRef->setY(clipToUnitInterval(v));
    return isInside;
}

#endif

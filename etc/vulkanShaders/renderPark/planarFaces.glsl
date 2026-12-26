#ifndef RPK_PLANAR_FACES_GLSL
#define RPK_PLANAR_FACES_GLSL

#include "renderPark/sceneTables.glsl"

// The ray test of one face: a copy of VITRAL's PlanarFaceTable::faceHit and
// PlanarFaceParametrization, with the same operations in the same order.
// `precise` forbids the fused multiply-adds that the CPU does not do (it is
// built with -ffp-contract=off).

const real FACE_EPSILON = real(1.0e-6LF);

const int FACE_SIDE_FRONT = 0;
const int FACE_SIDE_BACK = 1;

struct FaceHit {
    int face;     // Position in the face table, or -1
    int side;     // FACE_SIDE_FRONT or FACE_SIDE_BACK
    real t;
    rvec3 point;
    real u;       // Parameters of the face: those of PlanarFace::parameters
    real v;
};

real faceDeterminant(rvec2 a, rvec2 b)
{
    precise real value = a.x * b.y - a.y * b.x;
    return value;
}

real faceClipToUnitInterval(real x)
{
    if ( x < FACE_EPSILON ) {
        return FACE_EPSILON;
    }
    return x > (real(1.0) - FACE_EPSILON) ? real(1.0) - FACE_EPSILON : x;
}

// Barycentric (u, v) of a point in the triangle. Didier Badouel, Graphics
// Gems I, p390. `vertex` is the first projected vertex coordinate in numbers[]
bool faceTriangleParameters(real pointA, real pointB, int vertex, out real u, out real v)
{
    u = real(-1.0);
    v = real(-1.0);
    real u0 = numbers[vertex];
    real v0 = numbers[vertex + 1];
    precise rvec2 p0 = rvec2(pointA - u0, pointB - v0);
    precise rvec2 p1 = rvec2(numbers[vertex + 2] - u0, numbers[vertex + 3] - v0);
    precise rvec2 p2 = rvec2(numbers[vertex + 4] - u0, numbers[vertex + 5] - v0);
    precise real alpha;
    precise real beta;
    if ( p1.x < -FACE_EPSILON || p1.x > FACE_EPSILON ) {
        beta = (p0.y * p1.x - p0.x * p1.y) / (p2.y * p1.x - p2.x * p1.y);
        if ( beta >= real(0.0) && beta <= real(1.0) ) {
            alpha = (p0.x - beta * p2.x) / p1.x;
        } else {
            return false;
        }
    } else {
        beta = p0.x / p2.x;
        if ( beta >= real(0.0) && beta <= real(1.0) ) {
            alpha = (p0.y - beta * p2.y) / p1.y;
        } else {
            return false;
        }
    }
    u = alpha;
    v = beta;
    precise real sum = alpha + beta;
    return !(alpha < real(0.0) || sum > real(1.0));
}

// Bi-linear (u, v) of a point in the quadrilateral. Christophe Schlick and
// Gilles Subrenat, "Ray Intersection of Tessellated Surfaces: Quadrangles
// versus Triangles", Graphics Gems V, pages 232-241
bool faceQuadrilateralParameters(real pointA, real pointB, int vertex, out real outU, out real outV)
{
    rvec2 A = rvec2(numbers[vertex], numbers[vertex + 1]);
    rvec2 B = rvec2(numbers[vertex + 2], numbers[vertex + 3]);
    rvec2 C = rvec2(numbers[vertex + 4], numbers[vertex + 5]);
    rvec2 D = rvec2(numbers[vertex + 6], numbers[vertex + 7]);
    rvec2 M = rvec2(pointA, pointB);

    precise rvec2 AB = B - A;
    precise rvec2 BC = C - B;
    precise rvec2 CD = D - C;
    precise rvec2 AD = D - A;
    precise rvec2 AE = -(CD + AB);
    precise rvec2 AM = M - A;

    precise real u = real(-1.0);
    precise real v = real(-1.0);
    bool isInside = false;
    precise real a;
    precise real b;
    precise real c;

    if ( abs(faceDeterminant(AB, CD)) < FACE_EPSILON ) {
        // AB parallel to CD
        precise rvec2 vector = AB - CD;
        v = faceDeterminant(AM, vector) / faceDeterminant(AD, vector);
        if ( (v >= real(0.0)) && (v <= real(1.0)) ) {
            b = faceDeterminant(AB, AD) - faceDeterminant(AM, AE);
            c = faceDeterminant(AM, AD);
            u = abs(b) < FACE_EPSILON ? real(-1.0) : c / b;
            isInside = ((u >= real(0.0)) && (u <= real(1.0)));
        }
    } else if ( abs(faceDeterminant(BC, AD)) < FACE_EPSILON ) {
        // AD parallel to BC
        precise rvec2 vector = AD + BC;
        u = faceDeterminant(AM, vector) / faceDeterminant(AB, vector);
        if ( (u >= real(0.0)) && (u <= real(1.0)) ) {
            b = faceDeterminant(AD, AB) - faceDeterminant(AM, AE);
            c = faceDeterminant(AM, AB);
            v = abs(b) < FACE_EPSILON ? real(-1.0) : c / b;
            isInside = ((v >= real(0.0)) && (v <= real(1.0)));
        }
    } else {
        // General case
        a = faceDeterminant(AB, AE);
        c = -faceDeterminant(AM, AD);
        b = faceDeterminant(AB, AD) - faceDeterminant(AM, AE);
        a = real(-0.5) / a;
        b *= a;
        c *= (a + a);
        precise real sqrtDelta = b * b + c;
        if ( sqrtDelta >= real(0.0) ) {
            sqrtDelta = sqrt(sqrtDelta);
            u = b - sqrtDelta;
            if ( (u < real(0.0)) || (u > real(1.0)) ) {
                // To choose u between 0 and 1
                u = b + sqrtDelta;
            }
            if ( (u >= real(0.0)) && (u <= real(1.0)) ) {
                v = AD.x + u * AE.x;
                if ( abs(v) < FACE_EPSILON ) {
                    v = (AM.y - u * AB.y) / (AD.y + u * AE.y);
                } else {
                    v = (AM.x - u * AB.x) / v;
                }
                isInside = ((v >= real(0.0)) && (v <= real(1.0)));
            }
        } else {
            u = real(-1.0);
            v = real(-1.0);
        }
    }
    outU = faceClipToUnitInterval(u);
    outV = faceClipToUnitInterval(v);
    return isInside;
}

// The number of vertices of a face
int faceVertexCount(int face)
{
    return integers[face] < FACE_QUADRILATERAL_YZ ? 3 : 4;
}

// PlanarFace::parameters: the parameters of a point of the plane of a face,
// false when it lies outside the face
bool faceParameters(int face, rvec3 point, out real u, out real v)
{
    int kind = integers[face];
    bool isTriangle = kind < FACE_QUADRILATERAL_YZ;
    int axis = isTriangle ? kind - FACE_TRIANGLE_YZ : kind - FACE_QUADRILATERAL_YZ;
    real a = axis == 0 ? point.y : point.x;
    real b = axis == 2 ? point.y : point.z;
    int vertex = FACE_NUMBERS + FACE_STRIDE * face + FACE_PLANE_VALUES;
    return isTriangle ? faceTriangleParameters(a, b, vertex, u, v) : faceQuadrilateralParameters(a, b, vertex, u, v);
}

// PlanarFaceTable::faceHit: whether the ray hits the face on an accepted side
// with tMin <= t <= tMax; `hit` changes only when it does
bool faceHit(int face, rvec3 o, rvec3 d, bool acceptFront, bool acceptBack, real tMin, real tMax,
    inout FaceHit hit)
{
    int base = FACE_NUMBERS + FACE_STRIDE * face;
    precise real normalDotDirection = numbers[base] * d.x + numbers[base + 1] * d.y + numbers[base + 2] * d.z;
    bool back = normalDotDirection > FACE_EPSILON;
    bool front = normalDotDirection < -FACE_EPSILON;
    if ( !((back && acceptBack) || (front && acceptFront)) ) {
        return false;
    }
    precise real distance =
        -(numbers[base] * o.x + numbers[base + 1] * o.y + numbers[base + 2] * o.z + numbers[base + 3]) /
        normalDotDirection;
    if ( distance > tMax || distance < tMin ) {
        return false;
    }
    precise real x = o.x + distance * d.x;
    precise real y = o.y + distance * d.y;
    precise real z = o.z + distance * d.z;
    real u;
    real v;
    if ( !faceParameters(face, rvec3(x, y, z), u, v) ) {
        return false;
    }
    hit.face = face;
    hit.side = back ? FACE_SIDE_BACK : FACE_SIDE_FRONT;
    hit.t = distance;
    hit.point = rvec3(x, y, z);
    hit.u = u;
    hit.v = v;
    return true;
}

#endif

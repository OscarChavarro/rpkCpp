#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"

const double PlanarFace::EPSILON = 1e-6;
const double PlanarFace::TOLERANCE = 1e-5;

// C++ port note: file scope statics instead of an unnamed namespace. The
// legacy Makefiles compile without fast-math; gcc 2.7.2 and 4.1 have no
// -ffp-contract, and their targets have no fused multiply-add

// Double precision helpers, written out so that the operation order is the
// one documented by PlanarFace and does not depend on Vector3Dd's methods

static inline Vector3Dd
difference(const Vector3Dd &a, const Vector3Dd &b) {
    return Vector3Dd(a.x() - b.x(), a.y() - b.y(), a.z() - b.z());
}

static inline Vector3Dd
cross(const Vector3Dd &a, const Vector3Dd &b) {
    return Vector3Dd(
        a.y() * b.z() - a.z() * b.y(),
        a.z() * b.x() - a.x() * b.z(),
        a.x() * b.y() - a.y() * b.x());
}

static inline double
dot(const Vector3Dd &a, const Vector3Dd &b) {
    return a.x() * b.x() + a.y() * b.y() + a.z() * b.z();
}

static inline double
norm(const Vector3Dd &a) {
    return Math::sqrt(a.x() * a.x() + a.y() * a.y() + a.z() * a.z());
}

// (1 / s) v, or v when s is within epsilon of zero
static inline Vector3Dd
inverseScaled(const double s, const Vector3Dd &v, const double epsilon) {
    const double factor = s < -epsilon || s > epsilon ? 1.0 / s : 1.0;
    return Vector3Dd(factor * v.x(), factor * v.y(), factor * v.z());
}

static inline double
positionTolerance(const Vector3Dd &p, const double epsilon) {
    return epsilon * (Math::abs(p.x()) + Math::abs(p.y()) + Math::abs(p.z()));
}

static inline double
determinant(const Vector2Dd &a, const Vector2Dd &b) {
    return a.x * b.y - a.y * b.x;
}

static inline Vector3Dd
pointInTriangle(const Vector3Dd &v0, const Vector3Dd &v1, const Vector3Dd &v2, const double u, const double v) {
    return Vector3Dd(
        v0.x() + u * (v1.x() - v0.x()) + v * (v2.x() - v0.x()),
        v0.y() + u * (v1.y() - v0.y()) + v * (v2.y() - v0.y()),
        v0.z() + u * (v1.z() - v0.z()) + v * (v2.z() - v0.z()));
}

static inline Vector3Dd
pointInQuadrilateral(
    const Vector3Dd &v0,
    const Vector3Dd &v1,
    const Vector3Dd &v2,
    const Vector3Dd &v3,
    const double u,
    const double v)
{
    const double c = u * v;
    const double b = u - c;
    const double d = v - c;
    return Vector3Dd(
        v0.x() + b * (v1.x() - v0.x()) + c * (v2.x() - v0.x()) + d * (v3.x() - v0.x()),
        v0.y() + b * (v1.y() - v0.y()) + c * (v2.y() - v0.y()) + d * (v3.y() - v0.y()),
        v0.z() + b * (v1.z() - v0.z()) + c * (v2.z() - v0.z()) + d * (v3.z() - v0.z()));
}

// C++ port note: the arrays are zeroed in the bodies (no value initialized
// arrays in Turbo C++ 3.0), and the second constructor repeats the
// initialization of the first one (no delegating constructors)
PlanarFace::PlanarFace():
    normalX(0.0),
    normalY(0.0),
    normalZ(0.0),
    midPointX(0.0),
    midPointY(0.0),
    midPointZ(0.0),
    planeConstant(0.0),
    tolerance(0.0),
    area(0.0),
    jacobianA(0.0),
    jacobianB(0.0),
    jacobianC(0.0),
    numberOfVertices(0),
    dominantAxis(0),
    jacobianPresent(FALSE),
    status(BuildStatus::UNSUPPORTED_VERTEX_COUNT)
{
    int i;
    for ( i = 0; i < MAXIMUM_VERTICES; i++ ) {
        positionX[i] = 0.0;
        positionY[i] = 0.0;
        positionZ[i] = 0.0;
    }
}

/**
Builds the face of the given three or four positions, in order. The face is
invalid (see getStatus) for any other vertex count or when the polygon is
degenerate (its normal cannot be computed)
*/
PlanarFace::PlanarFace(const int inNumberOfVertices, const Vector3Dd *inPositions):
    normalX(0.0),
    normalY(0.0),
    normalZ(0.0),
    midPointX(0.0),
    midPointY(0.0),
    midPointZ(0.0),
    planeConstant(0.0),
    tolerance(0.0),
    area(0.0),
    jacobianA(0.0),
    jacobianB(0.0),
    jacobianC(0.0),
    numberOfVertices(0),
    dominantAxis(0),
    jacobianPresent(FALSE),
    status(BuildStatus::UNSUPPORTED_VERTEX_COUNT)
{
    int i;
    for ( i = 0; i < MAXIMUM_VERTICES; i++ ) {
        positionX[i] = 0.0;
        positionY[i] = 0.0;
        positionZ[i] = 0.0;
    }

    if ( inNumberOfVertices != 3 && inNumberOfVertices != 4 ) {
        status = BuildStatus::UNSUPPORTED_VERTEX_COUNT;
        return;
    }
    numberOfVertices = inNumberOfVertices;
    for ( i = 0; i < numberOfVertices; i++ ) {
        positionX[i] = inPositions[i].x();
        positionY[i] = inPositions[i].y();
        positionZ[i] = inPositions[i].z();
    }

    if ( !computeNormal() ) {
        status = BuildStatus::DEGENERATE_NORMAL;
        return;
    }
    computeAreaAndJacobian();
    computeMidPoint();
    planeConstant = -dot(getNormal(), getMidPoint());
    tolerance = computeTolerance();
    dominantAxis = dominantCoordinate(getNormal());
    status = BuildStatus::VALID;
}

/**
Newell's method; false for a degenerate polygon
*/
BOOLEAN
PlanarFace::computeNormal() {
    double nx = 0.0;
    double ny = 0.0;
    double nz = 0.0;
    const int last = numberOfVertices - 1;
    double currentX = positionX[last] - positionX[0];
    double currentY = positionY[last] - positionY[0];
    double currentZ = positionZ[last] - positionZ[0];
    for ( int i = 0; i < numberOfVertices; i++ ) {
        const double previousX = currentX;
        const double previousY = currentY;
        const double previousZ = currentZ;
        currentX = positionX[i] - positionX[0];
        currentY = positionY[i] - positionY[0];
        currentZ = positionZ[i] - positionZ[0];
        nx += (previousY - currentY) * (previousZ + currentZ);
        ny += (previousZ - currentZ) * (previousX + currentX);
        nz += (previousX - currentX) * (previousY + currentY);
    }

    const Vector3Dd sum(nx, ny, nz);
    const double localNorm = norm(sum);
    if ( localNorm < EPSILON ) {
        return FALSE;
    }
    const Vector3Dd unit = inverseScaled(localNorm, sum, EPSILON);
    normalX = unit.x();
    normalY = unit.y();
    normalZ = unit.z();
    return TRUE;
}

/**
Area and Jacobian J(u, v) = A + B.u + C.v of the mapping from the unit square
(quadrilaterals) or the standard triangle (0, 0), (1, 0), (0, 1). The area of a
quadrilateral is A + (B + C) / 2; B = C = 0 for parallelograms, and the
coefficients are only kept when they are not negligible. Requires the normal
*/
void
PlanarFace::computeAreaAndJacobian() {
    jacobianPresent = FALSE;
    if ( numberOfVertices == 3 ) {
        const Vector3Dd d1 = difference(getPosition(1), getPosition(0));
        const Vector3Dd d2 = difference(getPosition(2), getPosition(1));
        area = 0.5 * norm(cross(d1, d2));
        return;
    }

    const Vector3Dd normal = getNormal();
    const Vector3Dd d1 = difference(getPosition(1), getPosition(0));
    const Vector3Dd d2 = difference(getPosition(2), getPosition(1));
    const Vector3Dd d3 = difference(getPosition(2), getPosition(3));
    const Vector3Dd d4 = difference(getPosition(3), getPosition(0));
    const double a = dot(cross(d1, d4), normal);
    double b = dot(cross(d1, d3), normal);
    double c = dot(cross(d2, d4), normal);

    area = a + 0.5 * (b + c);
    if ( area < 0.0 ) {
        // Normal direction and vertex order are not consistent
        b = -b;
        c = -c;
        area = -area;
    }

    if ( !(Math::abs(b) / area < EPSILON && Math::abs(c) / area < EPSILON) ) {
        jacobianPresent = TRUE;
        jacobianA = a;
        jacobianB = b;
        jacobianC = c;
    }
}

void
PlanarFace::computeMidPoint() {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    for ( int i = 0; i < numberOfVertices; i++ ) {
        x = x + positionX[i];
        y = y + positionY[i];
        z = z + positionZ[i];
    }
    const Vector3Dd mid = inverseScaled(((double)(numberOfVertices)), Vector3Dd(x, y, z), EPSILON);
    midPointX = mid.x();
    midPointY = mid.y();
    midPointZ = mid.z();
}

/**
A "width" of the plane, for coplanarity tests: the largest distance of a
vertex to the plane plus the vertex's position tolerance
*/
double
PlanarFace::computeTolerance() const {
    const Vector3Dd normal = getNormal();
    double localTolerance = 0.0;
    for ( int i = 0; i < numberOfVertices; i++ ) {
        const Vector3Dd p = getPosition(i);
        const double e = Math::abs(dot(normal, p) + planeConstant) + positionTolerance(p, EPSILON);
        if ( e > localTolerance ) {
            localTolerance = e;
        }
    }
    return localTolerance;
}

/**
Index of the largest absolute component; ties go to x, then y. Used to turn
point in polygon tests into 2D problems
*/
int
PlanarFace::dominantCoordinate(const Vector3Dd &vector) {
    const double ax = Math::abs(vector.x());
    const double ay = Math::abs(vector.y());
    const double az = Math::abs(vector.z());
    double indexValue = Math::max(ay, az);
    indexValue = Math::max(ax, ((double)(indexValue)));

    if ( indexValue == ax ) {
        return 0;
    }
    return indexValue == ay ? 1 : 2;
}

double
PlanarFace::clipToUnitInterval(const double x) {
    if ( x < EPSILON ) {
        return EPSILON;
    }
    return x > (1.0 - EPSILON) ? 1.0 - EPSILON : x;
}

/**
Looks for the solution of A.u^2 + B.u + C = 0 in [0, 1]; there must be exactly
one. Returns false when there is no real solution, or both or none are in the
interval (numerical inaccuracy); a best guess is returned then
*/
BOOLEAN
PlanarFace::solveQuadraticUnitInterval(double A, const double B, const double C, double *x) {
    double D = B * B - 4.0 * A * C;
    double x1;
    double x2;

    if ( A < TOLERANCE && A > -TOLERANCE ) {
        // Degenerate case, solve B*x + C = 0
        x1 = -1.0;
        x2 = -C / B;
    } else {
        if ( D < -TOLERANCE * TOLERANCE ) {
            *x = -B / (2. * A);
            // C++ port note: String::format of the cpp port, through
            // snprintf (the same formatting)
            char message[256];
            snprintf(message, sizeof(message), "Bi-linear->Uniform mapping has negative discriminant D = %g.\nTaking 0 as discriminant and %g as solution.", D, *x);
            Logger::reportMessage("Patch", Logger::ERROR, "", String(message));
            return FALSE;
        }

        D = D > TOLERANCE * TOLERANCE ? Math::sqrt(D) : 0.0;
        A = 1.0 / (2.0 * A);
        x1 = (-B + D) * A;
        x2 = (-B - D) * A;

        if ( x1 > -TOLERANCE && x1 < 1.0 + TOLERANCE ) {
            *x = x1;
            // Both in the interval: ambiguous, x1 taken
            return !(x2 > -TOLERANCE && x2 < 1.0 + TOLERANCE);
        }
    }

    if ( x2 > -TOLERANCE && x2 < 1.0 + TOLERANCE ) {
        *x = x2;
        return TRUE;
    }

    // May happen due to numerical errors: choose the root closest to [0, 1]
    double d;
    if ( x1 > 1.0 ) {
        d = x1 - 1.0;
    } else {
        d = -x1;
    }
    *x = x1;
    if ( x2 > 1.0 ) {
        if ( x2 - 1.0 < d ) {
            *x = x2;
        }
    } else {
        if ( 0.0 - x2 < d ) {
            *x = x2;
        }
    }

    if ( *x < 0.0 ) {
        *x = 0.0;
    }
    if ( *x > 1.0 ) {
        *x = 1.0;
    }
    return FALSE;
}

/**
Position i projected along the dominant axis
*/
inline void
PlanarFace::projectedPosition(const int i, double *a, double *b) const {
    switch ( dominantAxis ) {
        case 0:
            *a = positionY[i];
            *b = positionZ[i];
            break;
        case 1:
            *a = positionX[i];
            *b = positionZ[i];
            break;
        default:
            *a = positionX[i];
            *b = positionY[i];
            break;
    }
}

/**
Barycentric (u, v) of a point in the triangle. Didier Badouel, Graphics
Gems I, p390
*/
BOOLEAN
PlanarFace::triangleParameters(const Vector3Dd &point, Vector2Dd *uv) const {
    double u0;
    double v0;
    double pointA;
    double pointB;
    switch ( dominantAxis ) {
        case 0:
            pointA = point.y();
            pointB = point.z();
            break;
        case 1:
            pointA = point.x();
            pointB = point.z();
            break;
        default:
            pointA = point.x();
            pointB = point.y();
            break;
    }
    projectedPosition(0, &u0, &v0);
    double a1;
    double b1;
    double a2;
    double b2;
    projectedPosition(1, &a1, &b1);
    projectedPosition(2, &a2, &b2);
    const Vector2Dd p0(pointA - u0, pointB - v0);
    const Vector2Dd p1(a1 - u0, b1 - v0);
    const Vector2Dd p2(a2 - u0, b2 - v0);

    double alpha;
    double beta;
    if ( p1.x < -EPSILON || p1.x > EPSILON ) {
        beta = (p0.y * p1.x - p0.x * p1.y) / (p2.y * p1.x - p2.x * p1.y);
        if ( beta >= 0.0 && beta <= 1.0 ) {
            alpha = (p0.x - beta * p2.x) / p1.x;
        } else {
            return FALSE;
        }
    } else {
        beta = p0.x / p2.x;
        if ( beta >= 0.0 && beta <= 1.0 ) {
            alpha = (p0.y - beta * p2.y) / p1.y;
        } else {
            return FALSE;
        }
    }
    uv->x = alpha;
    uv->y = beta;
    return !(alpha < 0.0 || (alpha + beta) > 1.0);
}

/**
Bi-linear (u, v) of a point in the quadrilateral. Christophe Schlick and
Gilles Subrenat, "Ray Intersection of Tessellated Surfaces: Quadrangles versus
Triangles", Graphics Gems V, pages 232-241
*/
BOOLEAN
PlanarFace::quadrilateralParameters(const Vector3Dd &point, Vector2Dd *uv) const {
    double ax;
    double ay;
    double bx;
    double by;
    double cx;
    double cy;
    double dx;
    double dy;
    projectedPosition(0, &ax, &ay);
    projectedPosition(1, &bx, &by);
    projectedPosition(2, &cx, &cy);
    projectedPosition(3, &dx, &dy);
    const Vector2Dd A(ax, ay);
    const Vector2Dd B(bx, by);
    const Vector2Dd C(cx, cy);
    const Vector2Dd D(dx, dy);
    double pointA;
    double pointB;
    switch ( dominantAxis ) {
        case 0:
            pointA = point.y();
            pointB = point.z();
            break;
        case 1:
            pointA = point.x();
            pointB = point.z();
            break;
        default:
            pointA = point.x();
            pointB = point.y();
            break;
    }
    const Vector2Dd M(pointA, pointB);

    const Vector2Dd AB(B.x - A.x, B.y - A.y);
    const Vector2Dd BC(C.x - B.x, C.y - B.y);
    const Vector2Dd CD(D.x - C.x, D.y - C.y);
    const Vector2Dd AD(D.x - A.x, D.y - A.y);
    Vector2Dd AE(CD.x + AB.x, CD.y + AB.y);
    AE = Vector2Dd(-AE.x, -AE.y);
    const Vector2Dd AM(M.x - A.x, M.y - A.y);

    double u = -1.0;
    double v = -1.0;
    BOOLEAN isInside = FALSE;
    double a;
    double b;
    double c;

    if ( Math::abs(determinant(AB, CD)) < EPSILON ) {
        // AB parallel to CD
        const Vector2Dd vector(AB.x - CD.x, AB.y - CD.y);
        v = determinant(AM, vector) / determinant(AD, vector);
        if ( (v >= 0.0) && (v <= 1.0) ) {
            b = determinant(AB, AD) - determinant(AM, AE);
            c = determinant(AM, AD);
            u = Math::abs(b) < EPSILON ? -1 : c / b;
            isInside = ((u >= 0.0) && (u <= 1.0));
        }
    } else if ( Math::abs(determinant(BC, AD)) < EPSILON ) {
        // AD parallel to BC
        const Vector2Dd vector(AD.x + BC.x, AD.y + BC.y);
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
                v = AD.x + u * AE.x;
                if ( Math::abs(v) < EPSILON ) {
                    v = (AM.y - u * AB.y) / (AD.y + u * AE.y);
                } else {
                    v = (AM.x - u * AB.x) / v;
                }
                isInside = ((v >= 0.0) && (v <= 1.0));
            }
        } else {
            u = v = -1.0;
        }
    }

    uv->x = clipToUnitInterval(u);
    uv->y = clipToUnitInterval(v);
    return isInside;
}

BOOLEAN
PlanarFace::parameters(const Vector3Dd &point, double *u, double *v) const {
    Vector2Dd uv;
    const BOOLEAN inside = numberOfVertices == 3 ? triangleParameters(point, &uv) : quadrilateralParameters(point, &uv);
    *u = uv.x;
    *v = uv.y;
    return inside;
}

Vector3Dd
PlanarFace::pointAt(double u, double v) const {
    if ( numberOfVertices == 3 ) {
        if ( u + v > 1.0 ) {
            u = 1.0 - u;
            v = 1.0 - v;
        }
        return pointInTriangle(getPosition(0), getPosition(1), getPosition(2), ((double)(u)), ((double)(v)));
    }
    return pointInQuadrilateral(getPosition(0), getPosition(1), getPosition(2), getPosition(3), ((double)(u)), ((double)(v)));
}

/**
Uniform coordinates are such that the area left of the line of points with
u-coordinate u is u.A and the area under the line with v-coordinate v is v.A
*/
void
PlanarFace::biLinearToUniform(double *u, double *v) const {
    const double a = jacobianA;
    const double b = jacobianB;
    const double c = jacobianC;
    *u = ((a + 0.5 * c) + 0.5 * b * (*u)) * (*u) / area;
    *v = ((a + 0.5 * b) + 0.5 * c * (*v)) * (*v) / area;
}

void
PlanarFace::uniformToBiLinear(double *u, double *v) const {
    const double a = jacobianA;
    const double b = jacobianB;
    const double c = jacobianC;
    double A = 0.5 * b / area;
    double B = (a + 0.5 * c) / area;
    double C = -(*u);
    solveQuadraticUnitInterval(A, B, C, u);

    A = 0.5 * c / area;
    B = (a + 0.5 * b) / area;
    C = -(*v);
    solveQuadraticUnitInterval(A, B, C, v);
}

Vector3Dd
PlanarFace::uniformPointAt(double u, double v) const {
    if ( jacobianPresent ) {
        uniformToBiLinear(&u, &v);
    }
    return pointAt(u, v);
}

BOOLEAN
PlanarFace::uniformParameters(const Vector3Dd &point, double *u, double *v) const {
    const BOOLEAN inside = parameters(point, u, v);
    if ( jacobianPresent ) {
        biLinearToUniform(u, v);
    }
    return inside;
}

BOOLEAN
PlanarFace::isAtLeastPartlyInFront(const PlanarFace &other) const {
    const Vector3Dd otherNormal = other.getNormal();
    for ( int i = 0; i < numberOfVertices; i++ ) {
        const Vector3Dd p = getPosition(i);
        const double ep = dot(otherNormal, p) + other.planeConstant;
        const double localTolerance = other.tolerance + positionTolerance(p, EPSILON);
        if ( ep > localTolerance ) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOLEAN
PlanarFace::facing(const PlanarFace &other) const {
    return isAtLeastPartlyInFront(other) && other.isAtLeastPartlyInFront(*this);
}

double
PlanarFace::planeDistance(const Vector3Dd &point) const {
    return normalX * point.x() + normalY * point.y() + normalZ * point.z() + planeConstant;
}

PlanarFace::Side::Value
PlanarFace::sideFacing(const Vector3Dd &direction, double *normalDotDirection) const {
    const double d = normalX * direction.x() + normalY * direction.y() + normalZ * direction.z();
    *normalDotDirection = d;
    if ( d > EPSILON ) {
        return Side::BACK;
    }
    if ( d < -EPSILON ) {
        return Side::FRONT;
    }
    return Side::PARALLEL;
}

double
PlanarFace::planeHitParameter(const Vector3Dd &origin, const double normalDotDirection) const {
    return -(normalX * origin.x() + normalY * origin.y() + normalZ * origin.z() + planeConstant) / normalDotDirection;
}

BOOLEAN
PlanarFace::rayHit(
    const Vector3Dd &origin,
    const Vector3Dd &direction,
    const BOOLEAN acceptFront,
    const BOOLEAN acceptBack,
    const double minimumDistance,
    const double maximumDistance,
    RayHit *hit) const
{
    double normalDotDirection;
    const Side::Value side = sideFacing(direction, &normalDotDirection);
    if ( side == Side::PARALLEL
         || (side == Side::FRONT && !acceptFront)
         || (side == Side::BACK && !acceptBack) ) {
        return FALSE;
    }
    const double distance = planeHitParameter(origin, normalDotDirection);
    if ( distance > maximumDistance || distance < minimumDistance ) {
        return FALSE;
    }
    const double pointX = origin.x() + distance * direction.x();
    const double pointY = origin.y() + distance * direction.y();
    const double pointZ = origin.z() + distance * direction.z();
    hit->setSide(side);
    hit->setDistance(distance);
    hit->setPoint(pointX, pointY, pointZ);
    double u;
    double v;
    const BOOLEAN inside = parameters(Vector3Dd(pointX, pointY, pointZ), &u, &v);
    hit->setParameters(u, v);
    return inside;
}

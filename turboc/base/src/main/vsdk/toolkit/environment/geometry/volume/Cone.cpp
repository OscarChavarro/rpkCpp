#include <stddef.h>
#include <math.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
// Larger than any valid distance
static const double NO_HIT = 1e308;

Cone::Cone(double bottomRadius, double topRadius, double height) :
    bottomRadius(bottomRadius), topRadius(topRadius), height(height) {
    // Turbo C++ 3.0 crashes with the new of a template class as an argument
    MemberEntityControlAccessor<Cone, double> *accessor;
    accessor = new MemberEntityControlAccessor<Cone, double>(
        &Cone::getBottomRadius, &Cone::setBottomRadius);
    addControlSpecification("double;bottomRadius;(0, INFINITE)", accessor);
    accessor = new MemberEntityControlAccessor<Cone, double>(
        &Cone::getTopRadius, &Cone::setTopRadius);
    addControlSpecification("double;topRadius;[0, INFINITE)", accessor);
    accessor = new MemberEntityControlAccessor<Cone, double>(
        &Cone::getHeight, &Cone::setHeight);
    addControlSpecification("double;height;(0, INFINITE)", accessor);
}

double Cone::sq(double v){ return v*v; }

double Cone::getBottomRadius() const { return bottomRadius; }
double Cone::getTopRadius() const { return topRadius; }
double Cone::getHeight() const { return height; }
void Cone::setBottomRadius(double value) { bottomRadius = value; }
void Cone::setTopRadius(double value) { topRadius = value; }
void Cone::setHeight(double value) { height = value; }

double Cone::lateralSurfaceDistance(const Ray& ray) const {
    double ox = ray.getOrigin().x(), oy = ray.getOrigin().y(), oz = ray.getOrigin().z();
    double dx = ray.getDirection().x(), dy = ray.getDirection().y(), dz = ray.getDirection().z();
    double slope = (topRadius - bottomRadius) / height;
    double radiusAtOrigin = bottomRadius + slope*oz;
    double radiusChange = slope*dz;

    // A*t^2 + 2*B*t + C = 0
    double A = sq(dx) + sq(dy) - sq(radiusChange);
    double B = dx*ox + dy*oy - radiusChange*radiusAtOrigin;
    double C = sq(ox) + sq(oy) - sq(radiusAtOrigin);
    double discriminant = sq(B) - A*C;
    if (!(discriminant >= 0)) return NO_HIT;

    // This form has no cancellation, and the second root is still right
    // when A is 0 (a ray parallel to a line of the surface)
    double root = sqrt(discriminant);
    double q = B > 0 ? -B - root : root - B;
    if (q == 0) return NO_HIT;
    double t0 = A != 0 ? q / A : NO_HIT;
    double t1 = C / q;
    double nearT = t0 < t1 ? t0 : t1;
    double farT = t0 < t1 ? t1 : t0;
    if (isOnLateralSurface(oz, dz, nearT)) return nearT;
    return isOnLateralSurface(oz, dz, farT) ? farT : NO_HIT;
}

BOOLEAN Cone::isOnLateralSurface(double oz, double dz, double t) const {
    if (!(t > VSDK::EPSILON) || t >= NO_HIT) return FALSE;
    double z = oz + dz*t;
    return z >= 0 && z <= height;
}

double Cone::capDistance(const Ray& ray, double z, double radius) {
    double dz = ray.getDirection().z();
    if (dz == 0 || !(radius > 0)) return NO_HIT;
    double t = (z - ray.getOrigin().z()) / dz;
    if (!(t > VSDK::EPSILON)) return NO_HIT;
    double x = ray.getOrigin().x() + ray.getDirection().x()*t;
    double y = ray.getOrigin().y() + ray.getDirection().y()*t;
    return sq(x) + sq(y) <= sq(radius) ? t : NO_HIT;
}

Ray* Cone::doIntersectionFirstHit(const Ray& inOutRay) const {
    RayHit hit;
    if (doIntersectionFirstHit(inOutRay, &hit) && hit.getRay() != NULL) {
        return new Ray(*hit.getRay());
    }
    return NULL;
}

BOOLEAN Cone::doIntersectionFirstHit(const Ray& inOutRay, RayHit* outHit) const {
    if (!(height > 0) || !(bottomRadius >= 0) || !(topRadius >= 0)) return FALSE;

    double lateralT = lateralSurfaceDistance(inOutRay);
    double bottomT = capDistance(inOutRay, 0, bottomRadius);
    double topT = capDistance(inOutRay, height, topRadius);
    double t = lateralT;
    if (bottomT < t) t = bottomT;
    if (topT < t) t = topT;

    if (t >= NO_HIT) return FALSE;
    if (outHit == NULL) return TRUE;
    if (!outHit->needsAnySurfaceData() && !outHit->shouldStoreRay()) {
        outHit->setHitDistance(t);
        return TRUE;
    }
    outHit->setRay(inOutRay.withT(t));
    if (!outHit->needsAnySurfaceData()) return TRUE;

    double x = inOutRay.getOrigin().x() + inOutRay.getDirection().x()*t;
    double y = inOutRay.getOrigin().y() + inOutRay.getDirection().y()*t;
    double z = inOutRay.getOrigin().z() + inOutRay.getDirection().z()*t;
    if (t == bottomT) {
        outHit->point = Vector3Dd(x, y, 0);
        outHit->normal = Vector3Dd(0, 0, -1);
    }
    else if (t == topT) {
        outHit->point = Vector3Dd(x, y, height);
        outHit->normal = Vector3Dd(0, 0, 1);
    }
    else {
        double slope = (topRadius - bottomRadius) / height;
        outHit->point = Vector3Dd(x, y, z);
        outHit->normal = Vector3Dd(x, y, -slope*(bottomRadius + slope*z)).normalized();
    }
    outHit->tangent = Vector3Dd(0, 0, 0);
    outHit->u = 0;
    outHit->v = 0;
    outHit->material = NULL;
    outHit->texture = NULL;
    outHit->normalMap = NULL;
    return TRUE;
}

void Cone::doExtraInformation(const Ray& inRay, double, RayHit* outData) const {
    if (outData == NULL) return;
    RayHit hit;
    if (doIntersectionFirstHit(inRay.withT(1e308), &hit)) {
        outData->clone(hit);
    }
}

/**
Check the general interface contract in superclass method
Geometry.doContainmentTest. The cone (or truncated cone, or cylinder)
has its axis along Z, its base of radius `bottomRadius` at z = 0 and its
top of radius `topRadius` at z = `height`. The distance to the side is
measured perpendicular to the side, so the tolerance is the same for the
side and for the caps.
@param p point to classify, in the space of the cone
@param distanceTolerance distance to the surface of the cone under which
the point is classified as `LIMIT`
@return INSIDE, OUTSIDE or LIMIT constant value
*/
int Cone::doContainmentTest(const Vector3Dd& p, double distanceTolerance)
{
    if ( height <= 0 ) {
        return OUTSIDE;
    }
    double z = p.z();
    double radialDistance = sqrt(p.x() * p.x() + p.y() * p.y());
    double radiusAtZ = bottomRadius + (topRadius - bottomRadius) * (z / height);
    double radiusChange = bottomRadius - topRadius;
    double sideCosine = height / sqrt(height * height + radiusChange * radiusChange);
    double sideDistance = (radialDistance - radiusAtZ) * sideCosine;

    if ( z < -distanceTolerance || z > height + distanceTolerance ||
         sideDistance > distanceTolerance ) {
        return OUTSIDE;
    }
    if ( z > distanceTolerance && z < height - distanceTolerance &&
         sideDistance < -distanceTolerance ) {
        return INSIDE;
    }
    return LIMIT;
}

void Cone::getBounds(GeometryBounds& result) const {
    const double r = (bottomRadius > topRadius) ? bottomRadius : topRadius;
    if (!Double::isFinite(r) || !Double::isFinite(height) || height <= 0 ||
        bottomRadius < 0 || topRadius < 0) { result.setIndeterminate(); return; }
    result.setFinite(Vector3Dd(-r,-r,0), Vector3Dd(r,r,height));
}

double* Cone::getMinMax() const {
    double* m = new double[6];
    double r = (bottomRadius > topRadius) ? bottomRadius : topRadius;
    m[0]=-r; m[1]=-r; m[2]=0; m[3]=r; m[4]=r; m[5]=height;
    return m;
}

PolyhedralBoundedSolid* Cone::exportToPolyhedralBoundedSolid()
{
    return buildPolyhedralBoundedSolid(
        DEFAULT_CIRCUMFERENCE_DIVISIONS, DEFAULT_HEIGHT_DIVISIONS);
}

PolyhedralBoundedSolid* Cone::exportToPolyhedralBoundedSolid(
    int circumferenceDivisions, int heightDivisions, BOOLEAN withCaps)
{
    int normalizedCircumferenceDivisions =
        circumferenceDivisions > MIN_CIRCUMFERENCE_DIVISIONS ?
        circumferenceDivisions : MIN_CIRCUMFERENCE_DIVISIONS;
    int normalizedHeightDivisions =
        heightDivisions > MIN_HEIGHT_DIVISIONS ?
        heightDivisions : MIN_HEIGHT_DIVISIONS;

    if ( !withCaps ) {
        return buildOpenLamina(normalizedCircumferenceDivisions);
    }
    if ( normalizedCircumferenceDivisions == DEFAULT_CIRCUMFERENCE_DIVISIONS &&
         normalizedHeightDivisions == DEFAULT_HEIGHT_DIVISIONS ) {
        return exportToPolyhedralBoundedSolid();
    }

    return buildPolyhedralBoundedSolid(normalizedCircumferenceDivisions,
        normalizedHeightDivisions);
}

void Cone::closeFaceToApex(PolyhedralBoundedSolid* solid, int faceId,
    double apexZ)
{
    Tube::splitFaceIntoFan(solid, faceId, Vector3Dd(0.0, 0.0, apexZ));
}

/**
Current implementation of the cylinder follows the idea suggested on
section [MANT1988].12.3.1 and program [MANT1988].12.4, where the
cylinder is built upon a circular lamina base and an extrusion
(translational sweep) operation. The cone case is done manually.
*/
PolyhedralBoundedSolid* Cone::buildPolyhedralBoundedSolid(int nsides,
    int heightDivisions)
{
    BOOLEAN apexIsBelow = bottomRadius <= VSDK::EPSILON;
    BOOLEAN apexIsAbove = topRadius <= VSDK::EPSILON;
    BOOLEAN hasApex = apexIsBelow != apexIsAbove;
    // The only disk of a cone with its apex below is the one at the top
    double diskRadius = hasApex && apexIsBelow ? topRadius : bottomRadius;
    double diskZ = hasApex && apexIsBelow ? height : 0.0;
    PolyhedralBoundedSolid* solid;
    Matrix4x4d T;
    Matrix4x4d S;
    Matrix4x4d M;

    solid = PolyhedralBoundedSolidEulerConstructions::createCircularLamina(
        0.0, 0.0, diskRadius, diskZ, nsides);

    if ( topRadius > VSDK::EPSILON && bottomRadius > VSDK::EPSILON ) {
        double prevRadius = bottomRadius;
        double zStep = height / ((double)heightDivisions);
        int i;
        for ( i = 1; i <= heightDivisions; i++ ) {
            double nextRadius = bottomRadius + (topRadius - bottomRadius) *
                (((double)i) / ((double)heightDivisions));
            double f = nextRadius / prevRadius;
            T = Matrix4x4d();
            T = T.translation(0.0, 0.0, zStep);
            S = Matrix4x4d();
            S = S.scale(f, f, 1.0);
            M = T.multiply(S);
            PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(
                solid, solid->findFace(1), M);
            prevRadius = nextRadius;
        }
    }
    else if ( hasApex ) {
        // Cone case, with optional vertical subdivisions. Face 1
        // of the disk looks at +Z and face 2 at -Z.
        int apexFace = apexIsBelow ? 2 : 1;
        double prevRadius = diskRadius;
        double zStep = (apexIsBelow ? -height : height) / ((double)heightDivisions);
        int i;
        for ( i = 1; i < heightDivisions; i++ ) {
            double nextRadius = diskRadius *
                (1.0 - (((double)i) / ((double)heightDivisions)));
            double f = nextRadius / prevRadius;
            T = Matrix4x4d();
            T = T.translation(0.0, 0.0, zStep);
            S = Matrix4x4d();
            S = S.scale(f, f, 1.0);
            M = T.multiply(S);
            PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(
                solid, solid->findFace(apexFace), M);
            prevRadius = nextRadius;
        }
        closeFaceToApex(solid, apexFace, apexIsBelow ? 0.0 : height);
    }
    return solid;
}

PolyhedralBoundedSolid* Cone::buildOpenLamina(int nsides)
{
    PolyhedralBoundedSolid* solid;
    int k;

    if ( topRadius <= VSDK::EPSILON || bottomRadius <= VSDK::EPSILON ) {
        BOOLEAN apexIsBelow = bottomRadius <= VSDK::EPSILON;
        double diskZ = apexIsBelow ? height : 0.0;
        double apexZ = apexIsBelow ? 0.0 : height;
        //- Cone with apex: both faces of a disk as fans, center moved ----
        // The fans of faces 1 and 2 end at the vertices n+1 and n+2
        solid = Tube::createWasherLamina(0.0,
            apexIsBelow ? topRadius : bottomRadius, diskZ, nsides,
            TRUE);
        solid->findVertex(nsides + 1)->position = Vector3Dd(0.0, 0.0, apexZ);
        solid->findVertex(nsides + 2)->position = Vector3Dd(0.0, 0.0, apexZ);
        PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid);
        return solid;
    }

    //- Washer split in quadrilaterals, internal circle lifted ----------
    // The external circle has the vertices 1..n at z = 0; the internal
    // vertex at the angle of the external vertex k+1 is
    // n+1+((n-k) mod n). Each one is placed above its external pair,
    // scaled to the top radius, so both have exactly the same longitude
    // and the quadrilaterals between them are planar.
    solid = Tube::createWasherLamina(0.5 * bottomRadius, bottomRadius, 0.0,
        nsides, TRUE);
    double scale = topRadius / bottomRadius;
    for ( k = 0; k < nsides; k++ ) {
        _PolyhedralBoundedSolidVertex* bottom = solid->findVertex(k + 1);
        _PolyhedralBoundedSolidVertex* top =
            solid->findVertex(nsides + 1 + ((nsides - k) % nsides));
        top->position = Vector3Dd(bottom->position.x() * scale,
            bottom->position.y() * scale, height);
    }
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid);
    return solid;
}

const Class Cone::CLASS = { "Cone", &Solid::CLASS };

const Class *
Cone::getClass() const
{
    return &CLASS;
}

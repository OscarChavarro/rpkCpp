//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.volume;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerConstructions;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;
import java.io.Serial;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

public class Cone extends Solid {
    @Serial private static final long serialVersionUID = 20060502L;
    private static final double NO_HIT = Double.POSITIVE_INFINITY;

    private double bottomRadius; // Radius at the base
    private double topRadius;    // Radius at the top
    private double height;       // Height

    private static final int DEFAULT_CIRCUMFERENCE_DIVISIONS = 36;
    private static final int DEFAULT_HEIGHT_DIVISIONS = 1;
    private static final int MIN_CIRCUMFERENCE_DIVISIONS = 3;
    private static final int MIN_HEIGHT_DIVISIONS = 1;

    public Cone(double bottomRadius, double topRadius, double height) {
        this.bottomRadius = bottomRadius;
        this.topRadius = topRadius;
        this.height = height;
        getControlSpecifications().add("double;bottomRadius;(0, INFINITE)");
        getControlSpecifications().add("double;topRadius;[0, INFINITE)");
        getControlSpecifications().add("double;height;(0, INFINITE)");
    }

    public double getBottomRadius()
    {
        return bottomRadius;
    }

    public double getTopRadius()
    {
        return topRadius;
    }

    public double getHeight()
    {
        return height;
    }

    public void setBottomRadius(double value)
    {
        bottomRadius = value;
    }

    public void setTopRadius(double value)
    {
        topRadius = value;
    }

    public void setHeight(double value)
    {
        height = value;
    }

    /**
    Distance along the ray to the lateral surface, the points with
    x^2 + y^2 = radius(z)^2 and 0 <= z <= height, where the radius changes
    linearly from `bottomRadius` to `topRadius`. It includes the cylinder
    (constant radius), the cone (one radius is 0) and the truncated cone. A
    ray which starts inside the solid gets the point where it goes out.
    @return `NO_HIT` when there is no intersection
    */
    private double lateralSurfaceDistance(Ray ray)
    {
        double ox = ray.getOrigin().x();
        double oy = ray.getOrigin().y();
        double oz = ray.getOrigin().z();
        double dx = ray.getDirection().x();
        double dy = ray.getDirection().y();
        double dz = ray.getDirection().z();
        double slope = (topRadius - bottomRadius) / height;
        double radiusAtOrigin = bottomRadius + slope*oz;
        double radiusChange = slope*dz;

        // A*t^2 + 2*B*t + C = 0
        double A = VSDK.square(dx) + VSDK.square(dy) - VSDK.square(radiusChange);
        double B = dx*ox + dy*oy - radiusChange*radiusAtOrigin;
        double C = VSDK.square(ox) + VSDK.square(oy) - VSDK.square(radiusAtOrigin);
        double discriminant = VSDK.square(B) - A*C;
        if ( !(discriminant >= 0) ) {
            return NO_HIT;
        }

        // This form has no cancellation, and the second root is still right
        // when A is 0 (a ray parallel to a line of the surface)
        double root = Math.sqrt(discriminant);
        double q = B > 0 ? -B - root : root - B;
        if ( q == 0 ) {
            return NO_HIT;
        }
        double t0 = A != 0 ? q / A : NO_HIT;
        double t1 = C / q;
        double nearT = Math.min(t0, t1);
        double farT = Math.max(t0, t1);
        if ( isOnLateralSurface(oz, dz, nearT) ) {
            return nearT;
        }
        return isOnLateralSurface(oz, dz, farT) ? farT : NO_HIT;
    }

    private boolean isOnLateralSurface(double oz, double dz, double t)
    {
        if ( !(t > VSDK.EPSILON) || t == NO_HIT ) {
            return false;
        }
        double z = oz + dz*t;
        return z >= 0 && z <= height;
    }

    /**
    Distance along the ray to the disk of the given radius at height z.
    @return `NO_HIT` when there is no intersection
    */
    private static double capDistance(Ray ray, double z, double radius)
    {
        double dz = ray.getDirection().z();
        if ( dz == 0 || !(radius > 0) ) {
            return NO_HIT;
        }
        double t = (z - ray.getOrigin().z()) / dz;
        if ( !(t > VSDK.EPSILON) ) {
            return NO_HIT;
        }
        double x = ray.getOrigin().x() + ray.getDirection().x()*t;
        double y = ray.getOrigin().y() + ray.getDirection().y()*t;
        return VSDK.square(x) + VSDK.square(y) <= VSDK.square(radius) ? t : NO_HIT;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit.
    @param inOutRay
    @return true if given ray intersects current Cone
    */
    public Ray
    doIntersectionFirstHit(Ray inOutRay) {
        RayHit hit = new RayHit();
        if ( doIntersectionFirstHit(inOutRay, hit) ) {
            return hit.getRay();
        }
        return null;
    }

    /**
    The normal always points out of the solid, also in the hits of the rays
    which start inside it.
    */
    @Override
    public boolean doIntersectionFirstHit(Ray inOutRay, RayHit outHit)
    {
        if ( !(height > 0) || !(bottomRadius >= 0) || !(topRadius >= 0) ) {
            return false;
        }

        double lateralT = lateralSurfaceDistance(inOutRay);
        double bottomT = capDistance(inOutRay, 0, bottomRadius);
        double topT = capDistance(inOutRay, height, topRadius);
        double t = Math.min(lateralT, Math.min(bottomT, topT));

        if ( t == NO_HIT ) {
            return false;
        }
        if ( outHit == null ) {
            return true;
        }
        if ( !outHit.needsAnySurfaceData() && !outHit.shouldStoreRay() ) {
            outHit.setHitDistance(t);
            return true;
        }
        outHit.setRay(inOutRay.withT(t));
        if ( !outHit.needsAnySurfaceData() ) {
            return true;
        }

        double x = inOutRay.getOrigin().x() + inOutRay.getDirection().x()*t;
        double y = inOutRay.getOrigin().y() + inOutRay.getDirection().y()*t;
        double z = inOutRay.getOrigin().z() + inOutRay.getDirection().z()*t;
        if ( t == bottomT ) {
            outHit.point = new Vector3Dd(x, y, 0);
            outHit.normal = new Vector3Dd(0, 0, -1);
        }
        else if ( t == topT ) {
            outHit.point = new Vector3Dd(x, y, height);
            outHit.normal = new Vector3Dd(0, 0, 1);
        }
        else {
            double slope = (topRadius - bottomRadius) / height;
            outHit.point = new Vector3Dd(x, y, z);
            outHit.normal =
                new Vector3Dd(x, y, -slope*(bottomRadius + slope*z)).normalized();
        }
        outHit.tangent = new Vector3Dd(0, 0, 0);
        outHit.u = 0;
        outHit.v = 0;
        outHit.material = null;
        outHit.texture = null;
        outHit.normalMap = null;
        return true;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doExtraInformation.
    @param inRay
    @param inT
    @param outData
    */
    public void
    doExtraInformation(Ray inRay, double inT, 
                                  RayHit outData)
    {
        RayHit hit = new RayHit();
        if ( doIntersectionFirstHit(inRay.withT(Double.MAX_VALUE), hit) ) {
            outData.clone(hit);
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
    @Override
    public int doContainmentTest(Vector3Dd p, double distanceTolerance)
    {
        if ( height <= 0 ) {
            return OUTSIDE;
        }
        double z = p.z();
        double radialDistance = Math.sqrt(p.x() * p.x() + p.y() * p.y());
        double radiusAtZ = bottomRadius + (topRadius - bottomRadius) * (z / height);
        double radiusChange = bottomRadius - topRadius;
        double sideCosine = height / Math.sqrt(height * height + radiusChange * radiusChange);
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

    /**
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    /** Finite solid bounds: |x|,|y| <= max radius and 0 <= z <= height. */
    @Override
    public void getBounds(GeometryBounds result) {
        final double r = (bottomRadius > topRadius) ? bottomRadius : topRadius;
        if (!Double.isFinite(r) || !Double.isFinite(height) || height <= 0 ||
            bottomRadius < 0 || topRadius < 0) { result.setIndeterminate(); return; }
        result.setFinite(new Vector3Dd(-r,-r,0), new Vector3Dd(r,r,height));
    }

    @Override
    public double[] getMinMax()
    {
        // TODO!
        double [] minmax = new double[6];

        double r = Math.max(bottomRadius, topRadius);

        minmax[0] = -r;
        minmax[1] = -r;
        minmax[2] = 0;
        minmax[3] = r;
        minmax[4] = r;
        minmax[5] = height;

        return minmax;
    }

    @Override
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid()
    {
        return buildPolyhedralBoundedSolid(
            DEFAULT_CIRCUMFERENCE_DIVISIONS, DEFAULT_HEIGHT_DIVISIONS);
    }

    /**
    Closed boundary representation of the cone (see the three parameter
    version, with `withCaps` true).
    @param circumferenceDivisions sides of the cone base (at least 3)
    @param heightDivisions vertical subdivisions (at least 1)
    @return a new boundary representation of the cone
    */
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid(
        int circumferenceDivisions, int heightDivisions)
    {
        return exportToPolyhedralBoundedSolid(circumferenceDivisions,
            heightDivisions, true);
    }

    /**
    Boundary representation of the cone (a cylinder when both radii are
    equal), with its base on the plane z = 0 and its axis on +Z. The rings
    of vertices start at +X and go counterclockwise seen from +Z.

    With `withCaps` true it is the closed solid: the lateral surface plus
    the disks of the radii which are not zero.

    With `withCaps` false it is a valid boundary representation of the
    lateral surface alone, an open curved surface without caps: a lamina
    ([MANT1988] 12.2, generalized from the planar circular lamina) with two
    coincident sides of opposite orientation, so it encloses no volume.
      - When both radii are not zero (cylinder or frustum) the lamina is
        built from a washer (`Tube.createWasherLamina`) whose inner ring is
        moved to z = height with the top radius, and both of its faces are
        split into the planar quadrilaterals between the two rings (a
        `lmekr` joins both loops of each face and `smef` splits it). The
        lamina has the topology of a torus (genus 1). Faces 1 and
        3 to `circumferenceDivisions` + 1 are the outer side (normals away
        from the axis); faces 2 and `circumferenceDivisions` + 2 to
        2 * `circumferenceDivisions` are the inner side.
      - When one radius is zero (cone with apex) it is a circular lamina
        whose two faces are split into triangle fans, each one towards its
        own apex vertex (both at the same point), so the lamina has the
        topology of a sphere. Face 1 and faces 3 to
        `circumferenceDivisions` + 1 are the outer side; face 2 and the
        rest are the inner side.
        When the zero radius is the bottom one the sides are exchanged.
    The open lamina has a single band of faces along the axis:
    `heightDivisions` is not used.

    @param circumferenceDivisions sides of the cone base (at least 3)
    @param heightDivisions vertical subdivisions of the closed solid (at
    least 1)
    @param withCaps true for the closed solid, false for the open lamina of
    the lateral surface
    @return a new boundary representation of the cone
    */
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid(
        int circumferenceDivisions, int heightDivisions, boolean withCaps)
    {
        int normalizedCircumferenceDivisions = Math.max(
            MIN_CIRCUMFERENCE_DIVISIONS, circumferenceDivisions);
        int normalizedHeightDivisions = Math.max(
            MIN_HEIGHT_DIVISIONS, heightDivisions);

        if ( !withCaps ) {
            return buildOpenLamina(normalizedCircumferenceDivisions);
        }
        if ( normalizedCircumferenceDivisions ==
                 DEFAULT_CIRCUMFERENCE_DIVISIONS &&
             normalizedHeightDivisions == DEFAULT_HEIGHT_DIVISIONS ) {
            return exportToPolyhedralBoundedSolid();
        }

        return buildPolyhedralBoundedSolid(normalizedCircumferenceDivisions,
            normalizedHeightDivisions);
    }

    /**
    Splits face `faceId`, a single loop polygon, into a fan of triangles
    towards a new vertex at (0, 0, `apexZ`); the face keeps one of the
    triangles.
    */
    private static void closeFaceToApex(PolyhedralBoundedSolid solid,
        int faceId, double apexZ)
    {
        Tube.splitFaceIntoFan(solid, faceId, new Vector3Dd(0.0, 0.0, apexZ));
    }

    /**
    Current implementation of the cylinder follows the idea suggested on
    section [MANT1988].12.3.1 and program [MANT1988].12.4, where the
    cylinder is built upon a circular lamina base and an extrusion
    (translational sweep) operation. The cone case is done manually.
    */
    private PolyhedralBoundedSolid buildPolyhedralBoundedSolid(int nsides,
        int heightDivisions)
    {
        boolean apexIsBelow = bottomRadius <= VSDK.EPSILON;
        boolean apexIsAbove = topRadius <= VSDK.EPSILON;
        boolean hasApex = apexIsBelow != apexIsAbove;
        // The only disk of a cone with its apex below is the one at the top
        double diskRadius = hasApex && apexIsBelow ? topRadius : bottomRadius;
        double diskZ = hasApex && apexIsBelow ? height : 0.0;
        PolyhedralBoundedSolid solid;
        Matrix4x4d T, S, M;

        solid = PolyhedralBoundedSolidEulerConstructions.createCircularLamina(
            0.0, 0.0, diskRadius, diskZ, nsides);

        if ( topRadius > VSDK.EPSILON && bottomRadius > VSDK.EPSILON ) {
            double prevRadius = bottomRadius;
            double zStep = height / ((double)heightDivisions);
            int i;
            for ( i = 1; i <= heightDivisions; i++ ) {
                double nextRadius = bottomRadius + (topRadius - bottomRadius) *
                    (((double)i) / ((double)heightDivisions));
                double f = nextRadius / prevRadius;
                T = new Matrix4x4d();
                T = T.translation(0.0, 0.0, zStep);
                S = new Matrix4x4d();
                S = S.scale(f, f, 1.0);
                M = T.multiply(S);
                PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
                    solid, solid.findFace(1), M);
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
                T = new Matrix4x4d();
                T = T.translation(0.0, 0.0, zStep);
                S = new Matrix4x4d();
                S = S.scale(f, f, 1.0);
                M = T.multiply(S);
                PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
                    solid, solid.findFace(apexFace), M);
                prevRadius = nextRadius;
            }
            closeFaceToApex(solid, apexFace, apexIsBelow ? 0.0 : height);
        }
        return solid;
    }

    /**
    Open lamina of the lateral surface (see `exportToPolyhedralBoundedSolid`
    with `withCaps` false).
    */
    private PolyhedralBoundedSolid buildOpenLamina(int nsides)
    {
        PolyhedralBoundedSolid solid;
        int k;

        if ( topRadius <= VSDK.EPSILON || bottomRadius <= VSDK.EPSILON ) {
            boolean apexIsBelow = bottomRadius <= VSDK.EPSILON;
            double diskZ = apexIsBelow ? height : 0.0;
            double apexZ = apexIsBelow ? 0.0 : height;
            //- Cone with apex: both faces of a disk as fans, center moved ----
            // The fans of faces 1 and 2 end at the vertices n+1 and n+2
            solid = Tube.createWasherLamina(0.0,
                apexIsBelow ? topRadius : bottomRadius, diskZ, nsides,
                true);
            solid.findVertex(nsides + 1).position = new Vector3Dd(0.0, 0.0, apexZ);
            solid.findVertex(nsides + 2).position = new Vector3Dd(0.0, 0.0, apexZ);
            PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid);
            return solid;
        }

        //- Washer split in quadrilaterals, internal circle lifted ----------
        // The external circle has the vertices 1..n at z = 0; the internal
        // vertex at the angle of the external vertex k+1 is
        // n+1+((n-k) mod n). Each one is placed above its external pair,
        // scaled to the top radius, so both have exactly the same longitude
        // and the quadrilaterals between them are planar.
        solid = Tube.createWasherLamina(0.5 * bottomRadius, bottomRadius, 0.0,
            nsides, true);
        double scale = topRadius / bottomRadius;
        for ( k = 0; k < nsides; k++ ) {
            _PolyhedralBoundedSolidVertex bottom = solid.findVertex(k + 1);
            _PolyhedralBoundedSolidVertex top =
                solid.findVertex(nsides + 1 + ((nsides - k) % nsides));
            top.position = new Vector3Dd(bottom.position.x() * scale,
                bottom.position.y() * scale, height);
        }
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid);
        return solid;
    }

}

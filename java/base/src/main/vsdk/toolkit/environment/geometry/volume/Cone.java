//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [ROTH1982] Roth Scott D. "Ray Casting for Modeling Solids", Computer    =
//=     Graphics and Image Processing 18(2), 1982.                          =

package vsdk.toolkit.environment.geometry.volume;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerConstructions;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;
import java.io.Serial;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossing;
import vsdk.toolkit.environment.geometry.element.RayCrossingKind;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSink;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RaySolidBoundary;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

/**
A cone along +Z with its base on the plane z = 0: a cylinder when both radii
are equal, a cone with its apex at one end when one radius is 0, and a
truncated cone otherwise.

Its three parts, the lateral surface (the side), the bottom disk and the top
disk, are present or not independently, as the parts of the VRML 97
`Cylinder` and `Cone` nodes. They are fixed at construction. A disk of radius
0 does not exist, whatever its flag. The cone is closed (a solid) when it has
its side and every disk of radius greater than 0; otherwise it is an open
surface:
  - rays only hit the parts that are present;
  - the classification of rays and points ([ROTH1982] CSG) is only defined
    for the closed cone, and reports `Unsupported` for an open one;
  - its boundary representation is an open lamina (see
    `exportToPolyhedralBoundedSolid`);
  - its bounds are those of the closed cone.
*/
public class Cone extends Solid {
    @Serial private static final long serialVersionUID = 20060502L;
    // Larger than any valid distance
    private static final double NO_HIT = 1e308;

    private double bottomRadius; // Radius at the base
    private double topRadius;    // Radius at the top
    private double height;       // Height
    private final boolean withSide;
    private final boolean withBottom;
    private final boolean withTop;

    /// Parts of the cone, to tag a hit
    private static final int PART_NONE = 0;
    private static final int PART_SIDE = 1;
    private static final int PART_BOTTOM = 2;
    private static final int PART_TOP = 3;

    private static final int DEFAULT_CIRCUMFERENCE_DIVISIONS = 36;
    private static final int DEFAULT_HEIGHT_DIVISIONS = 1;
    private static final int MIN_CIRCUMFERENCE_DIVISIONS = 3;
    private static final int MIN_HEIGHT_DIVISIONS = 1;

    /**
    A closed cone, with its side and both disks.
    */
    public Cone(double bottomRadius, double topRadius, double height) {
        this(bottomRadius, topRadius, height, true, true, true);
    }

    /**
    A cone with only the given parts.
    */
    public Cone(double bottomRadius, double topRadius, double height,
        boolean withSide, boolean withBottom, boolean withTop) {
        this.bottomRadius = bottomRadius;
        this.topRadius = topRadius;
        this.height = height;
        this.withSide = withSide;
        this.withBottom = withBottom;
        this.withTop = withTop;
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

    public boolean hasSide()
    {
        return withSide;
    }

    public boolean hasBottom()
    {
        return withBottom;
    }

    public boolean hasTop()
    {
        return withTop;
    }

    /**
    @return true when the cone has its side and every disk of radius greater
    than 0, so it bounds a volume
    */
    public boolean isClosed()
    {
        return withSide && (withBottom || !(bottomRadius > 0)) &&
            (withTop || !(topRadius > 0));
    }

    private boolean hasValidParameters()
    {
        return Double.isFinite(bottomRadius) && Double.isFinite(topRadius) &&
            Double.isFinite(height) && height > 0 && bottomRadius >= 0 &&
            topRadius >= 0 && (bottomRadius > 0 || topRadius > 0);
    }

    /**
    Distance along the ray to the lateral surface, the points with
    x^2 + y^2 = radius(z)^2 and 0 <= z <= height, where the radius changes
    linearly from `bottomRadius` to `topRadius`. It includes the cylinder
    (constant radius), the cone (one radius is 0) and the truncated cone. A
    ray which starts inside the solid gets the point where it goes out.
    Only hits at distances greater than `afterT` count.
    @return `NO_HIT` when there is no intersection
    */
    private double lateralSurfaceDistance(Ray ray, double afterT)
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
        if ( isOnLateralSurface(oz, dz, nearT, afterT) ) {
            return nearT;
        }
        return isOnLateralSurface(oz, dz, farT, afterT) ? farT : NO_HIT;
    }

    private boolean isOnLateralSurface(double oz, double dz, double t,
        double afterT)
    {
        if ( !(t > afterT) || t >= NO_HIT ) {
            return false;
        }
        double z = oz + dz*t;
        return z >= 0 && z <= height;
    }

    /**
    Distance along the ray to the disk of the given radius at height z, only
    if it is greater than `afterT`.
    @return `NO_HIT` when there is no intersection
    */
    private static double capDistance(Ray ray, double z, double radius,
        double afterT)
    {
        double dz = ray.getDirection().z();
        if ( dz == 0 || !(radius > 0) ) {
            return NO_HIT;
        }
        double t = (z - ray.getOrigin().z()) / dz;
        if ( !(t > afterT) ) {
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
    First hit with a part of the cone that is present, strictly after
    `afterT`.
    @param part set to the part hit, in its first element
    */
    private double firstSurfaceHit(Ray ray, double afterT, int[] part)
    {
        double lateralT = withSide ? lateralSurfaceDistance(ray, afterT) : NO_HIT;
        double bottomT = withBottom ? capDistance(ray, 0, bottomRadius, afterT) : NO_HIT;
        double topT = withTop ? capDistance(ray, height, topRadius, afterT) : NO_HIT;
        double t = lateralT;
        if ( bottomT < t ) {
            t = bottomT;
        }
        if ( topT < t ) {
            t = topT;
        }

        // On a tie the disks win, as their normal is exact
        if ( t >= NO_HIT ) {
            part[0] = PART_NONE;
        }
        else if ( t == bottomT ) {
            part[0] = PART_BOTTOM;
        }
        else if ( t == topT ) {
            part[0] = PART_TOP;
        }
        else {
            part[0] = PART_SIDE;
        }
        return t;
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

        int[] part = {PART_NONE};
        double t = firstSurfaceHit(inOutRay, VSDK.EPSILON, part);

        if ( t >= NO_HIT ) {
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
        if ( part[0] == PART_BOTTOM ) {
            outHit.point = new Vector3Dd(x, y, 0);
            outHit.normal = new Vector3Dd(0, 0, -1);
        }
        else if ( part[0] == PART_TOP ) {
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
    side and for the caps. An open cone has no interior: a point within
    the tolerance of a part that is present is `LIMIT`, and any other point
    `OUTSIDE`.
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

        if ( !isClosed() ) {
            boolean nearSide = withSide && z >= -distanceTolerance &&
                z <= height + distanceTolerance &&
                Math.abs(sideDistance) <= distanceTolerance;
            boolean nearBottom = withBottom && bottomRadius > 0 &&
                Math.abs(z) <= distanceTolerance &&
                radialDistance <= bottomRadius + distanceTolerance;
            boolean nearTop = withTop && topRadius > 0 &&
                Math.abs(z - height) <= distanceTolerance &&
                radialDistance <= topRadius + distanceTolerance;
            return nearSide || nearBottom || nearTop ? LIMIT : OUTSIDE;
        }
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

    //= Ray crossing and classification interface ========================

    /**
    Point and normal of the hit at `t` on the given part, marked as
    available in `hit`.
    */
    private void fillSurfaceData(Ray ray, double t, int part, RayHit hit)
    {
        hit.beginDetailEvaluation();
        Vector3Dd p = ray.getOrigin().add(ray.getDirection().multiply(t));
        Vector3Dd normal;
        if ( part == PART_BOTTOM ) {
            p = new Vector3Dd(p.x(), p.y(), 0);
            normal = new Vector3Dd(0, 0, -1);
        }
        else if ( part == PART_TOP ) {
            p = new Vector3Dd(p.x(), p.y(), height);
            normal = new Vector3Dd(0, 0, 1);
        }
        else {
            double slope = (topRadius - bottomRadius) / height;
            normal = new Vector3Dd(p.x(), p.y(),
                -slope*(bottomRadius + slope*p.z()));
        }
        if ( hit.needsPoint() ) {
            hit.point = p;
            hit.markDetailAvailable(RayHit.DETAIL_POINT);
        }
        // The apex has no normal
        if ( hit.needsNormal() && normal.length() > 0 ) {
            hit.normal = normal.normalized();
            hit.markDetailAvailable(RayHit.DETAIL_NORMAL);
        }
    }

    /**
    @return the reason when the query cannot be answered, null otherwise
    */
    private RayFirstHitStatus validateQuery(Ray ray, RayCrossingQuery query)
    {
        if ( Double.isNaN(query.minT) || Double.isNaN(query.maxT) ||
             query.minT > query.maxT ||
             !Double.isFinite(query.minimumChordSquared) ||
             query.minimumChordSquared < 0 ||
             Double.isNaN(query.minimumExteriorApproach) ) {
            return RayFirstHitStatus.InvalidInput;
        }
        if ( query.minimumChordSquared != 0 ||
             query.minimumExteriorApproach != Double.NEGATIVE_INFINITY ) {
            return RayFirstHitStatus.Unsupported;
        }
        Vector3Dd o = ray.getOrigin();
        Vector3Dd d = ray.getDirection();
        if ( !Double.isFinite(o.x()) || !Double.isFinite(o.y()) ||
             !Double.isFinite(o.z()) || !Double.isFinite(d.x()) ||
             !Double.isFinite(d.y()) || !Double.isFinite(d.z()) ||
             (d.x() == 0 && d.y() == 0 && d.z() == 0) ||
             !hasValidParameters() ) {
            return RayFirstHitStatus.InvalidInput;
        }
        return null;
    }

    /**
    Interval of the parameter of the line of the ray inside the closed cone
    (a convex set, so there is at most one).
    @param interval receives the start and the end
    @return false when the line misses the cone
    */
    private boolean interiorInterval(Ray ray, double[] interval)
    {
        final double infinity = Double.POSITIVE_INFINITY;
        double ox = ray.getOrigin().x();
        double oy = ray.getOrigin().y();
        double oz = ray.getOrigin().z();
        double dx = ray.getDirection().x();
        double dy = ray.getDirection().y();
        double dz = ray.getDirection().z();

        // Slab 0 <= z <= height
        double slabStart = -infinity;
        double slabEnd = infinity;
        if ( dz == 0 ) {
            if ( oz < 0 || oz > height ) {
                return false;
            }
        }
        else {
            double t0 = -oz / dz;
            double t1 = (height - oz) / dz;
            slabStart = t0 < t1 ? t0 : t1;
            slabEnd = t0 < t1 ? t1 : t0;
        }

        // Inside the quadric of the side: A*t^2 + 2*B*t + C <= 0. Between both
        // caps the radius is not negative, so only the nappe of the cone is there
        double slope = (topRadius - bottomRadius) / height;
        double radiusAtOrigin = bottomRadius + slope*oz;
        double radiusChange = slope*dz;
        double A = VSDK.square(dx) + VSDK.square(dy) - VSDK.square(radiusChange);
        double B = dx*ox + dy*oy - radiusChange*radiusAtOrigin;
        double C = VSDK.square(ox) + VSDK.square(oy) - VSDK.square(radiusAtOrigin);
        double[][] pieces = new double[2][2];
        int count = 1;
        pieces[0][0] = -infinity;
        pieces[0][1] = infinity;
        if ( A == 0 ) {
            if ( B == 0 ) {
                if ( C > 0 ) {
                    return false;
                }
            }
            else if ( B > 0 ) {
                pieces[0][1] = -C / (2*B);
            }
            else {
                pieces[0][0] = -C / (2*B);
            }
        }
        else {
            double discriminant = VSDK.square(B) - A*C;
            if ( !(discriminant >= 0) ) {
                if ( A > 0 ) {
                    return false;
                }
            }
            else {
                double root = Math.sqrt(discriminant);
                double q = B > 0 ? -B - root : root - B;
                double r0 = q / A;
                double r1 = q != 0 ? C / q : r0;
                double low = r0 < r1 ? r0 : r1;
                double high = r0 < r1 ? r1 : r0;
                if ( A > 0 ) {
                    pieces[0][0] = low;
                    pieces[0][1] = high;
                }
                else {
                    pieces[0][1] = low;
                    pieces[1][0] = high;
                    pieces[1][1] = infinity;
                    count = 2;
                }
            }
        }

        // The cone is convex: of the two pieces outside a steep line's roots,
        // only one keeps a length inside the slab
        boolean found = false;
        for ( int i = 0; i < count; i++ ) {
            double start = pieces[i][0] > slabStart ? pieces[i][0] : slabStart;
            double end = pieces[i][1] < slabEnd ? pieces[i][1] : slabEnd;
            if ( !(start <= end) ) {
                continue;
            }
            if ( !found || end - start > interval[1] - interval[0] ) {
                interval[0] = start;
                interval[1] = end;
                found = true;
            }
        }
        return found;
    }

    /**
    Parameters of the hits of the line of the ray with the parts that are
    present, sorted and without repetitions.
    @param hits receives them, with room for 4
    @return how many there are, at most 4
    */
    private int surfaceHits(Ray ray, double[] hits)
    {
        final double infinity = Double.POSITIVE_INFINITY;
        double oz = ray.getOrigin().z();
        double dz = ray.getDirection().z();
        int count = 0;

        if ( withSide ) {
            double ox = ray.getOrigin().x();
            double oy = ray.getOrigin().y();
            double dx = ray.getDirection().x();
            double dy = ray.getDirection().y();
            double slope = (topRadius - bottomRadius) / height;
            double radiusAtOrigin = bottomRadius + slope*oz;
            double radiusChange = slope*dz;
            double A = VSDK.square(dx) + VSDK.square(dy) - VSDK.square(radiusChange);
            double B = dx*ox + dy*oy - radiusChange*radiusAtOrigin;
            double C = VSDK.square(ox) + VSDK.square(oy) - VSDK.square(radiusAtOrigin);
            double[] roots = new double[2];
            int rootCount = 0;
            if ( A == 0 ) {
                if ( B != 0 ) {
                    roots[rootCount++] = -C / (2*B);
                }
            }
            else {
                double discriminant = VSDK.square(B) - A*C;
                if ( discriminant >= 0 ) {
                    double root = Math.sqrt(discriminant);
                    double q = B > 0 ? -B - root : root - B;
                    roots[rootCount++] = q / A;
                    if ( q != 0 ) {
                        roots[rootCount++] = C / q;
                    }
                }
            }
            for ( int i = 0; i < rootCount; i++ ) {
                double z = oz + dz*roots[i];
                if ( z >= 0 && z <= height && roots[i] > -infinity &&
                     roots[i] < infinity ) {
                    hits[count++] = roots[i];
                }
            }
        }
        double[][] caps = {
            { withBottom ? 1.0 : 0.0, 0.0, bottomRadius },
            { withTop ? 1.0 : 0.0, height, topRadius }
        };
        for ( int i = 0; i < 2; i++ ) {
            if ( caps[i][0] == 0 || dz == 0 || !(caps[i][2] > 0) ) {
                continue;
            }
            double t = (caps[i][1] - oz) / dz;
            double x = ray.getOrigin().x() + ray.getDirection().x()*t;
            double y = ray.getOrigin().y() + ray.getDirection().y()*t;
            if ( VSDK.square(x) + VSDK.square(y) <= VSDK.square(caps[i][2]) ) {
                hits[count++] = t;
            }
        }

        // Insertion sort, dropping repeated parameters (a rim hit twice)
        int unique = 0;
        for ( int i = 0; i < count; i++ ) {
            double t = hits[i];
            int j = unique;
            boolean repeated = false;
            for ( int k = 0; k < unique; k++ ) {
                if ( hits[k] == t ) {
                    repeated = true;
                }
            }
            if ( repeated ) {
                continue;
            }
            while ( j > 0 && hits[j - 1] > t ) {
                hits[j] = hits[j - 1];
                j--;
            }
            hits[j] = t;
            unique++;
        }
        return unique;
    }

    /**
    The crossings of the closed cone enter and leave its interior; those of
    an open cone are `Tangent`, as it has no interior.
    */
    @Override
    public RayCrossingSupport emitRayCrossings(Ray ray, RayCrossingQuery query,
        RayCrossingSink sink)
    {
        RayFirstHitStatus invalid = validateQuery(ray, query);
        if ( invalid != null ) {
            return invalid == RayFirstHitStatus.Unsupported ?
                RayCrossingSupport.Unsupported : RayCrossingSupport.InvalidInput;
        }
        if ( isClosed() ) {
            double[] interval = {0, 0};
            if ( !interiorInterval(ray, interval) ) {
                return RayCrossingSupport.Supported;
            }
            double start = interval[0];
            double end = interval[1];
            if ( !Double.isFinite(start) || !Double.isFinite(end) ) {
                return RayCrossingSupport.Indeterminate;
            }
            if ( start == end ) {
                if ( start >= query.minT && start <= query.maxT ) {
                    sink.crossing(new RayCrossing(start, this,
                        RayCrossingKind.Tangent));
                }
                return RayCrossingSupport.Supported;
            }
            if ( start >= query.minT && start <= query.maxT ) {
                sink.crossing(new RayCrossing(start, this,
                    RayCrossingKind.Entering));
            }
            if ( end >= query.minT && end <= query.maxT ) {
                sink.crossing(new RayCrossing(end, this,
                    RayCrossingKind.Leaving));
            }
            return RayCrossingSupport.Supported;
        }

        double[] hits = new double[4];
        int count = surfaceHits(ray, hits);
        for ( int i = 0; i < count; i++ ) {
            if ( !Double.isFinite(hits[i]) ) {
                return RayCrossingSupport.Indeterminate;
            }
        }
        for ( int i = 0; i < count; i++ ) {
            if ( hits[i] >= query.minT && hits[i] <= query.maxT ) {
                sink.crossing(new RayCrossing(hits[i], this,
                    RayCrossingKind.Tangent));
            }
        }
        return RayCrossingSupport.Supported;
    }

    @Override
    public RayFirstHitStatus queryFirstHit(Ray ray, RayCrossingQuery query,
        RayHit result, RayBoundary boundary)
    {
        if ( result != null ) {
            result.clear();
        }
        if ( boundary != null ) {
            boundary.assign(new RayBoundary());
        }
        RayFirstHitStatus invalid = validateQuery(ray, query);
        if ( invalid != null ) {
            return invalid;
        }

        // The first hit at or after minT: searched strictly after the
        // parameter just below minT
        int[] part = {PART_NONE};
        double t = firstSurfaceHit(ray,
            Math.nextAfter(query.minT, Double.NEGATIVE_INFINITY), part);
        if ( t >= NO_HIT || t > query.maxT ) {
            return RayFirstHitStatus.Miss;
        }
        if ( boundary != null ) {
            boundary.assign(new RayBoundary(t, this));
        }
        if ( result != null ) {
            result.setHitDistance(t);
            if ( result.shouldStoreRay() ) {
                result.setRay(ray.withT(t));
            }
            if ( result.needsAnySurfaceData() ) {
                fillSurfaceData(ray, t, part[0], result);
            }
        }
        return RayFirstHitStatus.Hit;
    }

    @Override
    public RayFirstHitStatus querySurfaceDetail(Ray ray, RayBoundary boundary,
        RayHit hit)
    {
        if ( hit != null ) {
            hit.clear();
        }
        if ( hit == null || boundary.geometry != this ||
             !Double.isFinite(boundary.t) ) {
            return RayFirstHitStatus.InvalidInput;
        }
        if ( boundary.getInstanceCount() != 0 ) {
            return RayFirstHitStatus.Unsupported;
        }
        RayFirstHitStatus invalid = validateQuery(ray,
            new RayCrossingQuery(boundary.t, boundary.t));
        if ( invalid != null ) {
            return invalid;
        }
        int[] part = {PART_NONE};
        double t = firstSurfaceHit(ray,
            Math.nextAfter(boundary.t, Double.NEGATIVE_INFINITY), part);
        if ( t != boundary.t ) {
            return RayFirstHitStatus.Miss;
        }
        hit.setHitDistance(t);
        if ( hit.shouldStoreRay() ) {
            hit.setRay(ray.withT(t));
        }
        fillSurfaceData(ray, t, part[0], hit);
        if ( boundary.normalReversed && hit.needsNormal() &&
             (hit.getAvailableDetailMask() & RayHit.DETAIL_NORMAL) != 0 ) {
            hit.normal = hit.normal.multiply(-1);
        }
        return RayFirstHitStatus.Hit;
    }

    /**
    Classifies the ray against the interior of the closed cone, following
    the contract of `Geometry.classifyRay`. An open cone reports
    `Unsupported`.
    */
    @Override
    public RaySolidQueryStatus classifyRay(Ray ray, RayCrossingQuery query,
        RaySolidClassification result)
    {
        result.clear();
        if ( query.minT >= query.maxT ) {
            return RaySolidQueryStatus.InvalidInput;
        }
        RayFirstHitStatus invalid = validateQuery(ray, query);
        if ( invalid != null ) {
            return invalid == RayFirstHitStatus.Unsupported ?
                RaySolidQueryStatus.Unsupported : RaySolidQueryStatus.InvalidInput;
        }
        // An open cone bounds no volume: no interior is guessed
        if ( !isClosed() ) {
            return RaySolidQueryStatus.Unsupported;
        }

        double[] interval = {0, 0};
        // A line that only touches the cone has no interior along it
        boolean crosses = interiorInterval(ray, interval) &&
            interval[0] < interval[1];
        double start = interval[0];
        double end = interval[1];
        if ( crosses && (!Double.isFinite(start) || !Double.isFinite(end)) ) {
            return RaySolidQueryStatus.Indeterminate;
        }
        result.insideSegments.add(crosses && query.minT > start &&
            query.minT <= end);
        if ( crosses && start >= query.minT && start <= query.maxT ) {
            result.boundaries.add(new RaySolidBoundary(start, this));
            result.insideSegments.add(true);
        }
        if ( crosses && end >= query.minT && end <= query.maxT ) {
            result.boundaries.add(new RaySolidBoundary(end, this));
            result.insideSegments.add(false);
        }
        return RaySolidQueryStatus.Supported;
    }

    /**
    `Inside`, `Boundary` or `Outside` for the closed cone (see
    `doContainmentTest`); `Unsupported` for an open one.
    */
    @Override
    public GeometryContainment classifyPoint(Vector3Dd p, double distanceTolerance)
    {
        if ( !Double.isFinite(distanceTolerance) || distanceTolerance < 0 ||
             !Double.isFinite(p.x()) || !Double.isFinite(p.y()) ||
             !Double.isFinite(p.z()) || !hasValidParameters() ) {
            return GeometryContainment.InvalidInput;
        }
        if ( !isClosed() ) {
            return GeometryContainment.Unsupported;
        }
        int c = doContainmentTest(p, distanceTolerance);
        if ( c == INSIDE ) {
            return GeometryContainment.Inside;
        }
        if ( c == LIMIT ) {
            return GeometryContainment.Boundary;
        }
        return GeometryContainment.Outside;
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

    /**
    @return a new boundary representation of the cone with the default
    divisions
    */
    @Override
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid()
    {
        return exportToPolyhedralBoundedSolid(DEFAULT_CIRCUMFERENCE_DIVISIONS,
            DEFAULT_HEIGHT_DIVISIONS, true);
    }

    /**
    Boundary representation of the parts of the cone (see the three
    parameter version, with `withCaps` true: the C++ default argument).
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
    Boundary representation of the parts of the cone (a cylinder when both
    radii are equal), with its base on the plane z = 0 and its axis on +Z.
    The rings of vertices start at +X and go counterclockwise seen from +Z.
    `withCaps` false leaves out both disks, whatever the flags of the cone.

    A closed cone (see `isClosed`) gives the closed solid: the lateral
    surface plus the disks of the radii which are not zero.

    An open cone gives a lamina: a valid boundary representation that
    encloses no volume, made of two sheets of coincident faces of opposite
    orientation. Sheets are joined where a part ends without a neighbour:
      - Side and one disk (both radii not zero): a cup. A circular lamina at
        the end without disk is swept twice to the other end, by its face
        that looks there (the outer sheet: outer side and outer disk) and
        then by its other face (the inner sheet), [MANT1988] 12.3.1. It has
        the topology of a sphere.
      - Disks without side: one circular lamina ([MANT1988] 12.2) per disk,
        each one a shell of its own. Face 1 of each one looks at +Z, face 2
        at -Z.
      - No part: an empty solid, without faces.
      - The side alone, below.

    The lamina of the side alone is the lateral
    surface, an open curved surface without caps: a lamina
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
    @param withCaps true for the parts of the cone, false for its side only
    @return a new boundary representation of the cone
    */
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid(
        int circumferenceDivisions, int heightDivisions, boolean withCaps)
    {
        int normalizedCircumferenceDivisions =
            circumferenceDivisions > MIN_CIRCUMFERENCE_DIVISIONS ?
            circumferenceDivisions : MIN_CIRCUMFERENCE_DIVISIONS;
        int normalizedHeightDivisions =
            heightDivisions > MIN_HEIGHT_DIVISIONS ?
            heightDivisions : MIN_HEIGHT_DIVISIONS;

        boolean bottomDisk = withCaps && withBottom && bottomRadius > VSDK.EPSILON;
        boolean topDisk = withCaps && withTop && topRadius > VSDK.EPSILON;

        if ( !withSide ) {
            return buildDiskLaminae(normalizedCircumferenceDivisions,
                bottomDisk, topDisk);
        }
        if ( (bottomDisk || bottomRadius <= VSDK.EPSILON) &&
             (topDisk || topRadius <= VSDK.EPSILON) ) {
            return buildPolyhedralBoundedSolid(normalizedCircumferenceDivisions,
                normalizedHeightDivisions);
        }
        if ( !bottomDisk && !topDisk ) {
            return buildOpenLamina(normalizedCircumferenceDivisions);
        }
        return buildCupLamina(normalizedCircumferenceDivisions, bottomDisk);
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
            PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false);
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
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false);
        return solid;
    }

    /**
    Open lamina of the side and one disk (both radii greater than 0): a cup
    whose rim is at the end without disk (see
    `exportToPolyhedralBoundedSolid`).
    */
    private PolyhedralBoundedSolid buildCupLamina(int nsides, boolean bottomDisk)
    {
        double rimRadius = bottomDisk ? topRadius : bottomRadius;
        double rimZ = bottomDisk ? height : 0.0;
        double diskRadius = bottomDisk ? bottomRadius : topRadius;
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidEulerConstructions.createCircularLamina(
                0.0, 0.0, rimRadius, rimZ, nsides);
        Matrix4x4d T = new Matrix4x4d();
        Matrix4x4d S = new Matrix4x4d();
        T = T.translation(0.0, 0.0, bottomDisk ? -height : height);
        S = S.scale(diskRadius / rimRadius, diskRadius / rimRadius, 1.0);
        Matrix4x4d M = T.multiply(S);

        // Face 1 of the rim lamina looks at +Z and face 2 at -Z. The face that
        // looks at the disk is swept first: its sweep is the outer sheet (side
        // and disk looking out); the sweep of the other face, against its
        // normal, is the inner sheet on the same places
        int outerFace = bottomDisk ? 2 : 1;
        PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
            solid, solid.findFace(outerFace), M);
        PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
            solid, solid.findFace(3 - outerFace), M);
        return solid;
    }

    /**
    Circular laminae of the disks, one shell each, in a new solid (empty
    without disks).
    */
    private PolyhedralBoundedSolid buildDiskLaminae(int nsides,
        boolean bottomDisk, boolean topDisk)
    {
        if ( !bottomDisk && !topDisk ) {
            return new PolyhedralBoundedSolid();
        }
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidEulerConstructions.createCircularLamina(
                0.0, 0.0, bottomDisk ? bottomRadius : topRadius,
                bottomDisk ? 0.0 : height, nsides);
        if ( bottomDisk && topDisk ) {
            //- Second shell, built as the first one: vertices n+1..2n, faces 3, 4
            PolyhedralBoundedSolidEulerOperators.mvfs(solid,
                new Vector3Dd(topRadius, 0.0, height), nsides + 1, 3);
            PolyhedralBoundedSolidEulerConstructions.addArcToExistingFace(solid,
                3, nsides + 1, 0.0, 0.0, topRadius, height, 0.0,
                (nsides - 1) * 360.0 / nsides, nsides - 1);
            PolyhedralBoundedSolidEulerOperators.smef(solid, 3, 2 * nsides,
                nsides + 1, 4);
            PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false);
        }
        return solid;
    }

}

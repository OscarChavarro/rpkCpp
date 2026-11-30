package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;

/**
Axis aligned box `[min, max]`. Coordinates beyond `1e29` stand for an
unbounded box. The ray tests are the slab method of Kay and Kajiya (1986);
they, the point test and the operations that combine and measure boxes are
the hottest filters of a render. Instances are immutable.
*/
public final class AxisAlignedBoundingBox {
    private final Vector3Dd min;
    private final Vector3Dd max;

    public AxisAlignedBoundingBox()
    {
        min = new Vector3Dd(0.0, 0.0, 0.0);
        max = new Vector3Dd(0.0, 0.0, 0.0);
    }

    public AxisAlignedBoundingBox(Vector3Dd min, Vector3Dd max)
    {
        this.min = min;
        this.max = max;
    }

    public Vector3Dd getMin()
    {
        return min;
    }

    public Vector3Dd getMax()
    {
        return max;
    }

    public static AxisAlignedBoundingBox unbounded()
    {
        final double INF = 1e30;
        return new AxisAlignedBoundingBox(new Vector3Dd(-INF, -INF, -INF), new Vector3Dd(INF, INF, INF));
    }

    public static AxisAlignedBoundingBox empty()
    {
        final double INF = 1e30;
        return new AxisAlignedBoundingBox(new Vector3Dd(INF, INF, INF), new Vector3Dd(-INF, -INF, -INF));
    }

    public boolean isUnbounded()
    {
        final double THRESHOLD = 1e29;
        return min.x() <= -THRESHOLD || max.x() >= THRESHOLD
            || min.y() <= -THRESHOLD || max.y() >= THRESHOLD
            || min.z() <= -THRESHOLD || max.z() >= THRESHOLD;
    }

    public AxisAlignedBoundingBox enclosing(AxisAlignedBoundingBox other)
    {
        return new AxisAlignedBoundingBox(
            new Vector3Dd(
                min.x() < other.min.x() ? min.x() : other.min.x(),
                min.y() < other.min.y() ? min.y() : other.min.y(),
                min.z() < other.min.z() ? min.z() : other.min.z()),
            new Vector3Dd(
                max.x() > other.max.x() ? max.x() : other.max.x(),
                max.y() > other.max.y() ? max.y() : other.max.y(),
                max.z() > other.max.z() ? max.z() : other.max.z()));
    }

    public AxisAlignedBoundingBox intersection(AxisAlignedBoundingBox other)
    {
        return new AxisAlignedBoundingBox(
            new Vector3Dd(
                min.x() > other.min.x() ? min.x() : other.min.x(),
                min.y() > other.min.y() ? min.y() : other.min.y(),
                min.z() > other.min.z() ? min.z() : other.min.z()),
            new Vector3Dd(
                max.x() < other.max.x() ? max.x() : other.max.x(),
                max.y() < other.max.y() ? max.y() : other.max.y(),
                max.z() < other.max.z() ? max.z() : other.max.z()));
    }

    public AxisAlignedBoundingBox expandedBy(Vector3Dd point)
    {
        return new AxisAlignedBoundingBox(
            new Vector3Dd(
                min.x() < point.x() ? min.x() : point.x(),
                min.y() < point.y() ? min.y() : point.y(),
                min.z() < point.z() ? min.z() : point.z()),
            new Vector3Dd(
                max.x() > point.x() ? max.x() : point.x(),
                max.y() > point.y() ? max.y() : point.y(),
                max.z() > point.z() ? max.z() : point.z()));
    }

    /** Copy of the box grown on each axis by `fraction` of its extent on
    that axis, or by `minimumMargin` where that is larger. */
    public AxisAlignedBoundingBox expandedByRelativeMargin(double fraction, double minimumMargin)
    {
        double dx = (max.x() - min.x()) * fraction;
        double dy = (max.y() - min.y()) * fraction;
        double dz = (max.z() - min.z()) * fraction;
        if (dx < minimumMargin) dx = minimumMargin;
        if (dy < minimumMargin) dy = minimumMargin;
        if (dz < minimumMargin) dz = minimumMargin;
        return new AxisAlignedBoundingBox(
            new Vector3Dd(min.x() - dx, min.y() - dy, min.z() - dz),
            new Vector3Dd(max.x() + dx, max.y() + dy, max.z() + dz));
    }

    public Vector3Dd centroid()
    {
        return new Vector3Dd(
            (min.x() + max.x()) * 0.5,
            (min.y() + max.y()) * 0.5,
            (min.z() + max.z()) * 0.5);
    }

    public double extent(int axis)
    {
        if (axis == 0) return max.x() - min.x();
        if (axis == 1) return max.y() - min.y();
        return max.z() - min.z();
    }

    /** Largest of the three extents. */
    public double maxExtent()
    {
        final double dx = max.x() - min.x();
        final double dy = max.y() - min.y();
        final double dz = max.z() - min.z();
        return dx > dy ? (dx > dz ? dx : dz) : (dy > dz ? dy : dz);
    }

    /** The eight corners, x varying fastest, then y, then z:
    `(min.x, min.y, min.z)`, `(max.x, min.y, min.z)`, `(min.x, max.y, min.z)`,
    ..., `(max.x, max.y, max.z)`. `out` holds at least eight elements. */
    public void corners(Vector3Dd[] out)
    {
        out[0] = new Vector3Dd(min.x(), min.y(), min.z());
        out[1] = new Vector3Dd(max.x(), min.y(), min.z());
        out[2] = new Vector3Dd(min.x(), max.y(), min.z());
        out[3] = new Vector3Dd(max.x(), max.y(), min.z());
        out[4] = new Vector3Dd(min.x(), min.y(), max.z());
        out[5] = new Vector3Dd(max.x(), min.y(), max.z());
        out[6] = new Vector3Dd(min.x(), max.y(), max.z());
        out[7] = new Vector3Dd(max.x(), max.y(), max.z());
    }

    /** True if the boxes share no point; boxes that only touch are not
    disjoint. */
    public boolean isDisjointFrom(AxisAlignedBoundingBox other)
    {
        return
            min.x() > other.max.x() || other.min.x() > max.x() ||
            min.y() > other.max.y() || other.min.y() > max.y() ||
            min.z() > other.max.z() || other.min.z() > max.z();
    }

    /** True if the whole box lies on the back side of the plane
    `normal . p + distance = 0` (touching it counts as behind): the test of
    the corner farthest along `normal`, after F. Tampieri, "Fast Vertex
    Radiosity Update", Graphics Gems II, p 303. */
    public boolean isBehindPlane(Vector3Dd normal, double distance)
    {
        final Vector3Dd farthest = new Vector3Dd(
            normal.x() > 0.0 ? max.x() : min.x(),
            normal.y() > 0.0 ? max.y() : min.y(),
            normal.z() > 0.0 ? max.z() : min.z());
        return normal.dotProduct(farthest) + distance <= 0.0;
    }

    /** World box around the eight corners of `[lo, hi]` transformed by
    `matrix` (column vectors, as `GeometryBounds.transformed`); without a
    matrix (null), the box `[lo, hi]` itself. */
    public static AxisAlignedBoundingBox fromTransformedCorners(
        Vector3Dd lo, Vector3Dd hi, Matrix4x4d matrix)
    {
        GeometryBounds local = new GeometryBounds();
        if (!local.setFinite(lo, hi)) return unbounded();
        final GeometryBounds result = matrix != null ? local.transformed(matrix) : local;
        if (result.getKind() != GeometryBounds.Kind.Finite) return unbounded();
        return new AxisAlignedBoundingBox(result.getMinimum(), result.getMaximum());
    }

    /** Box of finite geometry bounds; any other kind (empty, unbounded,
    indeterminate, unsupported) gives the unbounded box, which is always
    conservative. */
    public static AxisAlignedBoundingBox fromGeometryBounds(GeometryBounds bounds)
    {
        if (bounds.getKind() != GeometryBounds.Kind.Finite) return unbounded();
        return new AxisAlignedBoundingBox(bounds.getMinimum(), bounds.getMaximum());
    }

    /** Slab test for ray parameters in [0, +inf). */
    public boolean intersectsRayForward(Ray ray)
    {
        return intersectsRayForward(ray, new RaySlabReciprocals(ray.getDirection()));
    }

    /** Slab test for ray parameters in [0, +inf), with the reciprocals of
    the ray direction computed beforehand. */
    public boolean intersectsRayForward(Ray ray, RaySlabReciprocals reciprocals)
    {
        final Vector3Dd origin = ray.getOrigin();
        double[] tMin = {0.0};
        double[] tMax = {1e30};

        return
            updateAxisForward(tMin, tMax, origin.x(), reciprocals.getInverseX(), reciprocals.isDegenerateX(),
                       min.x(), max.x()) &&
            updateAxisForward(tMin, tMax, origin.y(), reciprocals.getInverseY(), reciprocals.isDegenerateY(),
                       min.y(), max.y()) &&
            updateAxisForward(tMin, tMax, origin.z(), reciprocals.getInverseZ(), reciprocals.isDegenerateZ(),
                       min.z(), max.z()) &&
            tMax[0] >= 0.0;
    }

    /** cpp lambda `updateAxis` of `intersectsRayForward`. */
    private static boolean updateAxisForward(double[] tMin, double[] tMax,
        double originCoord, double invDir, boolean degenerate,
        double minCoord, double maxCoord)
    {
        if (degenerate) {
            return originCoord >= minCoord && originCoord <= maxCoord;
        }
        double nearT = (minCoord - originCoord) * invDir;
        double farT = (maxCoord - originCoord) * invDir;
        if (nearT > farT) {
            final double tmp = nearT;
            nearT = farT;
            farT = tmp;
        }
        tMin[0] = nearT > tMin[0] ? nearT : tMin[0];
        tMax[0] = farT < tMax[0] ? farT : tMax[0];
        return tMin[0] <= tMax[0];
    }

    /** Slab test for ray parameters in [0, maxT]. */
    public boolean intersectsRayBefore(Ray ray, double maxT)
    {
        final Vector3Dd origin = ray.getOrigin();
        final Vector3Dd direction = ray.getDirection();
        double[] tMin = {0.0};
        double[] tMax = {maxT};

        return
            updateAxisBefore(tMin, tMax, origin.x(), direction.x(), min.x(), max.x()) &&
            updateAxisBefore(tMin, tMax, origin.y(), direction.y(), min.y(), max.y()) &&
            updateAxisBefore(tMin, tMax, origin.z(), direction.z(), min.z(), max.z()) &&
            tMax[0] >= 0.0;
    }

    /** cpp lambda `updateAxis` of `intersectsRayBefore`. */
    private static boolean updateAxisBefore(double[] tMin, double[] tMax,
        double originCoord, double directionCoord,
        double minCoord, double maxCoord)
    {
        if (directionCoord > -1e-12 && directionCoord < 1e-12) {
            return originCoord >= minCoord && originCoord <= maxCoord;
        }
        final double invDir = 1.0 / directionCoord;
        double nearT = (minCoord - originCoord) * invDir;
        double farT = (maxCoord - originCoord) * invDir;
        if (nearT > farT) {
            final double tmp = nearT;
            nearT = farT;
            farT = tmp;
        }
        tMin[0] = nearT > tMin[0] ? nearT : tMin[0];
        tMax[0] = farT < tMax[0] ? farT : tMax[0];
        return tMin[0] <= tMax[0];
    }

    /** `nearDistance` and `farDistance` are one-element in/out holders. */
    private static boolean clipAxisSlab(
        double minimumBound, double maximumBound,
        double origin, double direction, double toleranceScale,
        double[] nearDistance, double[] farDistance)
    {
        if (direction == 0.0) {
            return !(origin < minimumBound || origin > maximumBound);
        }
        final double invDirection = 1.0 / direction;
        double entryDistance = (minimumBound - origin) * invDirection;
        double exitDistance = (maximumBound - origin) * invDirection;
        if (entryDistance > exitDistance) {
            final double tmp = entryDistance;
            entryDistance = exitDistance;
            exitDistance = tmp;
        }
        if (exitDistance < nearDistance[0]) {
            return false;
        }
        if (entryDistance > nearDistance[0]) {
            nearDistance[0] = entryDistance;
        }
        if (exitDistance < farDistance[0]) {
            farDistance[0] = exitDistance;
        }
        return nearDistance[0] <= farDistance[0] * toleranceScale;
    }

    /** Clips the ray parameter interval `[tMin[0], tMax[0]]` against the
    box, with the far end of each slab scaled by `1 + epsilon` as tolerance;
    a direction component that is exactly zero tests the origin coordinate
    against its slab instead. `tMin` and `tMax` are one-element in/out
    holders (null gives false). When the ray crosses all three slabs,
    `tMin[0]` and `tMax[0]` receive the clipped interval, and the result is
    true if that interval starts at the given `tMin[0]` and ends before the
    given `tMax[0]`, or starts after the given `tMin[0]` and before the given
    `tMax[0]`. Otherwise the result is false; a box that contains the whole
    interval gives false too, so callers use it for a segment whose start
    lies outside the box. */
    public boolean clipRaySegment(Ray ray, double[] tMin, double[] tMax, double epsilon)
    {
        if (tMin == null || tMax == null) {
            return false;
        }
        final double minimumDistance = tMin[0];
        final double maximumDistance = tMax[0];
        final double[] nearDistance = {minimumDistance};
        final double[] farDistance = {maximumDistance};
        final double toleranceScale = 1.0 + epsilon;
        final Vector3Dd origin = ray.getOrigin();
        final Vector3Dd direction = ray.getDirection();

        if (!clipAxisSlab(min.x(), max.x(), origin.x(), direction.x(), toleranceScale,
                          nearDistance, farDistance) ||
            !clipAxisSlab(min.y(), max.y(), origin.y(), direction.y(), toleranceScale,
                          nearDistance, farDistance) ||
            !clipAxisSlab(min.z(), max.z(), origin.z(), direction.z(), toleranceScale,
                          nearDistance, farDistance)) {
            return false;
        }

        tMin[0] = nearDistance[0];
        tMax[0] = farDistance[0];
        if (nearDistance[0] == minimumDistance) {
            return farDistance[0] < maximumDistance;
        }
        return nearDistance[0] < maximumDistance;
    }

    public boolean containsPointWithTolerance(Vector3Dd point, double tolerance)
    {
        return
            point.x() >= min.x() - tolerance &&
            point.x() <= max.x() + tolerance &&
            point.y() >= min.y() - tolerance &&
            point.y() <= max.y() + tolerance &&
            point.z() >= min.z() - tolerance &&
            point.z() <= max.z() + tolerance;
    }
}

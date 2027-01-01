package vsdk.toolkit.environment.geometry.elements;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.CoordinateSystem;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.SurfaceShadingPoint;
import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.environment.geometry.elements.RayHitFlag;

/**
Hit record structure, returned by ray-object intersection routines and
used as a parameter for BSDF/EDF queries.
*/
public class RpkRayHit {
    private Vector3Dd point; // Intersection point
    private Patch patch; // Patch that was hit
    private Vector3Dd geometricNormal;
    private PhongMaterial material; // Material of hit surface
    // Shading frame (Z = shading normal: hit->shadingFrame.getZAxis() == hit->normal)
    private CoordinateSystem shadingFrame;
    private Vector2Dd uvParameters; // Bi-linear / barycentric parameters of hit
    // Flags indicating which of the above fields have been filled in
    private int flags;

    public RpkRayHit() {
        point = new Vector3Dd();
        patch = null;
        geometricNormal = new Vector3Dd();
        material = null;
        shadingFrame = new CoordinateSystem();
        uvParameters = new Vector2Dd();
        flags = 0;
    }

    /**
    Checks whether or not the hit record is properly initialised, that
    means that at least patch or geometry plus point, geometricNormal, material
    and distance are initialised. Returns TRUE if the structure is properly
    initialised and FALSE if not.
    */
    private boolean hitInitialised() {
        return (((flags & RayHitFlag.PATCH) != 0) || ((flags & RayHitFlag.GEOMETRY) != 0))
            && ((flags & RayHitFlag.POINT) != 0)
            && ((flags & RayHitFlag.GEOMETRIC_NORMAL) != 0)
            && ((flags & RayHitFlag.MATERIAL) != 0)
            && ((flags & RayHitFlag.DISTANCE) != 0);
    }

    /**
    Fills in (u,v) parameters of hit point on the hit patch, computing it if not
    computed before. Returns FALSE if the (u,v) parameters could not be determined.
    */
    private boolean computeUv(Vector2Dd inUv) {
        if ((flags & RayHitFlag.UV) != 0) {
            inUv.setX(uvParameters.x());
            inUv.setY(uvParameters.y());
            return true;
        }

        if (((flags & RayHitFlag.PATCH) != 0) && ((flags & RayHitFlag.POINT) != 0) && patch != null) {
            double[] u = new double[] {0.0};
            double[] v = new double[] {0.0};
            patch.uv(point, u, v);
            uvParameters.setX(u[0]);
            uvParameters.setY(v[0]);
            inUv.setX(uvParameters.x());
            inUv.setY(uvParameters.y());
            flags |= RayHitFlag.UV;
            return true;
        }

        return false;
    }

    /**
    Computes shading frame at hit point. Z is the shading normal. Returns FALSE
    if the shading frame could not be determined.
    If X and Y are null pointers, only the shading normal is returned in Z
    possibly avoiding computations of the X and Y axis.
    */
    private boolean pointShadingFrame(Vector3Dd[] inX, Vector3Dd[] inY, Vector3Dd[] inZ, double epsilon) {
        if (!hitInitialised()) {
            Logger.reportMessage(this, Logger.WARNING, "pointShadingFrame", "uninitialised hit structure");
            return false;
        }

        if (!computeUv(uvParameters) || patch == null) {
            return false;
        }

        Vector3Dd[] x = inX != null ? inX : new Vector3Dd[1];
        Vector3Dd[] y = inY != null ? inY : new Vector3Dd[1];
        Vector3Dd[] z = inZ != null ? inZ : new Vector3Dd[1];
        patch.interpolatedFrameAtUv(uvParameters.x(), uvParameters.y(), x, y, z, epsilon);
        return true;
    }

    /**
    Initialises a hit record. Either patch or geometry shall be non-null. Returns
    TRUE if the structure is properly initialised and FALSE if not.
    This routine can be used in order to construct BSDF queries at other positions
    than hit positions returned by ray intersection routines.
    */
    public boolean init(Patch inPatch, Vector3Dd inPoint, Vector3Dd inGeometryNormal, PhongMaterial inMaterial) {
        flags = 0;
        patch = inPatch;
        if (inPatch != null) {
            flags |= RayHitFlag.PATCH;
        }

        if (inPoint != null) {
            point = inPoint;
            flags |= RayHitFlag.POINT;
        }

        if (inGeometryNormal != null) {
            geometricNormal = inGeometryNormal;
            flags |= RayHitFlag.GEOMETRIC_NORMAL;
        }

        material = inMaterial;
        flags |= RayHitFlag.MATERIAL;
        flags |= RayHitFlag.DISTANCE;

        Vector3Dd localNormal = new Vector3Dd(0.0, 0.0, 0.0);
        shadingFrame.setXAxis(localNormal);
        shadingFrame.setYAxis(localNormal);
        shadingFrame.setZAxis(localNormal);
        uvParameters.setX(0.0);
        uvParameters.setY(0.0);

        return hitInitialised();
    }

    /**
    Fills in shading normal (Z axis of shading frame) only, avoiding computation
    of shading X and Y axis if possible (inNormal is a one-element output
    holder).
    */
    public boolean shadingNormal(Vector3Dd[] inNormal, double epsilon) {
        if (((flags & RayHitFlag.SHADING_FRAME) != 0) || ((flags & RayHitFlag.NORMAL) != 0)) {
            inNormal[0] = shadingFrame.getZAxis();
            return true;
        }

        Vector3Dd[] localNormal = {shadingFrame.getZAxis()};
        if (!pointShadingFrame(null, null, localNormal, epsilon)) {
            return false;
        }

        flags |= RayHitFlag.NORMAL;
        shadingFrame.setZAxis(localNormal[0]);
        inNormal[0] = shadingFrame.getZAxis();
        return true;
    }

    /**
    Fills in shading frame: Z is the shading normal.
    */
    public boolean setShadingFrame(CoordinateSystem frame, double epsilon) {
        if ((flags & RayHitFlag.SHADING_FRAME) != 0) {
            frame.setXAxis(shadingFrame.getXAxis());
            frame.setYAxis(shadingFrame.getYAxis());
            frame.setZAxis(shadingFrame.getZAxis());
            return true;
        }

        Vector3Dd[] shadingX = {shadingFrame.getXAxis()};
        Vector3Dd[] shadingY = {shadingFrame.getYAxis()};
        Vector3Dd[] shadingZ = {shadingFrame.getZAxis()};

        if (!pointShadingFrame(shadingX, shadingY, shadingZ, epsilon)) {
            return false;
        }

        shadingFrame.setXAxis(shadingX[0]);
        shadingFrame.setYAxis(shadingY[0]);
        shadingFrame.setZAxis(shadingZ[0]);
        flags |= RayHitFlag.SHADING_FRAME | RayHitFlag.NORMAL;

        frame.setXAxis(shadingFrame.getXAxis());
        frame.setYAxis(shadingFrame.getYAxis());
        frame.setZAxis(shadingFrame.getZAxis());
        return true;
    }

    public Patch getPatch() {
        return patch;
    }

    public void setPatch(Patch inPatch) {
        patch = inPatch;
    }

    public Vector3Dd getPoint() {
        return point;
    }

    public void setPoint(Vector3Dd position) {
        point = position;
    }

    public void setGeometricNormal(Vector3Dd inNormal) {
        geometricNormal = inNormal;
    }

    public void setMaterial(PhongMaterial inMaterial) {
        material = inMaterial;
    }

    public Vector2Dd getUvParameters() {
        return uvParameters;
    }

    /**
    Sets the (u,v) parameters of the hit and marks them as known. Everything
    derived from (u,v) and cached in the record, the interpolated shading normal
    and frame, is invalidated, so that a record
    reused for several samples on one patch evaluates each sample at its own
    (u,v) and not at the first one.
    */
    public void setUv(double inU, double inV) {
        uvParameters.setX(inU);
        uvParameters.setY(inV);
        flags = (flags | RayHitFlag.UV)
            & ~(RayHitFlag.NORMAL | RayHitFlag.SHADING_FRAME);
    }

    public void setUv(Vector2Dd inUv) {
        setUv(inUv.x(), inUv.y());
    }

    public int getFlags() {
        return flags;
    }

    public void setFlags(int inFlags) {
        flags = inFlags;
    }

    public Vector3Dd getNormal() {
        return shadingFrame.getZAxis();
    }

    public void setNormal(Vector3Dd n) {
        shadingFrame.setZAxis(n);
    }

    public CoordinateSystem getShadingFrame() {
        return shadingFrame;
    }

    public PhongMaterial getMaterial() {
        return material;
    }

    public Vector3Dd getGeometricNormal() {
        return geometricNormal;
    }

    public void setShadingFrame(Vector3Dd inX, Vector3Dd inY, Vector3Dd inZ) {
        shadingFrame.setXAxis(inX);
        shadingFrame.setYAxis(inY);
        shadingFrame.setZAxis(inZ);
    }

    /**
    Plain member-wise copy, equivalent to the C++ port's structure assignment
    (*hitStore = hit). Fields not marked as filled in by the flags are copied
    as-is and remain meaningless, just as in the C++ version; readers must
    check the flags (or use the shadingNormal accessor, which
    compute missing data on demand).
    */
    public void copyFrom(RpkRayHit other) {
        if (other == null) {
            return;
        }

        point = other.point;
        patch = other.patch;
        geometricNormal = other.geometricNormal;
        material = other.material;
        shadingFrame.setXAxis(other.shadingFrame.getXAxis());
        shadingFrame.setYAxis(other.shadingFrame.getYAxis());
        shadingFrame.setZAxis(other.shadingFrame.getZAxis());
        uvParameters.setX(other.uvParameters.x());
        uvParameters.setY(other.uvParameters.y());
        flags = other.flags;
    }

    /**
    What the material functions read about the hit point: the shading normal (no
    texture coordinate: textures are not supported). ok[0], when ok is not null,
    tells whether the normal could be determined.
    */
    public SurfaceShadingPoint shadingPoint(boolean[] ok, double epsilon) {
        Vector3Dd[] normal = {new Vector3Dd()};

        final boolean normalKnown = shadingNormal(normal, epsilon);
        if (!normalKnown) {
            normal[0] = new Vector3Dd(0.0, 0.0, 1.0);
        }

        if (ok != null) {
            ok[0] = normalKnown;
        }

        return new SurfaceShadingPoint(normal[0], normalKnown, new Vector3Dd(0.0, 0.0, 0.0), false);
    }
}

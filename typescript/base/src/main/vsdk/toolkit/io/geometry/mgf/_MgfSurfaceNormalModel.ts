import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";

/**
The kinds of surfaces of _MgfSurfaceNormalModel
*/
enum _MgfSurfaceNormalModelKind {
    /** Lamina on the plane z = 0: the faces looking to +Z, no normals */
    FLAT_LAMINA,
    /** Sphere centered at the origin: every face, radial normals */
    SPHERE,
    /** Lamina of a cone (or cylinder) along +Z, from radius
    `bottomRadius` at z = 0 to radius `topRadius` at z = `height`:
    the faces looking away from the axis */
    CONE_LAMINA,
    /** Torus around the Z axis, of major radius `majorRadius` */
    TORUS,
}

/**
Vertex normals of the patches of a MGF primitive, in the local frame of the
VITRAL primitive that tessellates it, and the choice of the faces of its
boundary representation that become patches.
The normals are the ones the classic MGF tessellation gave (the one of the
MGF parser library, where spheres and tori were expanded into cones whose
end normals were "warped"): the exact normal of the curved surface at each
vertex for spheres and tori, the normal of the cone for cones and cylinders
(constant along each generatrix, and the axis at the apex), and none for
planar primitives.
Open primitives (cones, cylinders and rings) are exported by VITRAL as
laminas: two coincident sheets of faces with opposite orientations. Only
the faces of the sheet oriented as the MGF surface become patches.
*/
export class _MgfSurfaceNormalModel {
    private readonly kind: _MgfSurfaceNormalModelKind;
    private readonly bottomRadius: number;
    private readonly topRadius: number;
    private readonly height: number;
    private readonly majorRadius: number;

    private constructor(
        kind: _MgfSurfaceNormalModelKind,
        bottomRadius: number,
        topRadius: number,
        height: number,
        majorRadius: number,
    ) {
        this.kind = kind;
        this.bottomRadius = bottomRadius;
        this.topRadius = topRadius;
        this.height = height;
        this.majorRadius = majorRadius;
    }

    public static flatLamina(): _MgfSurfaceNormalModel {
        return new _MgfSurfaceNormalModel(_MgfSurfaceNormalModelKind.FLAT_LAMINA, 0.0, 0.0, 0.0, 0.0);
    }

    public static sphere(): _MgfSurfaceNormalModel {
        return new _MgfSurfaceNormalModel(_MgfSurfaceNormalModelKind.SPHERE, 0.0, 0.0, 0.0, 0.0);
    }

    public static coneLamina(bottomRadius: number, topRadius: number, height: number): _MgfSurfaceNormalModel {
        return new _MgfSurfaceNormalModel(_MgfSurfaceNormalModelKind.CONE_LAMINA, bottomRadius, topRadius, height, 0.0);
    }

    public static torus(majorRadius: number): _MgfSurfaceNormalModel {
        return new _MgfSurfaceNormalModel(_MgfSurfaceNormalModelKind.TORUS, 0.0, 0.0, 0.0, majorRadius);
    }

    /**
    @return true if the patches get vertex normals
    */
    public hasVertexNormals(): boolean {
        return (
            this.kind === _MgfSurfaceNormalModelKind.SPHERE ||
            this.kind === _MgfSurfaceNormalModelKind.CONE_LAMINA ||
            this.kind === _MgfSurfaceNormalModelKind.TORUS
        );
    }

    /**
    @param localPoint a vertex of the tessellation, in the local frame
    @return the (outwards, not necessarily unit) normal of the surface at the
    vertex, in the local frame
    */
    public vertexNormal(localPoint: Vector3Dd, epsilon: number): Vector3Dd {
        const radial = Math.sqrt(localPoint.x() * localPoint.x() + localPoint.y() * localPoint.y());
        switch (this.kind) {
            case _MgfSurfaceNormalModelKind.SPHERE:
                return localPoint;
            case _MgfSurfaceNormalModelKind.CONE_LAMINA:
                if (radial <= epsilon * (this.bottomRadius + this.topRadius)) {
                    // The apex: the classic tessellation gives it the axis
                    return new Vector3Dd(0.0, 0.0, 1.0);
                }
                // Radial direction, raised by the slope of the generatrix
                return new Vector3Dd(
                    localPoint.x() / radial,
                    localPoint.y() / radial,
                    (this.bottomRadius - this.topRadius) / this.height,
                );
            case _MgfSurfaceNormalModelKind.TORUS:
                if (radial <= 0.0) {
                    return new Vector3Dd(0.0, 0.0, 0.0);
                }
                // From the closest point of the core circle
                return new Vector3Dd(
                    localPoint.x() - (this.majorRadius * localPoint.x()) / radial,
                    localPoint.y() - (this.majorRadius * localPoint.y()) / radial,
                    localPoint.z(),
                );
            default:
                return new Vector3Dd(0.0, 0.0, 0.0);
        }
    }

    /**
    @param localCentroid centroid of a face of the boundary representation
    @param localFaceNormal normal of the face (following its loop)
    @return true if the face becomes a patch
    */
    public selectsFace(localCentroid: Vector3Dd, localFaceNormal: Vector3Dd, epsilon: number): boolean {
        switch (this.kind) {
            case _MgfSurfaceNormalModelKind.FLAT_LAMINA:
                return localFaceNormal.z() > 0.0;
            case _MgfSurfaceNormalModelKind.CONE_LAMINA:
                return localFaceNormal.dotProduct(this.vertexNormal(localCentroid, epsilon)) > 0.0;
            default:
                return true;
        }
    }
}

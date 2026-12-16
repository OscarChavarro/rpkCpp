import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
import type { PolyhedralBoundedSolid } from "../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { MgfError } from "./MgfError.js";
import { _MgfEntity } from "./_MgfEntity.js";
import { _MgfEntityControl } from "./_MgfEntityControl.js";
import type { _MgfReaderState } from "./_MgfReaderState.js";
import type { _MgfSurfaceNormalModel } from "./_MgfSurfaceNormalModel.js";
import { _MgfTessellationMath } from "./_MgfTessellationMath.js";

/**
Turns the faces of a VITRAL boundary representation, built in the local
frame of a primitive, into MGF faces: for each face, its vertices are
defined (`v`, `p` and, if any, `n` entities, with the values written as the
MGF tessellators always did) and a `f` entity references them. So the faces
go through the same path as the faces of the file: the current transform,
the current material and its sidedness (two sided materials get twin
patches), and the grouping of the primitive in one surface.
Every face gets its own vertices, as with the classic tessellation, where
each `v` entity redefined in it gave a new vertex.
The local frame is given by an origin and three orthonormal axes u, v, w
(right handed), all in MGF coordinates: the local point (x, y, z) is
origin + x * u + y * v + z * w. A reversed emitter turns the surfaces
inside out (MGF primitives with negative radii): it reverses the order of
the vertices of the faces and the vertex normals.
*/
export class _MgfBoundaryFaceEmitter {
    // Vertices of a primitive's face, a prism's base included
    public static readonly MAXIMUM_FACE_VERTICES = 1022;
    private readonly origin: Vector3Dd;
    private readonly u: Vector3Dd;
    private readonly v: Vector3Dd;
    private readonly w: Vector3Dd;
    private readonly reversed: boolean;

    public constructor(origin: Vector3Dd, u: Vector3Dd, v: Vector3Dd, w: Vector3Dd, reversed: boolean) {
        this.origin = origin;
        this.u = u;
        this.v = v;
        this.w = w;
        this.reversed = reversed;
    }

    public toMgfPoint(localPoint: Vector3Dd): Vector3Dd {
        return new Vector3Dd(
            this.origin.x() + localPoint.x() * this.u.x() + localPoint.y() * this.v.x() + localPoint.z() * this.w.x(),
            this.origin.y() + localPoint.x() * this.u.y() + localPoint.y() * this.v.y() + localPoint.z() * this.w.y(),
            this.origin.z() + localPoint.x() * this.u.z() + localPoint.y() * this.v.z() + localPoint.z() * this.w.z(),
        );
    }

    public toMgfDirection(localDirection: Vector3Dd): Vector3Dd {
        return new Vector3Dd(
            localDirection.x() * this.u.x() + localDirection.y() * this.v.x() + localDirection.z() * this.w.x(),
            localDirection.x() * this.u.y() + localDirection.y() * this.v.y() + localDirection.z() * this.w.y(),
            localDirection.x() * this.u.z() + localDirection.y() * this.v.z() + localDirection.z() * this.w.z(),
        );
    }

    /**
    Emits a face.
    @param numberOfVertices number of vertices of the face
    @param localPoints its vertices in the local frame, counterclockwise seen
    from the outside of the (not reversed) surface
    @param mgfNormals vertex normals in MGF coordinates (oriented as the not
    reversed surface; a null vector for none), or null for no normals
    @return the MGF error code
    */
    public emitFace(
        numberOfVertices: number,
        localPoints: Vector3Dd[],
        mgfNormals: Vector3Dd[] | null,
        state: _MgfReaderState,
    ): number {
        if (numberOfVertices < 3 || numberOfVertices > _MgfBoundaryFaceEmitter.MAXIMUM_FACE_VERTICES) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        // Entities "v _bvI =", "p x y z", "n x y z" and "f _bv0 _bv1 ..."
        const vertexEntity = new ArrayList<string>();
        vertexEntity.add(_MgfEntity.name(_MgfEntity.VERTEX));
        vertexEntity.add("");
        vertexEntity.add("=");
        const pointEntity = new ArrayList<string>();
        pointEntity.add(_MgfEntity.name(_MgfEntity.MGF_POINT));
        const normalEntity = new ArrayList<string>();
        normalEntity.add(_MgfEntity.name(_MgfEntity.MGF_NORMAL));
        for (let i = 0; i < 3; i++) {
            pointEntity.add("");
            normalEntity.add("");
        }
        const faceEntity = new ArrayList<string>(numberOfVertices + 1);
        faceEntity.add(_MgfEntity.name(_MgfEntity.FACE));
        for (let i = 0; i < numberOfVertices; i++) {
            // The vertices of a reversed face are taken backwards
            const k = this.reversed ? numberOfVertices - 1 - i : i;
            const name = "_bv" + i;
            vertexEntity.set(1, name);
            let errorCode = _MgfEntityControl.mgfHandle(vertexEntity, state);
            if (errorCode !== MgfError.MGF_OK) {
                return errorCode;
            }
            const point = this.toMgfPoint(localPoints[k]!);
            pointEntity.set(1, _MgfTessellationMath.formatFloat(point.x()));
            pointEntity.set(2, _MgfTessellationMath.formatFloat(point.y()));
            pointEntity.set(3, _MgfTessellationMath.formatFloat(point.z()));
            errorCode = _MgfEntityControl.mgfHandle(pointEntity, state);
            if (errorCode !== MgfError.MGF_OK) {
                return errorCode;
            }
            if (mgfNormals !== null && !_MgfTessellationMath.isNull(mgfNormals[k]!, 0.0)) {
                const sign = this.reversed ? -1.0 : 1.0;
                normalEntity.set(1, _MgfTessellationMath.formatFloat(sign * mgfNormals[k]!.x()));
                normalEntity.set(2, _MgfTessellationMath.formatFloat(sign * mgfNormals[k]!.y()));
                normalEntity.set(3, _MgfTessellationMath.formatFloat(sign * mgfNormals[k]!.z()));
                errorCode = _MgfEntityControl.mgfHandle(normalEntity, state);
                if (errorCode !== MgfError.MGF_OK) {
                    return errorCode;
                }
            }
            faceEntity.add(name);
        }
        return _MgfEntityControl.mgfHandle(faceEntity, state);
    }

    /**
    Collects the vertices of the outer loop of face number `faceIndex` of
    `solid` (in the list of faces), in their order.
    @return the number of vertices (at most `maximumVertices`), or -1 if the
    face has holes or more vertices
    */
    public static faceVertices(
        solid: PolyhedralBoundedSolid,
        faceIndex: number,
        localPoints: Vector3Dd[],
        maximumVertices: number,
    ): number {
        const face = solid.getPolygonsList().get(faceIndex)!;
        if (face.boundariesList.size() !== 1) {
            return -1;
        }
        const start = face.boundariesList.get(0)!.boundaryStartHalfEdge!;
        let he = start;
        let count = 0;
        do {
            if (count >= maximumVertices) {
                return -1;
            }
            localPoints[count++] = he.startingVertex.position;
            he = he.next()!;
        } while (he !== start);
        return count;
    }

    /**
    @return the normal (Newell's method, not normalized) of a polygon
    */
    public static polygonNormal(numberOfVertices: number, points: Vector3Dd[]): Vector3Dd {
        let x = 0.0;
        let y = 0.0;
        let z = 0.0;
        for (let i = 0; i < numberOfVertices; i++) {
            const a = points[i]!;
            const b = points[(i + 1) % numberOfVertices]!;
            x += (a.y() - b.y()) * (a.z() + b.z());
            y += (a.z() - b.z()) * (a.x() + b.x());
            z += (a.x() - b.x()) * (a.y() + b.y());
        }
        return new Vector3Dd(x, y, z);
    }

    /**
    @return the area of the faces of `solid` that emitSolid emits with
    `model` (in the units of the solid: the frame of the emitter does not
    change areas)
    */
    public static emittedArea(solid: PolyhedralBoundedSolid, model: _MgfSurfaceNormalModel, epsilon: number): number {
        const points: Vector3Dd[] = [];
        let area = 0.0;
        for (let i = 0; i < solid.getPolygonsList().size(); i++) {
            const numberOfVertices = _MgfBoundaryFaceEmitter.faceVertices(
                solid,
                i,
                points,
                _MgfBoundaryFaceEmitter.MAXIMUM_FACE_VERTICES,
            );
            if (numberOfVertices < 3) {
                continue;
            }
            let centroid = new Vector3Dd(0.0, 0.0, 0.0);
            for (let k = 0; k < numberOfVertices; k++) {
                centroid = centroid.add(points[k]!);
            }
            centroid = centroid.multiply(1.0 / numberOfVertices);
            const normal = _MgfBoundaryFaceEmitter.polygonNormal(numberOfVertices, points);
            if (model.selectsFace(centroid, normal, epsilon)) {
                // Newell's normal is twice the area
                area += 0.5 * normal.length();
            }
        }
        return area;
    }

    /**
    Emits the faces of `solid` selected by `model`, with the vertex normals
    it gives.
    @return the MGF error code
    */
    public emitSolid(
        solid: PolyhedralBoundedSolid,
        model: _MgfSurfaceNormalModel,
        state: _MgfReaderState,
        epsilon: number,
    ): number {
        const points: Vector3Dd[] = [];
        const normals: Vector3Dd[] = [];
        for (let i = 0; i < solid.getPolygonsList().size(); i++) {
            const numberOfVertices = _MgfBoundaryFaceEmitter.faceVertices(
                solid,
                i,
                points,
                _MgfBoundaryFaceEmitter.MAXIMUM_FACE_VERTICES,
            );
            if (numberOfVertices < 3) {
                return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
            }
            let centroid = new Vector3Dd(0.0, 0.0, 0.0);
            for (let k = 0; k < numberOfVertices; k++) {
                centroid = centroid.add(points[k]!);
            }
            centroid = centroid.multiply(1.0 / numberOfVertices);
            if (
                !model.selectsFace(centroid, _MgfBoundaryFaceEmitter.polygonNormal(numberOfVertices, points), epsilon)
            ) {
                continue;
            }
            let faceNormals: Vector3Dd[] | null = null;
            if (model.hasVertexNormals()) {
                for (let k = 0; k < numberOfVertices; k++) {
                    normals[k] = this.toMgfDirection(model.vertexNormal(points[k]!, epsilon));
                }
                faceNormals = normals;
            }
            const errorCode = this.emitFace(numberOfVertices, points, faceNormals, state);
            if (errorCode !== MgfError.MGF_OK) {
                return errorCode;
            }
        }
        return MgfError.MGF_OK;
    }
}

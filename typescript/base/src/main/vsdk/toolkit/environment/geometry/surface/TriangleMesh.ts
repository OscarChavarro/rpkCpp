import { CLONEABLE, type Cloneable } from "../../../../../java/lang/Cloneable.js";
import type { ArrayAllocator } from "../../../common/memoryManagement/ArrayAllocator.js";
import { HeapArrayAllocator } from "../../../common/memoryManagement/HeapArrayAllocator.js";
import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
import type { Image } from "../../../media/Image.js";
import type { SimpleMaterial } from "../../material/SimpleMaterial.js";
import { Ray } from "../element/Ray.js";
import { RayHit } from "../element/RayHit.js";
import type { RayQueryWorkspace } from "../RayQueryWorkspace.js";
import { Triangle } from "../element/Triangle.js";
import type { Vertex } from "../element/Vertex.js";
import { Intersection } from "../element/Intersection.js";
import { Surface } from "./Surface.js";
import { RayBoundary } from "../element/RayBoundary.js";
import { RayCrossing } from "../element/RayCrossing.js";
import { RayCrossingKind } from "../element/RayCrossingKind.js";
import { RayCrossingQuery } from "../element/RayCrossingQuery.js";
import type { RayCrossingSink } from "../element/RayCrossingSink.js";
import { RayCrossingSupport } from "../element/RayCrossingSupport.js";
import { RayFirstHitStatus } from "../element/RayFirstHitStatus.js";
import type { GeometryBounds } from "../element/GeometryBounds.js";
import type { Geometry } from "../Geometry.js";
import type { InfinitePlane } from "./InfinitePlane.js";
import { VSDK } from "../../../common/VSDK.js";
import { ArrayListOfDoubles } from "../../../common/dataStructures/ArrayListOfDoubles.js";
import { ArrayListOfInts } from "../../../common/dataStructures/ArrayListOfInts.js";
import { Double } from "../../../../../java/lang/Double.js";
import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { JavaArray } from "../../../../../java/lang/JavaArray.js";
import { IndexOutOfBoundsException } from "../../../../../java/lang/IndexOutOfBoundsException.js";
import { NullPointerException } from "../../../../../java/lang/NullPointerException.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { TriangleMeshGroup } from "./TriangleMeshGroup.js";
import { TriangleAccelerationStructure } from "../boundingVolumeHierarchy/TriangleAccelerationStructure.js";
import { TriangleMeshAccelerationMethod } from "../boundingVolumeHierarchy/TriangleMeshAccelerationMethod.js";
// Installs `TriangleAccelerationStructure.create` for WALD2007_BINNED_SAH.
import "../boundingVolumeHierarchy/BinnedSahTriangleHierarchy.js";
import "../boundingVolumeHierarchy/GridTriangleHierarchy.js";

/**
This class represents a "basic" triangle mesh. Its model is based in a set
of vertexes and triangles (the edges are not store explicitly, and there
can not be an edge not forming part of a triangle).

This basic triangle mesh model can be associated with one and only one
material (this could change in future), but can have multiple textures,
and each texture can be mapped to a different set of triangles.

As every model class or `Entity` in VSDK, this class only can represent
(store in memory) the mesh model. It doesn't provide persistence or rendering
functionality, as this could be found at `io` and `render` packages.
Nevertheles, this class will be highly coupled with both of those, so
making any change here will impact highly that code.

This class does not ensure nor impose data integrity, and this will be the
sole responsability of the cooperating utilities and applications.

Java's `double[]` / `int[]` arrays are `Float64Array` / `Int32Array` here and
`ArrayList<ArrayList<Integer>>` is `number[][]`. Element accesses outside the
ray intersection loop go through `JavaArray`, so null arrays and out of range
indexes throw as in Java; the intersection itself (`doIntersectionInternal`,
`interpolateTriangleData`) indexes the arrays directly, as it only runs on
the triangles the acceleration structure or the brute force loop return.

\todo  Document more this class (include samples and data structure diagrams)
\todo  Generalize the material usage model, to conform similarly to current
      texture usage (i.e. allow multiple materials per mesh)
\todo  Make sure this is always using good names with complete words on it
      (rename methods and attributes)
\todo  Extend the model to allow dangling edges
*/
export class TriangleMesh extends Surface<Ray, RayHit> implements Cloneable {
    // Java `implements Cloneable`, as a run-time marker
    public static readonly [CLONEABLE] = true;

    //= Class attributes ========================================================

    // Basic mesh data model
    private name: string = "default";

    /**
     * Whether raster renderers must draw both windings of this surface.
     * MIT .ray scenes use two-sided triangle intersection, so their imported
     * meshes set this flag to keep the GPU result consistent with raytracing.
     */
    private doubleSided: boolean;

    // Consecutive triads of x/y/z point coordinates
    private vertexPositions: Float64Array | null;

    // Consecutive triads of nx/ny/nz vertex normal coordinates
    private vertexNormals: Float64Array | null;

    // Consecutive triads of nx/ny/nz vertex binormal coordinates (can be null)
    private vertexBinormals: Float64Array | null;

    // Consecutive triads of nx/ny/nz vertex tangent coordinates (can be null)
    private vertexTangents: Float64Array | null;

    // Consecutive triads of r/g/b vertex color components (can be null)
    private vertexColors: Float64Array | null;

    // Consecutive values of boolean. If true, then vertex is selected.
    private vertexSelections: boolean[] | null;

    // Consecutive pairs of u/v vertex texture coordinates (can be null)
    private vertexUvs: Float64Array | null;

    private incidentTrianglesPerVertexArray: number[][] | null;

    /// Consecutive triads of p0/p1/p2 indices into the vertex arrays
    private triangleIndexes: Int32Array | null;
    /// Consecutive triads of nx/ny/nz for normal vectors, one per triangle
    private triangleNormals: Float64Array | null;

    // Auxiliary components for data model
    private materials: SimpleMaterial[] | null = null;
    private textures: Image[] | null = null;

    /**
    textureRanges is a 2D array which contents mappings between the
    `triangles` and `textures` sets. Each pair
    <textureRanges[i][0], textureRanges[i][1]> means that the triangles
    from textureRanges[i-1][0] to textureRanges[i][0] (from triangle 0
    when i = 0), are associated with the texture textureRanges[i][1]-1
    (or no texture for unspecified range or when textureRanges[i][1]
    contains a value out of textures array bounds or a value of 0).
    */
    private textureRanges: number[][] | null = null;

    /**
    materialRanges is a 2D array which contents mappings between the
    `triangles` and `materials` sets. Each pair
    <materialRanges[i][0], materialRanges[i][1]> means that the triangles
    from materialRanges[i-1][0] to materialRanges[i][0] (from triangle 0
    when i = 0), are associated with the material materialRanges[i][1]
    (or no material for unspecified range or when materialRanges[i][1]
    contains a value out of materials array bounds).
    */
    private materialRanges: number[][] | null = null;

    // Auxiliary data structures for storage of parcial results and
    // preprocessing
    // Optional ray acceleration structure, see prepareAccelerationStructure
    private accelerationStructure: TriangleAccelerationStructure | null = null;
    // Allocates the vertex and triangle arrays and, through the structures
    // built by `prepareAccelerationStructure`, their arrays (null: the heap)
    private arrayAllocator: ArrayAllocator | null = null;

    //= Basic class management methods ==========================================

    public constructor() {
        super();
        this.doubleSided = false;
        this.vertexPositions = null;
        this.vertexNormals = null;
        this.vertexBinormals = null;
        this.vertexTangents = null;
        this.vertexColors = null;
        this.vertexUvs = null;
        this.vertexSelections = null;
        this.triangleIndexes = null;
        this.triangleNormals = null;
        this.incidentTrianglesPerVertexArray = null;
    }

    public isDoubleSided(): boolean {
        return this.doubleSided;
    }

    public setDoubleSided(doubleSided: boolean): void {
        this.doubleSided = doubleSided;
    }

    private cloneDoubleArray(input: Float64Array | null): Float64Array | null {
        let out: Float64Array | null = null;

        if (input !== null) {
            out = this.getArrayAllocator().allocateFloat64(input.length);
            let i: number;
            for (i = 0; i < input.length; i++) {
                out[i] = input[i]!;
            }
        }

        return out;
    }

    private cloneBooleanArray(input: boolean[] | null): boolean[] | null {
        let out: boolean[] | null = null;

        if (input !== null) {
            out = new Array<boolean>(input.length);
            let i: number;
            for (i = 0; i < input.length; i++) {
                out[i] = input[i]!;
            }
        }

        return out;
    }

    private cloneIntArray(input: Int32Array | null): Int32Array | null {
        let out: Int32Array | null = null;

        if (input !== null) {
            out = this.getArrayAllocator().allocateInt32(input.length);
            let i: number;
            for (i = 0; i < input.length; i++) {
                out[i] = input[i]!;
            }
        }

        return out;
    }

    /**
    \todo  copy full structure!
    @return a new TriangleMesh containing an exact copy of the original
    */
    public override clone(): TriangleMesh {
        super.clone();
        const other = new TriangleMesh();

        other.name = this.name;
        other.doubleSided = this.doubleSided;
        other.vertexPositions = this.cloneDoubleArray(this.vertexPositions);
        other.vertexPositions = this.cloneDoubleArray(this.vertexPositions);
        other.vertexNormals = this.cloneDoubleArray(this.vertexNormals);
        other.vertexBinormals = this.cloneDoubleArray(this.vertexBinormals);
        other.vertexTangents = this.cloneDoubleArray(this.vertexTangents);
        other.vertexColors = this.cloneDoubleArray(this.vertexColors);
        other.vertexUvs = this.cloneDoubleArray(this.vertexUvs);
        other.triangleNormals = this.cloneDoubleArray(this.triangleNormals);

        other.vertexSelections = this.cloneBooleanArray(this.vertexSelections);
        other.triangleIndexes = this.cloneIntArray(this.triangleIndexes);
        other.accelerationStructure = this.accelerationStructure !== null ? this.accelerationStructure.copy() : null;

        // Pending!
        other.incidentTrianglesPerVertexArray = null;
        other.materials = null;
        other.textures = null;
        other.textureRanges = null;
        other.materialRanges = null;

        return other;
    }

    /** Mathematical copy; scene-owned materials and textures are not copied. */
    public override copyGeometry(): Geometry | null {
        // cpp copy-constructs and clears materials, textures and both range
        // tables; Java clone() already leaves those unset.
        return this.clone();
    }

    public getVertexPositionsView(): Float64Array | null {
        return this.vertexPositions;
    }

    public getTriangleIndexesView(): Int32Array | null {
        return this.triangleIndexes;
    }

    public getTriangleNormalsView(): Float64Array | null {
        return this.triangleNormals;
    }

    public override getBounds(result: GeometryBounds): void {
        const triangleIndexes = this.triangleIndexes ?? new Int32Array(0);
        const vertexPositions = this.vertexPositions ?? new Float64Array(0);
        if (triangleIndexes.length % 3 !== 0 || vertexPositions.length % 3 !== 0) {
            result.setIndeterminate();
            return;
        }
        if (this.getNumTriangles() === 0) {
            result.setEmpty();
            return;
        }
        let minimum = new Vector3Dd(),
            maximum = new Vector3Dd();
        let first = true;
        for (let i = 0; i < triangleIndexes.length; ++i) {
            const index = triangleIndexes[i]!;
            if (index < 0 || index >= this.getNumVertices()) {
                result.setIndeterminate();
                return;
            }
            const x = vertexPositions[index * 3]!,
                y = vertexPositions[index * 3 + 1]!;
            const z = vertexPositions[index * 3 + 2]!;
            if (!Double.isFinite(x) || !Double.isFinite(y) || !Double.isFinite(z)) {
                result.setIndeterminate();
                return;
            }
            if (first) {
                minimum = maximum = new Vector3Dd(x, y, z);
                first = false;
            } else {
                minimum = new Vector3Dd(
                    JavaMath.min(minimum.x(), x),
                    JavaMath.min(minimum.y(), y),
                    JavaMath.min(minimum.z(), z),
                );
                maximum = new Vector3Dd(
                    JavaMath.max(maximum.x(), x),
                    JavaMath.max(maximum.y(), y),
                    JavaMath.max(maximum.z(), z),
                );
            }
        }
        if (first) result.setEmpty();
        else result.setFinite(minimum, maximum);
    }

    private getTrianglePoints(index: number, p0: Vector3Dd[], p1: Vector3Dd[], p2: Vector3Dd[]): boolean {
        const triangleIndexes = this.triangleIndexes ?? new Int32Array(0);
        const vertexPositions = this.vertexPositions ?? new Float64Array(0);
        if (
            index < 0 ||
            index >= this.getNumTriangles() ||
            vertexPositions.length % 3 !== 0 ||
            triangleIndexes.length % 3 !== 0
        )
            return false;
        const a = triangleIndexes[index * 3]!,
            b = triangleIndexes[index * 3 + 1]!,
            c = triangleIndexes[index * 3 + 2]!;
        if (
            a < 0 ||
            b < 0 ||
            c < 0 ||
            a >= this.getNumVertices() ||
            b >= this.getNumVertices() ||
            c >= this.getNumVertices()
        )
            return false;
        p0[0] = new Vector3Dd(vertexPositions[a * 3]!, vertexPositions[a * 3 + 1]!, vertexPositions[a * 3 + 2]!);
        p1[0] = new Vector3Dd(vertexPositions[b * 3]!, vertexPositions[b * 3 + 1]!, vertexPositions[b * 3 + 2]!);
        p2[0] = new Vector3Dd(vertexPositions[c * 3]!, vertexPositions[c * 3 + 1]!, vertexPositions[c * 3 + 2]!);
        return true;
    }

    private fillTypedDetail(
        ray: Ray,
        t: number,
        face: number,
        u: number,
        v: number,
        p0: Vector3Dd,
        p1: Vector3Dd,
        p2: Vector3Dd,
        normalReversed: boolean,
        hit: RayHit | null,
    ): void {
        if (!hit || !hit.needsAnySurfaceData()) return;
        hit.beginDetailEvaluation();
        if (hit.needsPoint()) {
            hit.point = ray.getOrigin().add(ray.getDirection().multiply(t));
            hit.markDetailAvailable(RayHit.DETAIL_POINT);
        }
        if (hit.needsNormal()) {
            const normal = p1.subtract(p0).crossProduct(p2.subtract(p0));
            const squared = normal.dotProduct(normal);
            if (Double.isFinite(squared) && squared > 0) {
                hit.normal =
                    squared < VSDK.EPSILON ? normal.multiply(1.0 / JavaMath.sqrt(squared)) : normal.normalized();
                if (normalReversed) hit.normal = hit.normal.multiply(-1);
                hit.markDetailAvailable(RayHit.DETAIL_NORMAL);
            }
        }
        const vertexUvs = this.vertexUvs ?? new Float64Array(0);
        if (hit.needsTextureCoordinates() && vertexUvs.length >= this.getNumVertices() * 2) {
            const triangleIndexes = this.triangleIndexes!;
            const a = triangleIndexes[face * 3]!,
                b = triangleIndexes[face * 3 + 1]!,
                c = triangleIndexes[face * 3 + 2]!;
            const w = 1.0 - u - v;
            const texU = w * vertexUvs[a * 2]! + u * vertexUvs[b * 2]! + v * vertexUvs[c * 2]!;
            const texV = w * vertexUvs[a * 2 + 1]! + u * vertexUvs[b * 2 + 1]! + v * vertexUvs[c * 2 + 1]!;
            if (Double.isFinite(texU) && Double.isFinite(texV)) {
                hit.u = texU;
                hit.v = texV;
                hit.markDetailAvailable(RayHit.DETAIL_UV);
            }
        }
    }

    public override queryFirstHit(
        ray: Ray,
        query: RayCrossingQuery,
        hit: RayHit | null,
        boundary: RayBoundary | null = null,
    ): RayFirstHitStatus {
        if (hit) hit.clear();
        if (boundary) boundary.assign(new RayBoundary());
        if ((this.triangleIndexes?.length ?? 0) % 3 !== 0 || (this.vertexPositions?.length ?? 0) % 3 !== 0)
            return RayFirstHitStatus.Indeterminate;
        const t = [0],
            u = [0],
            v = [0];
        if (this.getNumTriangles() === 0) {
            const zero = new Vector3Dd();
            return Triangle.queryIntersection(ray, zero, zero, zero, query, t, u, v);
        }
        let best = -1;
        let bestT = 0,
            bestU = 0,
            bestV = 0;
        let bestP0 = new Vector3Dd(),
            bestP1 = new Vector3Dd(),
            bestP2 = new Vector3Dd();
        for (let i = 0; i < this.getNumTriangles(); ++i) {
            const p0 = [new Vector3Dd()],
                p1 = [new Vector3Dd()],
                p2 = [new Vector3Dd()];
            if (!this.getTrianglePoints(i, p0, p1, p2)) return RayFirstHitStatus.Indeterminate;
            const status = Triangle.queryIntersection(ray, p0[0]!, p1[0]!, p2[0]!, query, t, u, v);
            if (status !== RayFirstHitStatus.Hit && status !== RayFirstHitStatus.Miss) return status;
            if (status === RayFirstHitStatus.Hit && (best < 0 || t[0]! < bestT)) {
                best = i;
                bestT = t[0]!;
                bestU = u[0]!;
                bestV = v[0]!;
                bestP0 = p0[0]!;
                bestP1 = p1[0]!;
                bestP2 = p2[0]!;
            }
        }
        if (best < 0) return RayFirstHitStatus.Miss;
        const point = ray.getOrigin().add(ray.getDirection().multiply(bestT));
        if (!Double.isFinite(point.x()) || !Double.isFinite(point.y()) || !Double.isFinite(point.z()))
            return RayFirstHitStatus.Indeterminate;
        if (boundary) boundary.assign(new RayBoundary(bestT, this, false, best));
        if (hit) {
            hit.setHitDistance(bestT);
            if (hit.shouldStoreRay()) hit.setRay(ray.withT(bestT));
            this.fillTypedDetail(ray, bestT, best, bestU, bestV, bestP0, bestP1, bestP2, false, hit);
        }
        return RayFirstHitStatus.Hit;
    }

    public override querySurfaceDetail(ray: Ray, boundary: RayBoundary, hit: RayHit | null): RayFirstHitStatus {
        if (hit) hit.clear();
        if (
            !hit ||
            boundary.geometry !== this ||
            boundary.surfaceIndex < 0 ||
            boundary.surfaceIndex >= this.getNumTriangles() ||
            !Double.isFinite(boundary.t)
        )
            return RayFirstHitStatus.InvalidInput;
        if (boundary.getInstanceCount() !== 0) return RayFirstHitStatus.Unsupported;
        const face = Math.trunc(boundary.surfaceIndex);
        const p0 = [new Vector3Dd()],
            p1 = [new Vector3Dd()],
            p2 = [new Vector3Dd()];
        if (!this.getTrianglePoints(face, p0, p1, p2)) return RayFirstHitStatus.Indeterminate;
        const t = [0],
            u = [0],
            v = [0];
        const status = Triangle.queryIntersection(
            ray,
            p0[0]!,
            p1[0]!,
            p2[0]!,
            new RayCrossingQuery(boundary.t, boundary.t),
            t,
            u,
            v,
        );
        if (status !== RayFirstHitStatus.Hit) return status;
        const point = ray.getOrigin().add(ray.getDirection().multiply(t[0]!));
        if (!Double.isFinite(point.x()) || !Double.isFinite(point.y()) || !Double.isFinite(point.z()))
            return RayFirstHitStatus.Indeterminate;
        hit.setHitDistance(t[0]!);
        if (hit.shouldStoreRay()) hit.setRay(ray.withT(t[0]!));
        this.fillTypedDetail(ray, t[0]!, face, u[0]!, v[0]!, p0[0]!, p1[0]!, p2[0]!, boundary.normalReversed, hit);
        return RayFirstHitStatus.Hit;
    }

    public override emitRayCrossings(ray: Ray, query: RayCrossingQuery, sink: RayCrossingSink): RayCrossingSupport {
        if ((this.triangleIndexes?.length ?? 0) % 3 !== 0 || (this.vertexPositions?.length ?? 0) % 3 !== 0)
            return RayCrossingSupport.Indeterminate;
        const depths = new ArrayList<number>();
        const faces = new ArrayList<number>();
        const t = [0],
            u = [0],
            v = [0];
        if (this.getNumTriangles() === 0) {
            const zero = new Vector3Dd();
            const status = Triangle.queryIntersection(ray, zero, zero, zero, query, t, u, v);
            if (status === RayFirstHitStatus.Unsupported) return RayCrossingSupport.Unsupported;
            if (status === RayFirstHitStatus.InvalidInput) return RayCrossingSupport.InvalidInput;
            if (status === RayFirstHitStatus.Indeterminate) return RayCrossingSupport.Indeterminate;
            return RayCrossingSupport.Supported;
        }
        for (let i = 0; i < this.getNumTriangles(); ++i) {
            const p0 = [new Vector3Dd()],
                p1 = [new Vector3Dd()],
                p2 = [new Vector3Dd()];
            if (!this.getTrianglePoints(i, p0, p1, p2)) return RayCrossingSupport.Indeterminate;
            const status = Triangle.queryIntersection(ray, p0[0]!, p1[0]!, p2[0]!, query, t, u, v);
            if (status === RayFirstHitStatus.Unsupported) return RayCrossingSupport.Unsupported;
            if (status === RayFirstHitStatus.InvalidInput) return RayCrossingSupport.InvalidInput;
            if (status === RayFirstHitStatus.Indeterminate) return RayCrossingSupport.Indeterminate;
            if (status === RayFirstHitStatus.Hit) {
                const point = ray.getOrigin().add(ray.getDirection().multiply(t[0]!));
                if (!Double.isFinite(point.x()) || !Double.isFinite(point.y()) || !Double.isFinite(point.z()))
                    return RayCrossingSupport.Indeterminate;
                let at = 0;
                while (at < depths.size() && depths.get(at) <= t[0]!) ++at;
                if (at === depths.size()) {
                    depths.add(t[0]!);
                    faces.add(i);
                } else {
                    depths.add(at, t[0]!);
                    faces.add(at, i);
                }
            }
        }
        for (let i = 0; i < depths.size(); ++i) {
            const event = new RayCrossing(depths.get(i), this, RayCrossingKind.Unclassified);
            event.surfaceIndex = faces.get(i);
            sink.crossing(event);
        }
        return RayCrossingSupport.Supported;
    }

    public getName(): string {
        return this.name;
    }

    public getVertexAt(i: number, vertex: Vertex): void {
        vertex.position = vertex.position.withX(JavaArray.get(this.vertexPositions, 3 * i));
        vertex.position = vertex.position.withY(JavaArray.get(this.vertexPositions, 3 * i + 1));
        vertex.position = vertex.position.withZ(JavaArray.get(this.vertexPositions, 3 * i + 2));
        if (this.vertexNormals !== null) {
            vertex.normal = vertex.normal.withX(JavaArray.get(this.vertexNormals, 3 * i));
            vertex.normal = vertex.normal.withY(JavaArray.get(this.vertexNormals, 3 * i + 1));
            vertex.normal = vertex.normal.withZ(JavaArray.get(this.vertexNormals, 3 * i + 2));
        }
        if (this.vertexBinormals !== null) {
            vertex.binormal = vertex.binormal.withX(JavaArray.get(this.vertexBinormals, 3 * i));
            vertex.binormal = vertex.binormal.withY(JavaArray.get(this.vertexBinormals, 3 * i + 1));
            vertex.binormal = vertex.binormal.withZ(JavaArray.get(this.vertexBinormals, 3 * i + 2));
        }
        if (this.vertexTangents !== null) {
            vertex.tangent = vertex.tangent.withX(JavaArray.get(this.vertexTangents, 3 * i));
            vertex.tangent = vertex.tangent.withY(JavaArray.get(this.vertexTangents, 3 * i + 1));
            vertex.tangent = vertex.tangent.withZ(JavaArray.get(this.vertexTangents, 3 * i + 2));
        }
        if (this.vertexUvs !== null) {
            vertex.u = JavaArray.get(this.vertexUvs, 2 * i);
            vertex.v = JavaArray.get(this.vertexUvs, 2 * i + 1);
        }
    }

    public getMaterials(): SimpleMaterial[] | null {
        return this.materials;
    }

    public getTextures(): Image[] | null {
        return this.textures;
    }

    public getTextureAt(index: number): Image | null {
        return JavaArray.get(this.textures, index);
    }

    public setName(name: string): void {
        this.name = name;
    }

    public initVertexPositionsArray(n: number): void {
        this.accelerationStructure = null;
        this.vertexPositions = this.getArrayAllocator().allocateFloat64(n * 3);
    }

    public initVertexNormalsArray(): void {
        const positions = TriangleMesh.nonNull(this.vertexPositions);
        const n = Math.trunc(positions.length / 3);
        if (this.vertexNormals === null || this.vertexNormals.length !== positions.length) {
            this.vertexNormals = this.getArrayAllocator().allocateFloat64(n * 3);
        }
    }

    public initVertexBinormalsArray(): void {
        const positions = TriangleMesh.nonNull(this.vertexPositions);
        const n = Math.trunc(positions.length / 3);
        if (this.vertexBinormals === null || this.vertexBinormals.length !== positions.length) {
            this.vertexBinormals = this.getArrayAllocator().allocateFloat64(n * 3);
        }
    }

    public initVertexTangentsArray(): void {
        const positions = TriangleMesh.nonNull(this.vertexPositions);
        const n = Math.trunc(positions.length / 3);
        if (this.vertexTangents === null || this.vertexTangents.length !== positions.length) {
            this.vertexTangents = this.getArrayAllocator().allocateFloat64(n * 3);
        }
    }

    public initVertexColorsArray(): void {
        const positions = TriangleMesh.nonNull(this.vertexPositions);
        const n = Math.trunc(positions.length / 3);
        if (this.vertexColors === null || this.vertexColors.length !== positions.length) {
            this.vertexColors = this.getArrayAllocator().allocateFloat64(n * 3);
        }
    }

    public initVertexUvsArray(): void {
        const positions = TriangleMesh.nonNull(this.vertexPositions);
        const n = Math.trunc(positions.length / 3);
        if (this.vertexUvs === null || Math.trunc(this.vertexUvs.length / 2) !== Math.trunc(positions.length / 3)) {
            this.vertexUvs = this.getArrayAllocator().allocateFloat64(n * 2);
        }
    }

    public initIncidentTrianglesPerVertexArray(): void {
        this.incidentTrianglesPerVertexArray = [];
    }

    public detachColors(): void {
        this.vertexColors = null;
    }

    public detachNormals(): void {
        this.vertexNormals = null;
    }

    public detachUvs(): void {
        this.vertexUvs = null;
    }

    /**
    This method provides a clear structured form of defining the mesh vertexes,
    but it is inefficient. Its use is discouraged for applications manipulating
    big meshes.
    */
    public setVertexes(
        vertexes: Vertex[],
        withNormals: boolean,
        withBinormals: boolean,
        withTangents: boolean,
        withUvs: boolean,
    ): void {
        let i: number;

        const n = vertexes.length;

        this.initVertexPositionsArray(n);
        if (withNormals) {
            this.initVertexNormalsArray();
        }
        if (withBinormals) {
            this.initVertexBinormalsArray();
        }
        if (withTangents) {
            this.initVertexTangentsArray();
        }
        if (withUvs) {
            this.initVertexUvsArray();
        }

        const vertexPositions = this.vertexPositions!;
        for (i = 0; i < n; i++) {
            const vertex = TriangleMesh.nonNull(vertexes[i] ?? null);
            vertexPositions[3 * i] = vertex.position.x();
            vertexPositions[3 * i + 1] = vertex.position.y();
            vertexPositions[3 * i + 2] = vertex.position.z();
            if (this.vertexNormals !== null) {
                this.vertexNormals[3 * i] = vertex.normal.x();
                this.vertexNormals[3 * i + 1] = vertex.normal.y();
                this.vertexNormals[3 * i + 2] = vertex.normal.z();
            }
            if (this.vertexBinormals !== null) {
                this.vertexBinormals[3 * i] = vertex.binormal.x();
                this.vertexBinormals[3 * i + 1] = vertex.binormal.y();
                this.vertexBinormals[3 * i + 2] = vertex.binormal.z();
            }
            if (this.vertexTangents !== null) {
                this.vertexTangents[3 * i] = vertex.tangent.x();
                this.vertexTangents[3 * i + 1] = vertex.tangent.y();
                this.vertexTangents[3 * i + 2] = vertex.tangent.z();
            }
            if (this.vertexUvs !== null) {
                this.vertexUvs[2 * i] = vertex.u;
                this.vertexUvs[2 * i + 1] = vertex.v;
            }
        }
    }

    public initTriangleArrays(n: number): void {
        this.accelerationStructure = null;
        this.triangleIndexes = this.getArrayAllocator().allocateInt32(n * 3);
        this.triangleNormals = this.getArrayAllocator().allocateFloat64(n * 3);
    }

    /**
    This method provides a clear structured form of defining the mesh triangles,
    but it is inefficient. Its use is discouraged for applications manipulating
    big meshes.
    */
    public setTriangles(triangles: Triangle[]): void {
        let i: number;

        const n = triangles.length;

        this.initTriangleArrays(n);

        const triangleIndexes = this.triangleIndexes!;
        for (i = 0; i < n; i++) {
            const triangle = TriangleMesh.nonNull(triangles[i] ?? null);
            triangleIndexes[3 * i] = triangle.getPoint0();
            triangleIndexes[3 * i + 1] = triangle.getPoint1();
            triangleIndexes[3 * i + 2] = triangle.getPoint2();
            if (this.triangleNormals !== null) {
                this.triangleNormals[3 * i] = triangle.getNormal().x();
                this.triangleNormals[3 * i + 1] = triangle.getNormal().y();
                this.triangleNormals[3 * i + 2] = triangle.getNormal().z();
            }
        }
    }

    public setTextures(textures: Image[] | null): void {
        this.textures = textures;
    }

    public setMaterials(materials: SimpleMaterial[] | null): void {
        this.materials = materials;
    }

    /**
    Given a vertex structure and an `i` position, this method copies
    the information from the structure in to the i-th vertex arrays position.
    PRE: 0 <= i < vertexPositions.length/3
    */
    public setVertexAt(i: number, vertex: Vertex): void {
        this.accelerationStructure = null;
        JavaArray.set(this.vertexPositions, 3 * i, vertex.position.x());
        JavaArray.set(this.vertexPositions, 3 * i + 1, vertex.position.y());
        JavaArray.set(this.vertexPositions, 3 * i + 2, vertex.position.z());
        if (this.vertexNormals !== null) {
            JavaArray.set(this.vertexNormals, 3 * i, vertex.normal.x());
            JavaArray.set(this.vertexNormals, 3 * i + 1, vertex.normal.y());
            JavaArray.set(this.vertexNormals, 3 * i + 2, vertex.normal.z());
        }
        if (this.vertexBinormals !== null) {
            JavaArray.set(this.vertexBinormals, 3 * i, vertex.binormal.x());
            JavaArray.set(this.vertexBinormals, 3 * i + 1, vertex.binormal.y());
            JavaArray.set(this.vertexBinormals, 3 * i + 2, vertex.binormal.z());
        }
        if (this.vertexTangents !== null) {
            JavaArray.set(this.vertexTangents, 3 * i, vertex.tangent.x());
            JavaArray.set(this.vertexTangents, 3 * i + 1, vertex.tangent.y());
            JavaArray.set(this.vertexTangents, 3 * i + 2, vertex.tangent.z());
        }
        if (this.vertexUvs !== null) {
            JavaArray.set(this.vertexUvs, 2 * i, vertex.u);
            JavaArray.set(this.vertexUvs, 2 * i + 1, vertex.v);
        }
    }

    /**
    Given a triangle structure and an `i` position, this method copies
    the information from the structure in to the i-th triangle arrays position.
    PRE: 0 <= i < vertexPositions.length/3
    */
    public setTriangleAt(i: number, triangle: Triangle): void {
        this.accelerationStructure = null;
        JavaArray.set(this.triangleIndexes, 3 * i, triangle.getPoint0());
        JavaArray.set(this.triangleIndexes, 3 * i + 1, triangle.getPoint1());
        JavaArray.set(this.triangleIndexes, 3 * i + 2, triangle.getPoint2());
        if (this.triangleNormals !== null) {
            JavaArray.set(this.triangleNormals, 3 * i, triangle.getNormal().x());
            JavaArray.set(this.triangleNormals, 3 * i + 1, triangle.getNormal().y());
            JavaArray.set(this.triangleNormals, 3 * i + 2, triangle.getNormal().z());
        }
    }

    public getNumVertices(): number {
        if (this.vertexPositions === null) return 0;
        return Math.trunc(this.vertexPositions.length / 3);
    }

    public getNumTriangles(): number {
        if (this.triangleIndexes === null) return 0;
        return Math.trunc(this.triangleIndexes.length / 3);
    }

    public getVertexSelections(): boolean[] {
        const positions = TriangleMesh.nonNull(this.vertexPositions);
        if (this.vertexSelections === null || this.vertexSelections.length !== Math.trunc(positions.length / 3)) {
            this.vertexSelections = new Array<boolean>(Math.trunc(positions.length / 3));
            let i: number;
            for (i = 0; i < this.vertexSelections.length; i++) {
                this.vertexSelections[i] = false;
            }
        }
        return this.vertexSelections;
    }

    public getVertexPositions(): Float64Array | null {
        return this.vertexPositions;
    }

    public getVertexNormals(): Float64Array | null {
        return this.vertexNormals;
    }

    public getVertexBinormals(): Float64Array | null {
        return this.vertexBinormals;
    }

    public getVertexTangents(): Float64Array | null {
        return this.vertexTangents;
    }

    public getVertexColors(): Float64Array | null {
        return this.vertexColors;
    }

    public getVertexUvs(): Float64Array | null {
        return this.vertexUvs;
    }

    public getTriangleIndexes(): Int32Array | null {
        return this.triangleIndexes;
    }

    public getTriangleNormals(): Float64Array | null {
        return this.triangleNormals;
    }

    public setTextureAt(index: number, image: Image): void {
        JavaArray.set(this.textures, index, image);
    }

    //= Methods for managing textureRanges ======================================

    public getTextureRanges(): number[][] | null {
        return this.textureRanges;
    }

    /**
    Note this always returns an array with two (2) integers: the first one
    is an index to `triangles` array, the second one is an index to the
    `textures` array.
    @return an integer array for textures ranges indexes
    */
    public getTextureRangeAt(spanRange: number): number[] {
        return JavaArray.get(this.textureRanges, spanRange);
    }

    public setTextureRanges(ranges: number[][] | null): void {
        this.textureRanges = ranges;
    }

    //= Methods for managing materialRanges =====================================

    public getMaterialRanges(): number[][] | null {
        return this.materialRanges;
    }

    /**
    Note this always returns an array with two (2) integers: the first one
    is an index to `triangles` array, the second one is an index to the
    `materials` array.
    @return a integer array with material ranges indexes
    */
    public getMaterialRangeAt(spanRange: number): number[] {
        return JavaArray.get(this.materialRanges, spanRange);
    }

    public setMaterialRanges(ranges: number[][] | null): void {
        this.materialRanges = ranges;
    }

    //= Fundamental geometry operations methods =================================

    /** `vertexPositions[3*triangleIndexes[3*i+k]+c]` with Java's checks. */
    private trianglePosition(i: number, k: number): Vector3Dd {
        const index = JavaArray.get(this.triangleIndexes, 3 * i + k);
        return new Vector3Dd(
            JavaArray.get(this.vertexPositions, 3 * index + 0),
            JavaArray.get(this.vertexPositions, 3 * index + 1),
            JavaArray.get(this.vertexPositions, 3 * index + 2),
        );
    }

    /** `vertexNormals[3*triangleIndexes[3*i+k]+c]` with Java's checks. */
    private triangleVertexNormal(i: number, k: number): Vector3Dd {
        const index = JavaArray.get(this.triangleIndexes, 3 * i + k);
        return new Vector3Dd(
            JavaArray.get(this.vertexNormals, 3 * index + 0),
            JavaArray.get(this.vertexNormals, 3 * index + 1),
            JavaArray.get(this.vertexNormals, 3 * index + 2),
        );
    }

    /** `ArrayList.get` over the incidence lists. */
    private static listGet<T>(list: T[], index: number): T {
        if (index < 0 || index >= list.length) {
            throw new IndexOutOfBoundsException("Index " + index + " out of bounds for length " + list.length);
        }
        return list[index]!;
    }

    public calculateNormals(): void {
        let tn: Vector3Dd;
        let i: number;
        let j: number;

        let v1: Vector3Dd;
        let v2: Vector3Dd;
        let v3: Vector3Dd;

        for (i = 0; i < this.getNumTriangles(); i++) {
            v1 = this.trianglePosition(i, 0);
            v2 = this.trianglePosition(i, 1);
            v3 = this.trianglePosition(i, 2);

            const ax = v2.x() - v1.x();
            const ay = v2.y() - v1.y();
            const az = v2.z() - v1.z();

            const bx = v3.x() - v2.x();
            const by = v3.y() - v2.y();
            const bz = v3.z() - v2.z();

            let a = new Vector3Dd(ax, ay, az);
            let b = new Vector3Dd(bx, by, bz);

            a = a.normalized();
            b = b.normalized();

            tn = a.crossProduct(b);
            tn = tn.normalized();
            JavaArray.set(this.triangleNormals, 3 * i, tn.x());
            JavaArray.set(this.triangleNormals, 3 * i + 1, tn.y());
            JavaArray.set(this.triangleNormals, 3 * i + 2, tn.z());
        }

        this.initIncidentTrianglesPerVertexArray();
        const incident = this.incidentTrianglesPerVertexArray!;
        for (i = 0; i < this.getNumVertices(); i++) {
            incident.push([]);
        }

        for (i = 0; i < this.getNumTriangles(); i++) {
            TriangleMesh.listGet(incident, JavaArray.get(this.triangleIndexes, 3 * i + 0)).push(i);
            TriangleMesh.listGet(incident, JavaArray.get(this.triangleIndexes, 3 * i + 1)).push(i);
            TriangleMesh.listGet(incident, JavaArray.get(this.triangleIndexes, 3 * i + 2)).push(i);
        }

        this.initVertexNormalsArray();

        for (i = 0; i < this.getNumVertices(); i++) {
            let nx = 0.0;
            let ny = 0.0;
            let nz = 0.0;
            const list = TriangleMesh.listGet(incident, i);
            for (j = 0; j < list.length; j++) {
                const ii = list[j]!;
                nx += this.triangleNormals![3 * ii + 0]!;
                ny += this.triangleNormals![3 * ii + 1]!;
                nz += this.triangleNormals![3 * ii + 2]!;
            }
            const n = new Vector3Dd(nx, ny, nz).normalized();
            this.vertexNormals![3 * i] = n.x();
            this.vertexNormals![3 * i + 1] = n.y();
            this.vertexNormals![3 * i + 2] = n.z();
        }
    }

    /**
    In the triangle meshes the vector normal directions must be consistent with
    the triangle normal, which direction depends on triangle order (clockwise
    or counterclockwise).

    This method checks for inverted normals, and invert them to make it
    consistent with triangle orientation order.

    Note that this methods recalculate triangle surface normals.
    */
    public reorientateNormals(): void {
        let i: number;
        let a: Vector3Dd;
        let b: Vector3Dd;
        let c: Vector3Dd;
        let u: Vector3Dd;
        let v: Vector3Dd;
        let n: Vector3Dd;
        let an: Vector3Dd;
        let bn: Vector3Dd;
        let cn: Vector3Dd;

        for (i = 0; i < this.getNumTriangles(); i++) {
            a = this.trianglePosition(i, 0);
            b = this.trianglePosition(i, 1);
            c = this.trianglePosition(i, 2);

            an = this.triangleVertexNormal(i, 0);
            bn = this.triangleVertexNormal(i, 1);
            cn = this.triangleVertexNormal(i, 2);

            u = b.subtract(a);
            v = c.subtract(a);
            n = u.crossProduct(v);
            n = n.normalized();
            if (this.triangleNormals !== null) {
                JavaArray.set(this.triangleNormals, 3 * i + 0, n.x());
                JavaArray.set(this.triangleNormals, 3 * i + 1, n.y());
                JavaArray.set(this.triangleNormals, 3 * i + 2, n.z());
            }
            const ia = this.triangleIndexes![3 * i]!;
            const ib = this.triangleIndexes![3 * i + 1]!;
            const ic = this.triangleIndexes![3 * i + 2]!;
            if (n.dotProduct(an) < 0) {
                an = an.multiply(-1);
                this.vertexNormals![3 * ia + 0] = an.x();
                this.vertexNormals![3 * ia + 1] = an.y();
                this.vertexNormals![3 * ia + 2] = an.z();
            }
            if (n.dotProduct(bn) < 0) {
                bn = bn.multiply(-1);
                this.vertexNormals![3 * ib + 0] = bn.x();
                this.vertexNormals![3 * ib + 1] = bn.y();
                this.vertexNormals![3 * ib + 2] = bn.z();
            }
            if (n.dotProduct(cn) < 0) {
                cn = cn.multiply(-1);
                this.vertexNormals![3 * ic + 0] = cn.x();
                this.vertexNormals![3 * ic + 1] = cn.y();
                this.vertexNormals![3 * ic + 2] = cn.z();
            }
        }
    }

    /** Needed for supplying the Geometry.getMinMax operation */
    private calculateMinMaxPositions(): number[] {
        const minMax: number[] = [0, 0, 0, 0, 0, 0];

        let minX = Double.MAX_VALUE;
        let minY = Double.MAX_VALUE;
        let minZ = Double.MAX_VALUE;
        let maxX = -Double.MAX_VALUE;
        let maxY = -Double.MAX_VALUE;
        let maxZ = -Double.MAX_VALUE;
        let i: number;

        const vertexPositions = this.vertexPositions;
        for (i = 0; i < this.getNumVertices(); i++) {
            const x = vertexPositions![3 * i + 0]!;
            const y = vertexPositions![3 * i + 1]!;
            const z = vertexPositions![3 * i + 2]!;

            if (x < minX) minX = x;
            if (y < minY) minY = y;
            if (z < minZ) minZ = z;
            if (x > maxX) maxX = x;
            if (y > maxY) maxY = y;
            if (z > maxZ) maxZ = z;
        }
        minMax[0] = minX;
        minMax[1] = minY;
        minMax[2] = minZ;
        minMax[3] = maxX;
        minMax[4] = maxY;
        minMax[5] = maxZ;
        return minMax;
    }

    /**
    Makes `doIntersectionFirstHit` use the given method: builds its
    acceleration structure (single threaded) unless one of the same method
    is already built for the current sizes; `BRUTE_FORCE` releases it. Call
    it before tracing from several threads: afterwards, calls with the same
    method only read. The result of the intersection does not depend on the
    method.

    The structure is a snapshot: the mutators of this class release it, but
    writes through the array getters (`getVertexPositions`,
    `getTriangleIndexes`) do not, so call `releaseAccelerationStructure` or
    this method again after them.
    @param method acceleration method to use
    */
    public prepareAccelerationStructure(method: TriangleMeshAccelerationMethod): void {
        if (method === TriangleMeshAccelerationMethod.BRUTE_FORCE) {
            if (this.accelerationStructure !== null) this.accelerationStructure = null;
            return;
        }
        const current = this.accelerationStructure;
        if (
            current !== null &&
            current.getMethod() === method &&
            current.matches(this.getNumVertices(), this.getNumTriangles())
        )
            return;
        const structure = TriangleAccelerationStructure.create(method);
        if (structure !== null) {
            structure.setArrayAllocator(this.getArrayAllocator());
            structure.build(TriangleMesh.nonNull(this.vertexPositions), TriangleMesh.nonNull(this.triangleIndexes));
        }
        this.accelerationStructure = structure;
    }

    /**
    The allocator of the arrays of the mesh: the vertex and triangle arrays it
    holds move to arrays of the given allocator now (as `ZBuffer` and
    `HeightFieldSolid` do), and the ones it creates from now on (vertex and
    triangle arrays, copies, and the arrays of the acceleration structures it
    builds) use it too. An acceleration structure already built keeps its
    arrays: set the allocator before preparing the mesh. Vertex selections are
    not numeric arrays, and stay where they are.
    */
    public setArrayAllocator(inArrayAllocator: ArrayAllocator | null): void {
        this.arrayAllocator = inArrayAllocator;
        this.vertexPositions = this.moveDoubles(this.vertexPositions);
        this.vertexNormals = this.moveDoubles(this.vertexNormals);
        this.vertexBinormals = this.moveDoubles(this.vertexBinormals);
        this.vertexTangents = this.moveDoubles(this.vertexTangents);
        this.vertexColors = this.moveDoubles(this.vertexColors);
        this.vertexUvs = this.moveDoubles(this.vertexUvs);
        this.triangleNormals = this.moveDoubles(this.triangleNormals);
        if (this.triangleIndexes !== null) {
            const moved: Int32Array = this.getArrayAllocator().allocateInt32(this.triangleIndexes.length);
            moved.set(this.triangleIndexes);
            this.triangleIndexes = moved;
        }
    }

    private moveDoubles(values: Float64Array | null): Float64Array | null {
        if (values === null) {
            return null;
        }
        const moved: Float64Array = this.getArrayAllocator().allocateFloat64(values.length);
        moved.set(values);
        return moved;
    }

    /** @return the allocator of the mesh, `HeapArrayAllocator` by default */
    public getArrayAllocator(): ArrayAllocator {
        return this.arrayAllocator !== null ? this.arrayAllocator : HeapArrayAllocator.getInstance();
    }

    /**
    Bytes of the mesh: its vertex and triangle arrays and its acceleration
    structure; materials, textures and ranges count as references only
    @return size in bytes
    */
    public override getSizeInBytes(): number {
        let size = 17 * TriangleMesh.POINTER_SIZE_IN_BYTES + TriangleMesh.BYTE_SIZE_IN_BYTES;
        size +=
            TriangleMesh.sizeOf(this.vertexPositions) +
            TriangleMesh.sizeOf(this.vertexNormals) +
            TriangleMesh.sizeOf(this.vertexBinormals) +
            TriangleMesh.sizeOf(this.vertexTangents) +
            TriangleMesh.sizeOf(this.vertexColors) +
            TriangleMesh.sizeOf(this.vertexUvs) +
            TriangleMesh.sizeOf(this.triangleNormals);
        size += this.triangleIndexes !== null ? this.triangleIndexes.length * TriangleMesh.INT_SIZE_IN_BYTES : 0;
        size += this.vertexSelections !== null ? this.vertexSelections.length * TriangleMesh.BYTE_SIZE_IN_BYTES : 0;
        const structure = this.accelerationStructure;
        if (structure !== null) {
            size += structure.getSizeInBytes();
        }
        return size;
    }

    private static sizeOf(values: Float64Array | null): number {
        return values !== null ? values.length * TriangleMesh.DOUBLE_SIZE_IN_BYTES : 0;
    }

    public releaseAccelerationStructure(): void {
        this.accelerationStructure = null;
    }

    /**
    True when the triangle normals are computed and the acceleration
    structure, if any, matches the current sizes: the queries then only
    read prepared data. An unprepared mesh still answers (brute force loop,
    normals evaluated per hit), and its queries never complete it.
    @return true when the mesh is prepared
    */
    public isPrepared(): boolean {
        if (this.triangleNormals === null || this.triangleNormals.length < this.getNumTriangles() * 3) return false;
        const structure = this.accelerationStructure;
        return structure === null || structure.matches(this.getNumVertices(), this.getNumTriangles());
    }

    /**
    @return current structure, null when the brute force loop is used
    */
    public getAccelerationStructure(): TriangleAccelerationStructure | null {
        return this.accelerationStructure;
    }

    /**
    When a structure built for the current sizes exists: writes what
    `getMinMax` would return, without walking the vertices, and returns true.
    @param outMinMax six values array to fill
    @return true when `outMinMax` was written
    */
    public getPreparedMinMax(outMinMax: number[] | Float64Array): boolean {
        const structure = this.accelerationStructure;
        if (structure === null || !structure.matches(this.getNumVertices(), this.getNumTriangles())) return false;
        structure.getVertexBounds(outMinMax);
        return true;
    }

    /**
    Provides an object to text report convertion, optimized for human
    readability and debugging. Do not use for serialization or persistence
    purposes.
    @return human readable representation of current TriangleMesh information
    */
    public override toString(): string {
        let msg: string;
        let i: number;

        const mm = this.getMinMax();
        let p: Vector3Dd;

        msg = "- TriangleMesh ------------------------------------------------------------\n";
        msg += "  - Number of triangles:" + this.getNumTriangles() + "\n";
        msg += "  - Number of vertexes:" + this.getNumVertices() + "\n";
        p = new Vector3Dd(mm[0]!, mm[1]!, mm[2]!);
        msg += "  - MINMAX: " + p.toString();
        p = new Vector3Dd(mm[3]!, mm[4]!, mm[5]!);
        msg += " - " + p.toString() + "\n";
        if (this.materials === null) {
            msg += "  - No materials available!\n";
        } else {
            msg += "  - " + this.materials.length + " materials\n";
        }

        if (this.materialRanges === null) {
            msg += "  - No material ranges association table available!\n";
        } else {
            msg += "  - " + this.materialRanges.length + " material spans:\n";
            for (i = 0; i < this.materialRanges.length; i++) {
                const range = TriangleMesh.nonNull(this.materialRanges[i] ?? null);
                msg += "    . " + JavaArray.get(range, 0) + " -> " + JavaArray.get(range, 1) + "\n";
            }
        }

        if (this.textures === null) {
            msg += "  - No textures available!\n";
        } else {
            msg += "  - " + this.textures.length + " textures\n";
        }

        if (this.textureRanges === null) {
            msg += "  - No texture ranges association table available!\n";
        } else {
            msg += "  - " + this.textureRanges.length + " texture spans:\n";
            for (i = 0; i < this.textureRanges.length; i++) {
                const range = TriangleMesh.nonNull(this.textureRanges[i] ?? null);
                msg += "    . " + JavaArray.get(range, 0) + " -> " + JavaArray.get(range, 1) + "\n";
            }
        }

        msg += "---------------------------------------------------------------------------\n";
        return msg;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit. Java overloads
    `doIntersectionFirstHit(Ray)`, `doIntersectionFirstHit(Ray, RayHit)`,
    `doIntersectionFirstHit(Ray, RayHit, RayQueryWorkspace)` and the package
    private `doIntersectionFirstHit(Ray, RayHit, int[], RayQueryWorkspace)`
    (the workspace, scratch of the calling thread, or null for a temporary
    one).
    */
    public doIntersectionFirstHit(inOutRay: Ray): Ray | null;
    public override doIntersectionFirstHit(inRay: Ray, outHit: RayHit): boolean;
    public override doIntersectionFirstHit(
        inRay: Ray,
        outHit: RayHit | null,
        workspace?: RayQueryWorkspace | null,
    ): boolean;
    public doIntersectionFirstHit(
        inRay: Ray,
        outHit: RayHit | null,
        outTriangleIndex: number[] | Int32Array | null,
        workspace: RayQueryWorkspace | null,
    ): boolean;
    public override doIntersectionFirstHit(
        inRay: Ray,
        outHit?: RayHit | null,
        triangleOrWorkspace?: number[] | Int32Array | RayQueryWorkspace | null,
        workspace?: RayQueryWorkspace | null,
    ): Ray | null | boolean {
        if (outHit === undefined) {
            const hit = new RayHit(RayHit.DETAIL_NONE, true);
            if (this.doIntersectionFirstHit(inRay, hit)) {
                return hit.getRay();
            }
            return null;
        }
        if (Array.isArray(triangleOrWorkspace) || triangleOrWorkspace instanceof Int32Array) {
            return this.doIntersectionInternal(inRay, outHit, triangleOrWorkspace, workspace ?? null);
        }
        return this.doIntersectionInternal(inRay, outHit, null, triangleOrWorkspace ?? workspace ?? null);
    }

    private doIntersectionInternal(
        inRay: Ray,
        outHit: RayHit | null,
        outTriangleIndex: number[] | Int32Array | null,
        workspace: RayQueryWorkspace | null,
    ): boolean {
        const ray = new Ray(inRay);
        const bestT: number[] = [1e308];
        const bestTri: number[] = [-1];
        const bestU: number[] = [0];
        const bestV: number[] = [0];
        let found: boolean;

        const vertexPositions = this.vertexPositions;
        const triangleIndexes = this.triangleIndexes;
        const structure = this.accelerationStructure;
        if (structure !== null && structure.matches(this.getNumVertices(), this.getNumTriangles())) {
            found = structure.firstHit(
                ray,
                vertexPositions!,
                triangleIndexes!,
                bestT,
                bestU,
                bestV,
                bestTri,
                workspace,
            );
        } else {
            found = TriangleAccelerationStructure.firstHitBruteForce(
                ray,
                TriangleMesh.nonNull(vertexPositions),
                TriangleMesh.nonNull(triangleIndexes),
                bestT,
                bestU,
                bestV,
                bestTri,
                workspace,
            );
        }
        const bestTriangle = bestTri[0]!;

        if (!found) {
            if (outHit !== null) {
                outHit.setTriangleIndex(-1);
            }
            if (outTriangleIndex !== null && outTriangleIndex.length > 0) {
                outTriangleIndex[0] = -1;
            }
            return false;
        }
        if (outTriangleIndex !== null && outTriangleIndex.length > 0) {
            outTriangleIndex[0] = bestTriangle;
        }
        if (outHit !== null) {
            this.fillTriangleHit(inRay, ray, bestTriangle, bestT[0]!, bestU[0]!, bestV[0]!, outHit);
        }
        return true;
    }

    /**
    Surface data of a hit on a known triangle, at distance t along inRay.
    @param inRay ray of the query
    @param ray copy of inRay used by the triangle test
    @param u barycentric coordinate of the hit for the second vertex
    @param v barycentric coordinate of the hit for the third vertex
    */
    private fillTriangleHit(
        inRay: Ray,
        ray: Ray,
        triangle: number,
        t: number,
        u: number,
        v: number,
        outHit: RayHit,
    ): void {
        // Same point and geometric normal of
        // Triangle.doIntersectionWithTriangle, used before by this loop.
        const p = this.vertexPositions!;
        const x = this.triangleIndexes!;
        const v0 = new Vector3Dd(
            p[3 * x[3 * triangle + 0]! + 0]!,
            p[3 * x[3 * triangle + 0]! + 1]!,
            p[3 * x[3 * triangle + 0]! + 2]!,
        );
        const v1 = new Vector3Dd(
            p[3 * x[3 * triangle + 1]! + 0]!,
            p[3 * x[3 * triangle + 1]! + 1]!,
            p[3 * x[3 * triangle + 1]! + 2]!,
        );
        const v2 = new Vector3Dd(
            p[3 * x[3 * triangle + 2]! + 0]!,
            p[3 * x[3 * triangle + 2]! + 1]!,
            p[3 * x[3 * triangle + 2]! + 2]!,
        );
        const hit = new Intersection(
            t,
            ray.getOrigin().add(ray.getDirection().multiply(t)),
            v1.subtract(v0).crossProduct(v2.subtract(v0)).normalized(),
        );

        outHit.setTriangleIndex(triangle);
        outHit.setRay(inRay.withT(hit.getT()));
        outHit.point = new Vector3Dd(hit.getPoint());
        outHit.normal = new Vector3Dd(hit.getNormal()).normalized();
        outHit.tangent = new Vector3Dd();
        outHit.u = 0;
        outHit.v = 0;

        this.interpolateTriangleData(triangle, u, v, outHit, inRay.getDirection());
        this.fillMaterialAndTexture(triangle, outHit);
    }

    private interpolateTriangleData(
        triangleIndex: number,
        u: number,
        v: number,
        outHit: RayHit,
        rayDirection: Vector3Dd,
    ): void {
        if (this.vertexNormals !== null && this.vertexUvs !== null) {
            const ti = this.triangleIndexes!;
            const vn = this.vertexNormals;
            const uv = this.vertexUvs;
            const i0 = ti[3 * triangleIndex + 0]!;
            const i1 = ti[3 * triangleIndex + 1]!;
            const i2 = ti[3 * triangleIndex + 2]!;
            const w = 1.0 - u - v;

            outHit.normal = new Vector3Dd(
                w * vn[3 * i0 + 0]! + u * vn[3 * i1 + 0]! + v * vn[3 * i2 + 0]!,
                w * vn[3 * i0 + 1]! + u * vn[3 * i1 + 1]! + v * vn[3 * i2 + 1]!,
                w * vn[3 * i0 + 2]! + u * vn[3 * i1 + 2]! + v * vn[3 * i2 + 2]!,
            ).normalized();
            outHit.u = w * uv[2 * i0 + 0]! + u * uv[2 * i1 + 0]! + v * uv[2 * i2 + 0]!;
            outHit.v = w * uv[2 * i0 + 1]! + u * uv[2 * i1 + 1]! + v * uv[2 * i2 + 1]!;
        }

        if (outHit.normal.dotProduct(rayDirection) >= 0) {
            outHit.normal = outHit.normal.multiply(-1);
        }
    }

    /**
    Index of the material or texture of a triangle in a table of ranges: row
    i is the pair {end, index}, for the triangles from the end of the row
    i-1 (0 for the first row) up to end-1.
    @return the index, or -1 if the triangle is after the last range
    */
    private static findRangeIndex(ranges: ArrayLike<ArrayLike<number>>, triangleIndex: number): number {
        for (let i = 0; i < ranges.length; i++) {
            if (triangleIndex < ranges[i]![0]!) {
                return ranges[i]![1]!;
            }
        }
        return -1;
    }

    private fillMaterialAndTexture(triangleIndex: number, outHit: RayHit): void {
        let index: number;

        if (this.materials !== null) {
            outHit.material = JavaArray.get(this.materials, 0);
            if (this.materialRanges !== null) {
                index = TriangleMesh.findRangeIndex(this.materialRanges, triangleIndex);
                if (index >= 0 && index < this.materials.length) {
                    outHit.material = this.materials[index]!;
                }
            }
        }

        outHit.texture = null;
        if (this.textures !== null && this.textureRanges !== null) {
            // Texture indexes start at 1: 0 is for triangles without texture
            index = TriangleMesh.findRangeIndex(this.textureRanges, triangleIndex) - 1;
            if (index >= 0 && index < this.textures.length) {
                outHit.texture = this.textures[index]!;
            }
        }
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doExtraInformation.
    */
    public override doExtraInformation(inRay: Ray, inT: number, outData: RayHit): void {
        if ((outData as RayHit | null) === null) {
            return;
        }
        const queryRay = inRay.withT(inT);
        // When outData carries the triangle of the first-hit query
        // (RayHit.getTriangleIndex) only that triangle is tested; otherwise,
        // or if the ray misses it, the first-hit query runs again. The
        // triangle test is the one of every acceleration structure
        // (Triangle.intersectRay), so both ways give the same data.
        const triangle = outData.getTriangleIndex();
        if (triangle >= 0 && triangle < this.getNumTriangles()) {
            const ray = new Ray(queryRay);
            const t: number[] = [0];
            const u: number[] = [0];
            const v: number[] = [0];
            if (
                TriangleAccelerationStructure.testTriangle(
                    ray,
                    TriangleMesh.nonNull(this.vertexPositions),
                    TriangleMesh.nonNull(this.triangleIndexes),
                    triangle,
                    t,
                    u,
                    v,
                )
            ) {
                this.fillTriangleHit(queryRay, ray, triangle, t[0]!, u[0]!, v[0]!, outData);
                return;
            }
        }
        this.doIntersectionFirstHit(queryRay, outData);
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doContainmentTest.
    \todo  Check efficiency for this implementation. Note that for the
    special application of volume rendering generation, it is better
    to provide another method, to add voxels after a path following
    over the line.
    @return INSIDE, OUTSIDE or LIMIT constant value
    */
    public override doContainmentTest(p: Vector3Dd, distanceTolerance: number): number {
        let i: number;
        let status: number;
        let p0: Vector3Dd;
        let p1: Vector3Dd;
        let p2: Vector3Dd;

        for (i = 0; i < this.getNumTriangles(); i++) {
            p0 = this.trianglePosition(i, 0);
            p1 = this.trianglePosition(i, 1);
            p2 = this.trianglePosition(i, 2);
            status = Triangle.containmentTest(p0, p1, p2, p, distanceTolerance);
            if (status !== TriangleMesh.OUTSIDE) {
                return TriangleMesh.LIMIT;
            }
        }

        return TriangleMesh.OUTSIDE;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.getMinMax.
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    public override getMinMax(): number[] {
        return this.calculateMinMaxPositions();
    }

    public exportToTriangleMeshGroup(): TriangleMeshGroup {
        const group = new TriangleMeshGroup();
        group.addMesh(this);
        return group;
    }

    /**
    This method does the following:
    1. Detect all triangles with "incorrect" vertex indices and removes them.
    2. Detect all vertices without incident triangles.
    3. Reacomodate mesh representation arrays to fit the new situation. This
       can imply that some triangle indices gets updated.
    The attributes of the remaining vertices and triangles, and the material
    and texture ranges, are kept.
    */
    public compact(): void {
        this.accelerationStructure = null;

        let i: number;
        let j: number;
        const n = this.getNumVertices();
        const nt = this.getNumTriangles();

        //- Valid triangles, and vertices they use ------------------------
        const used: boolean[] = new Array<boolean>(n).fill(false);
        // Number of valid triangles before each triangle
        const triangleMap: number[] = new Array<number>(nt + 1).fill(0);

        j = 0;
        for (i = 0; i < nt; i++) {
            const a = this.triangleIndexes![3 * i + 0]!;
            const b = this.triangleIndexes![3 * i + 1]!;
            const c = this.triangleIndexes![3 * i + 2]!;
            triangleMap[i] = j;
            if (a >= 0 && a < n && b >= 0 && b < n && c >= 0 && c < n) {
                used[a] = true;
                used[b] = true;
                used[c] = true;
                j++;
            }
        }
        triangleMap[nt] = j;

        //- Calculate new index map ---------------------------------------
        const map: number[] = new Array<number>(n).fill(-1);

        j = 0;
        for (i = 0; i < n; i++) {
            map[i] = used[i]! ? j++ : -1;
        }

        //- Calculate new vertex arrays -----------------------------------
        this.vertexPositions = this.compactVertexArray(this.vertexPositions, 3, used, j);
        this.vertexNormals = this.compactVertexArray(this.vertexNormals, 3, used, j);
        this.vertexBinormals = this.compactVertexArray(this.vertexBinormals, 3, used, j);
        this.vertexTangents = this.compactVertexArray(this.vertexTangents, 3, used, j);
        this.vertexColors = this.compactVertexArray(this.vertexColors, 3, used, j);
        this.vertexUvs = this.compactVertexArray(this.vertexUvs, 2, used, j);
        if (this.vertexSelections !== null) {
            const oldVertexSelections = this.vertexSelections;

            this.vertexSelections = new Array<boolean>(j).fill(false);
            for (i = 0; i < n && i < oldVertexSelections.length; i++) {
                if (used[i]!) {
                    this.vertexSelections[map[i]!] = oldVertexSelections[i]!;
                }
            }
        }
        this.incidentTrianglesPerVertexArray = null;

        //- Calculate new triangle arrays ---------------------------------
        if (this.triangleIndexes === null) {
            return;
        }

        const oldTriangleIndexes = this.triangleIndexes;
        const oldTriangleNormals = this.triangleNormals;

        this.initTriangleArrays(triangleMap[nt]);
        for (i = 0; i < nt; i++) {
            j = triangleMap[i]!;
            if (triangleMap[i + 1] === j) {
                // This triangle is not copied
                continue;
            }
            for (let k = 3 * j, l = 3 * i; k < 3 * j + 3; k++, l++) {
                this.triangleIndexes[k] = map[oldTriangleIndexes[l]!]!;
                if (oldTriangleNormals !== null && l < oldTriangleNormals.length) {
                    this.triangleNormals![k] = oldTriangleNormals[l]!;
                }
            }
        }
        this.materialRanges = TriangleMesh.moveRanges(this.materialRanges, triangleMap);
        this.textureRanges = TriangleMesh.moveRanges(this.textureRanges, triangleMap);
    }

    /**
    @return the attributes of the used vertices (`n` of them), with `size`
    numbers per vertex, or null if there are no attributes for all vertices
    */
    private compactVertexArray(
        values: Float64Array | null,
        size: number,
        used: boolean[],
        n: number,
    ): Float64Array | null {
        if (values === null || values.length !== size * used.length) {
            return null;
        }

        const newValues = this.getArrayAllocator().allocateFloat64(size * n);
        let j = 0;

        for (let i = 0; i < used.length; i++) {
            for (let k = 0; used[i]! && k < size; k++) {
                newValues[j] = values[size * i + k]!;
                j++;
            }
        }
        return newValues;
    }

    /**
    @param triangleMap new position of each old triangle, and, at the end,
    the new number of triangles
    @return the same ranges after the triangles moved, or null for null
    */
    private static moveRanges(ranges: number[][] | null, triangleMap: number[]): number[][] | null {
        if (ranges === null) {
            return null;
        }
        return ranges.map((range) => {
            const newRange = range.slice();
            newRange[0] = triangleMap[Math.max(0, Math.min(range[0]!, triangleMap.length - 1))]!;
            return newRange;
        });
    }

    /**
    This method removes all currently selected vertices, and its
    corresponding incident triangles.

    Note that this method also removes "dangling" vertices, selected or not.
    */
    public removeSelectedVertices(): void {
        this.accelerationStructure = null;
        //-----------------------------------------------------------------
        if (this.vertexSelections === null) {
            return;
        }

        this.vertexNormals = null;
        this.vertexBinormals = null;
        this.vertexTangents = null;

        //-----------------------------------------------------------------
        let i: number;
        let a: number;
        let b: number;
        let c: number;
        const n = Math.trunc(TriangleMesh.nonNull(this.vertexPositions).length / 3);
        const triangleIndexes = TriangleMesh.nonNull(this.triangleIndexes);
        const selections = this.vertexSelections;
        for (i = 0; i < Math.trunc(triangleIndexes.length / 3); i++) {
            a = triangleIndexes[3 * i + 0]!;
            b = triangleIndexes[3 * i + 1]!;
            c = triangleIndexes[3 * i + 2]!;
            if (
                a < 0 ||
                a >= n ||
                b < 0 ||
                b >= n ||
                c < 0 ||
                c >= n ||
                JavaArray.get(selections, a) ||
                JavaArray.get(selections, b) ||
                JavaArray.get(selections, c)
            ) {
                triangleIndexes[3 * i + 0] = -1;
                triangleIndexes[3 * i + 1] = -1;
                triangleIndexes[3 * i + 2] = -1;
            }
        }

        //-----------------------------------------------------------------
        this.compact();

        //-----------------------------------------------------------------
        this.vertexSelections = null;

        this.calculateNormals();
    }

    /**
    @param cutEdges pairs of old vertices, one for each new vertex
    @param cutParameters position of each new vertex in its pair, from 0 at
    the first vertex to 1 at the second one
    @return the attributes with the interpolated ones of the new vertices at
    the end, or null if there are no attributes for all the old vertices
    */
    private appendCutVertices(
        values: Float64Array | null,
        size: number,
        cutEdges: ArrayListOfInts,
        cutParameters: ArrayListOfDoubles,
    ): Float64Array | null {
        const n = this.getNumVertices();

        if (values === null || values.length !== size * n) {
            return null;
        }

        const newValues = this.getArrayAllocator().allocateFloat64(size * (n + cutParameters.size()));

        newValues.set(values);
        for (let i = 0; i < cutParameters.size(); i++) {
            const t = cutParameters.get(i);
            for (let k = 0; k < size; k++) {
                const a = values[size * cutEdges.get(2 * i) + k]!;
                const b = values[size * cutEdges.get(2 * i + 1) + k]!;
                newValues[size * (n + i) + k] = a + (b - a) * t;
            }
        }
        return newValues;
    }

    /**
    Given current mesh and a plane p, this method modifies the current mesh,
    leaving on it only the triangles which lies on the INSIDE part of the
    plane `p`. For triangles cutting the plane, new triangles are generated,
    with the same orientation, colors, texture coordinates, material and
    texture. Triangles on the plane are kept, except the ones with the
    normal of the plane. The normals are calculated again, and the tangents
    and binormals are removed.
    */
    public slice(p: InfinitePlane): void {
        this.accelerationStructure = null;

        let i: number;
        let k: number;
        const OUTSIDE = TriangleMesh.OUTSIDE;
        const INSIDE = TriangleMesh.INSIDE;
        const nv = this.getNumVertices();
        const nt = this.getNumTriangles();
        const p0: Vector3Dd[] = [];
        const p1: Vector3Dd[] = [];
        const p2: Vector3Dd[] = [];
        // Number of new triangles before each old triangle
        const triangleMap: number[] = new Array<number>(nt + 1).fill(0);
        const newTriangles = new ArrayListOfInts(10);
        const cutEdges = new ArrayListOfInts(10);
        const cutParameters = new ArrayListOfDoubles(10);

        //- Clip each triangle --------------------------------------------
        for (i = 0; i < nt; i++) {
            triangleMap[i] = newTriangles.size() / 3;
            if (!this.getTrianglePoints(i, p0, p1, p2)) {
                continue;
            }
            const indexes = this.triangleIndexes!;
            const corners = [p0[0]!, p1[0]!, p2[0]!];
            const sides = corners.map((corner) => p.doContainmentTestHalfSpace(corner, VSDK.EPSILON));
            const part: number[] = [];

            if (!sides.includes(INSIDE) && sides.includes(OUTSIDE)) {
                continue;
            }
            if (
                !sides.includes(INSIDE) &&
                corners[1]!
                    .subtract(corners[0]!)
                    .crossProduct(corners[2]!.subtract(corners[0]!))
                    .dotProduct(p.getNormal()) > 0
            ) {
                continue;
            }

            for (k = 0; k < 3; k++) {
                const next = (k + 1) % 3;

                if (sides[k] !== OUTSIDE) {
                    part.push(indexes[3 * i + k]!);
                }
                if (
                    (sides[k] === INSIDE && sides[next] === OUTSIDE) ||
                    (sides[k] === OUTSIDE && sides[next] === INSIDE)
                ) {
                    // Always from the inside to the outside, so the two
                    // triangles of an edge are cut at the same point
                    const inner = sides[k] === INSIDE ? k : next;
                    const outer = sides[k] === INSIDE ? next : k;
                    const innerDistance = p.pointDistance(corners[inner]!);
                    const outerDistance = p.pointDistance(corners[outer]!);

                    part.push(nv + cutParameters.size());
                    cutEdges.add(indexes[3 * i + inner]!);
                    cutEdges.add(indexes[3 * i + outer]!);
                    cutParameters.add(innerDistance / (innerDistance - outerDistance));
                }
            }
            for (k = 2; k < part.length; k++) {
                newTriangles.add(part[0]!);
                newTriangles.add(part[k - 1]!);
                newTriangles.add(part[k]!);
            }
        }
        triangleMap[nt] = newTriangles.size() / 3;

        //- Build the new arrays ------------------------------------------
        const newPositions = this.appendCutVertices(this.vertexPositions, 3, cutEdges, cutParameters);

        this.vertexColors = this.appendCutVertices(this.vertexColors, 3, cutEdges, cutParameters);
        this.vertexUvs = this.appendCutVertices(this.vertexUvs, 2, cutEdges, cutParameters);
        this.vertexPositions = newPositions;
        this.vertexNormals = null;
        this.vertexBinormals = null;
        this.vertexTangents = null;
        this.vertexSelections = null;
        this.initTriangleArrays(triangleMap[nt]);
        for (i = 0; i < newTriangles.size(); i++) {
            this.triangleIndexes![i] = newTriangles.get(i);
        }
        this.materialRanges = TriangleMesh.moveRanges(this.materialRanges, triangleMap);
        this.textureRanges = TriangleMesh.moveRanges(this.textureRanges, triangleMap);

        this.compact();
        this.calculateNormals();
    }

    private static nonNull<T>(value: T | null): T {
        if (value === null) {
            throw new NullPointerException();
        }
        return value;
    }
}

import { VSDK } from "../../../common/VSDK.js";
import { CoordinateAxis } from "../../../common/linealAlgebra/CoordinateAxis.js";
import { Vector2Dd } from "../../../common/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
import { Logger } from "../../../common/logging/Logger.js";
import type { ArrayList } from "../../../../../java/util/ArrayList.js";
import { MgfError } from "./MgfError.js";
import { _MgfEntity } from "./_MgfEntity.js";
import { _MgfEntityControl } from "./_MgfEntityControl.js";
import { _MgfMaterialEntitySupport } from "./_MgfMaterialEntitySupport.js";
import { _MgfObjectNameSupport } from "./_MgfObjectNameSupport.js";
import type { _MgfReaderState } from "./_MgfReaderState.js";
import { _MgfTessellationMath } from "./_MgfTessellationMath.js";
import { _MgfTokenValidator } from "./_MgfTokenValidator.js";
import type { _MgfTransformContext } from "./_MgfTransformContext.js";
import { _MgfTransformationSupport } from "./_MgfTransformationSupport.js";
import type { _MgfVertexContext } from "./_MgfVertexContext.js";
import { _MgfVitralPrimitiveTessellator } from "./_MgfVitralPrimitiveTessellator.js";

export class _MgfVertexFaceEntitySupport {
    private static readonly MAXIMUM_FACE_VERTICES = 100;

    private constructor() {}

    private static transformXid(xf: _MgfTransformContext | null): number {
        return xf === null ? 0 : xf.getId();
    }

    /**
    Turns a surface primitive (sphere, torus, cylinder, ring, cone or prism)
    into faces, through the VITRAL geometry of _MgfVitralPrimitiveTessellator
    */
    private static doDiscreteConic(argv: ArrayList<string>, state: _MgfReaderState): number {
        const en = _MgfEntity.number(argv.get(0));
        switch (en) {
            case _MgfEntity.SPHERE:
                return _MgfVitralPrimitiveTessellator.handleSphere(argv, state);
            case _MgfEntity.TORUS:
                return _MgfVitralPrimitiveTessellator.handleTorus(argv, state);
            case _MgfEntity.CYLINDER:
                return _MgfVitralPrimitiveTessellator.handleCylinder(argv, state);
            case _MgfEntity.RING:
                return _MgfVitralPrimitiveTessellator.handleRing(argv, state);
            case _MgfEntity.CONE:
                return _MgfVitralPrimitiveTessellator.handleCone(argv, state);
            case _MgfEntity.PRISM:
                return _MgfVitralPrimitiveTessellator.handlePrism(argv, state);
            default:
                Logger.reportMessage(
                    null,
                    Logger.FATAL_ERROR,
                    "mgf.c: doDiscreteConic",
                    `Unsupported geometry entity number ${en}`,
                );
        }
        return MgfError.MGF_ERROR_UNKNOWN_ENTITY; // Not reached: a FATAL_ERROR report throws
    }

    /**
    Returns the scene builder handle of the vertex with the given name, under the
    current transform, and its transformed point (in point[0]); -1 when the
    name is undefined.
    The builder gets a new vertex when the named one is new or changed, when the
    transform changed since its last use, or when it has no normal
    */
    private static getVertex(name: string, state: _MgfReaderState, point: Vector3Dd[], epsilon: number): number {
        const vp = _MgfVertexFaceEntitySupport.getNamedVertex(name, state);
        if (vp === null) {
            return -1;
        }
        const transformId = _MgfVertexFaceEntitySupport.transformXid(state.getTransforms().getCurrent());
        if (
            vp.getBuilderVertex() < 0 ||
            vp.getClock() >= 1 ||
            vp.getTransformId() !== transformId ||
            _MgfTessellationMath.isNull(vp.getNormal(), epsilon)
        ) {
            // New vertex, or updated vertex or same vertex, but other transform, or
            // vertex without normal: create a new Vertex
            let handle: number;
            const vert = _MgfTransformationSupport.mgfTransformPoint(vp.getPoint(), state);
            if (_MgfTessellationMath.isNull(vp.getNormal(), epsilon)) {
                handle = state.getGeometry().getSceneBuilder().addVertex(vert, null);
            } else {
                const norm = _MgfTransformationSupport.mgfTransformVector(vp.getNormal(), state);
                handle = state.getGeometry().getSceneBuilder().addVertex(vert, norm);
            }
            vp.setBuilderVertex(handle, vert, transformId);
        }
        vp.markUsed();
        point[0] = vp.getBuilderPoint();
        return vp.getBuilderVertex();
    }

    /**
    Gives the scene builder a triangle (vertex3 < 0) or a quadrilateral, with its
    back face when the current material is two-sided
    */
    private static addFace(
        vertex0: number,
        vertex1: number,
        vertex2: number,
        vertex3: number,
        twoSided: boolean,
        state: _MgfReaderState,
    ): void {
        const vertexHandles = [vertex0, vertex1, vertex2, vertex3];
        const current = state.getTransforms().getCurrent();
        const reversed = current !== null && current.isReversed();
        state
            .getGeometry()
            .getSceneBuilder()
            .addFace(vertex3 < 0 ? 3 : 4, vertexHandles, reversed, twoSided);
    }

    /**
    Computes the normal to the patch plane
    @return the normal, or null for a degenerate polygon
    */
    private static faceNormal(numberOfVertices: number, points: Vector3Dd[], epsilon: number): Vector3Dd | null {
        let cur: Vector3Dd;
        let n: Vector3Dd;
        n = new Vector3Dd(0, 0, 0);
        cur = points[numberOfVertices - 1]!.subtract(points[0]!);
        for (let i = 0; i < numberOfVertices; i++) {
            const prev = cur;
            cur = points[i]!.subtract(points[0]!);
            n = n.withX(n.x() + (prev.y() - cur.y()) * (prev.z() + cur.z()));
            n = n.withY(n.y() + (prev.z() - cur.z()) * (prev.x() + cur.x()));
            n = n.withZ(n.z() + (prev.x() - cur.x()) * (prev.y() + cur.y()));
        }
        const localNorm = n.length();
        if (localNorm < epsilon) {
            // Degenerate normal --> degenerate polygon
            return null;
        }
        return n.multiplyByInverse(localNorm, epsilon);
    }

    /**
    Given a vector p in 3D space and an index i, which is X, Y
    or Z, projects the vector on the YZ, XZ or XY plane respectively
    */
    private static vectorProject(p: Vector3Dd, i: CoordinateAxis): Vector2Dd {
        let r = new Vector2Dd();
        switch (i) {
            case CoordinateAxis.X:
                r = r.withX(p.y());
                r = r.withY(p.z());
                break;
            case CoordinateAxis.Y:
                r = r.withX(p.x());
                r = r.withY(p.z());
                break;
            case CoordinateAxis.Z:
                r = r.withX(p.x());
                r = r.withY(p.y());
                break;
            default:
                break;
        }
        return r;
    }

    /**
    Tests whether the polygon is convex or concave. This is accomplished by projecting
    onto the coordinate plane "most parallel" to the polygon and checking the signs
    the cross product of succeeding edges: the signs are all equal for a convex polygon
    */
    private static faceIsConvex(numberOfVertices: number, points: Vector3Dd[], normal: Vector3Dd): boolean {
        const v2d: Vector2Dd[] = [];
        let p: Vector2Dd;
        let c: Vector2Dd;
        let i: number;
        const index = normal.dominantAxis() as CoordinateAxis;
        for (i = 0; i < numberOfVertices; i++) {
            v2d[i] = _MgfVertexFaceEntitySupport.vectorProject(points[i]!, index);
        }
        p = new Vector2Dd(v2d[3]!.x - v2d[2]!.x, v2d[3]!.y - v2d[2]!.y);
        c = new Vector2Dd(v2d[0]!.x - v2d[3]!.x, v2d[0]!.y - v2d[3]!.y);
        const sign = p.x * c.y > c.x * p.y ? 1 : -1;
        for (i = 1; i < numberOfVertices; i++) {
            p = new Vector2Dd(c.x, c.y);
            c = new Vector2Dd(v2d[i]!.x - v2d[i - 1]!.x, v2d[i]!.y - v2d[i - 1]!.y);
            if ((p.x * c.y > c.x * p.y ? 1 : -1) !== sign) {
                return false;
            }
        }
        return true;
    }

    /**
    Returns true if the 2D point p is inside the 2D triangle p1-p2-p3
    */
    private static pointInsideTriangle2D(
        p: Vector2Dd,
        p1: Vector2Dd,
        p2: Vector2Dd,
        p3: Vector2Dd,
        epsilon: number,
    ): boolean {
        // From Graphics Gems I, Didier Badouel, An Efficient Ray-Polygon Intersection, p390
        const u0 = p.x - p1.x;
        const v0 = p.y - p1.y;
        const u1 = p2.x - p1.x;
        const v1 = p2.y - p1.y;
        const u2 = p3.x - p1.x;
        const v2 = p3.y - p1.y;
        let a = 10.0;
        let b = 10.0; // Values large enough so the result would be false
        if (Math.abs(u1) < epsilon) {
            if (Math.abs(u2) > epsilon && Math.abs(v1) > epsilon) {
                b = u0 / u2;
                if (b < epsilon || b > 1.0 - epsilon) {
                    return false;
                } else {
                    a = (v0 - b * v2) / v1;
                }
            }
        } else {
            b = v2 * u1 - u2 * v1;
            if (Math.abs(b) > epsilon) {
                b = (v0 * u1 - u0 * v1) / b;
                if (b < epsilon || b > 1.0 - epsilon) {
                    return false;
                } else {
                    a = (u0 - b * u2) / u1;
                }
            }
        }
        return a >= epsilon && a <= 1.0 - epsilon && a + b <= 1.0 - epsilon;
    }

    /**
    Returns true if the 2D segments p1-p2 and p3-p4 intersect
    */
    private static segmentsIntersect2D(
        p1: Vector2Dd,
        p2: Vector2Dd,
        p3: Vector2Dd,
        p4: Vector2Dd,
        epsilon: number,
    ): boolean {
        let a: number;
        let b: number;
        let c: number;
        let coLinear = false;
        // From Graphics Gems II, Mukesh Prasad, Intersection of Line Segments, p7
        let du = Math.abs(p2.x - p1.x);
        let dv = Math.abs(p2.y - p1.y);
        if (du > epsilon || dv > epsilon) {
            if (dv > du) {
                a = 1.0;
                b = -(p2.x - p1.x) / (p2.y - p1.y);
                c = -(p1.x + b * p1.y);
            } else {
                a = -(p2.y - p1.y) / (p2.x - p1.x);
                b = 1.0;
                c = -(a * p1.x + p1.y);
            }
            const r3 = a * p3.x + b * p3.y + c;
            const r4 = a * p4.x + b * p4.y + c;
            if (Math.abs(r3) < epsilon && Math.abs(r4) < epsilon) {
                coLinear = true;
            } else if ((r3 > -epsilon && r4 > -epsilon) || (r3 < epsilon && r4 < epsilon)) {
                return false;
            }
        }
        if (!coLinear) {
            du = Math.abs(p4.x - p3.x);
            dv = Math.abs(p4.y - p3.y);
            if (du > epsilon || dv > epsilon) {
                if (dv > du) {
                    a = 1.0;
                    b = -(p4.x - p3.x) / (p4.y - p3.y);
                    c = -(p3.x + b * p3.y);
                } else {
                    a = -(p4.y - p3.y) / (p4.x - p3.x);
                    b = 1.0;
                    c = -(a * p3.x + p3.y);
                }
                const r1 = a * p1.x + b * p1.y + c;
                const r2 = a * p2.x + b * p2.y + c;
                if (Math.abs(r1) < epsilon && Math.abs(r2) < epsilon) {
                    coLinear = true;
                } else if ((r1 > -epsilon && r2 > -epsilon) || (r1 < epsilon && r2 < epsilon)) {
                    return false;
                }
            }
        }
        if (!coLinear) {
            return true;
        }
        return false; // Co-linear segments never intersect: do as if they are always
        // a bit apart from each other
    }

    /**
    Handles concave faces and faces with > 4 vertices. This routine started as an
    ANSI-C version of face2tri, but I changed it a lot to make it more robust.
    Inspiration comes from Burger and Gillis, Interactive Computer Graphics and
    the (indispensable) Graphics Gems books
    */
    private static doComplexFace(
        n: number,
        v: number[],
        points: Vector3Dd[],
        twoSided: boolean,
        state: _MgfReaderState,
        epsilon: number,
    ): void {
        let center: Vector3Dd;
        center = new Vector3Dd(0.0, 0.0, 0.0);
        for (let i = 0; i < n; i++) {
            center = center.add(points[i]!);
        }
        center = center.multiplyByInverse(n, epsilon);
        let maxD = center.distance(points[0]!);
        let max = 0;
        for (let i = 1; i < n; i++) {
            const d = center.distance(points[i]!);
            if (d > maxD) {
                maxD = d;
                max = i;
            }
        }
        const out: boolean[] = new Array<boolean>(_MgfVertexFaceEntitySupport.MAXIMUM_FACE_VERTICES + 1).fill(false);
        let p1 = max;
        let p0 = p1 - 1;
        if (p0 < 0) {
            p0 = n - 1;
        }
        let p2 = (p1 + 1) % n;
        let normal = points[p2]!.subtract(points[p1]!).crossProduct(points[p0]!.subtract(points[p1]!));
        normal = normal.normalized(epsilon);
        const index = normal.dominantAxis() as CoordinateAxis;
        const q: Vector2Dd[] = [];
        for (let i = 0; i < n; i++) {
            q[i] = _MgfVertexFaceEntitySupport.vectorProject(points[i]!, index);
        }
        let good = false;
        let corners = n;
        let nn: Vector3Dd;
        p0 = -1;
        while (corners >= 3) {
            const start = p0;
            let d = 0.0;
            let a = 0.0;
            do {
                p0 = (p0 + 1) % n;
                while (out[p0]) {
                    p0 = (p0 + 1) % n;
                }
                p1 = (p0 + 1) % n;
                while (out[p1]) {
                    p1 = (p1 + 1) % n;
                }
                p2 = (p1 + 1) % n;
                while (out[p2]) {
                    p2 = (p2 + 1) % n;
                }
                if (p0 === start) {
                    break;
                }
                nn = points[p2]!.subtract(points[p1]!).crossProduct(points[p0]!.subtract(points[p1]!));
                a = nn.length();
                nn = nn.multiplyByInverse(a, epsilon);
                d = nn.distance(normal);
                good = true;
                if (d <= 1.0) {
                    for (let i = 0; i < n && good; i++) {
                        if (out[i] || v[i] === v[p0] || v[i] === v[p1] || v[i] === v[p2]) {
                            continue;
                        }
                        if (_MgfVertexFaceEntitySupport.pointInsideTriangle2D(q[i]!, q[p0]!, q[p1]!, q[p2]!, epsilon)) {
                            good = false;
                        }
                        const j = (i + 1) % n;
                        if (out[j] || v[j] === v[p0]) {
                            continue;
                        }
                        if (_MgfVertexFaceEntitySupport.segmentsIntersect2D(q[p2]!, q[p0]!, q[i]!, q[j]!, epsilon)) {
                            good = false;
                        }
                    }
                }
            } while (d > 1.0 || !good);
            if (p0 === start) {
                _MgfEntityControl.doError("mis-built polygonal face", state);
                return; // Don't stop parsing the input however
            }
            if (Math.abs(a) > epsilon) {
                // Avoid degenerate faces
                _MgfVertexFaceEntitySupport.addFace(v[p0]!, v[p1]!, v[p2]!, -1, twoSided, state);
            }
            out[p1] = true;
            corners--;
        }
    }

    public static handleFaceEntity(argv: ArrayList<string>, state: _MgfReaderState): number {
        const argc = argv.size();
        if (argc < 4) {
            _MgfEntityControl.doError("too few vertices in face", state);
            return MgfError.MGF_OK; // Don't stop parsing the input
        }
        if (argc - 1 > _MgfVertexFaceEntitySupport.MAXIMUM_FACE_VERTICES) {
            _MgfEntityControl.doWarning("too many vertices in face (more than 100), skipped", state);
            return MgfError.MGF_OK; // No reason to stop parsing the input
        }
        // A new surface when the material changes, or when there is none (after
        // the end of an empty object)
        if (
            !state.getGeometry().isInComplex() &&
            (!state.getGeometry().isInSurface() ||
                _MgfMaterialEntitySupport.mgfMaterialChanged(state.getMaterialSelection().getCurrentMaterial(), state))
        ) {
            if (state.getGeometry().isInSurface()) {
                _MgfObjectNameSupport.mgfObjectSurfaceDone(state);
            }
            _MgfObjectNameSupport.mgfObjectNewSurface(state);
            _MgfMaterialEntitySupport.mgfGetCurrentMaterial(state.getConfiguration().isSingleSided(), state);
        }
        const v: number[] = new Array<number>(_MgfVertexFaceEntitySupport.MAXIMUM_FACE_VERTICES + 1).fill(0);
        const points: Vector3Dd[] = [];
        const point: Vector3Dd[] = [new Vector3Dd()];
        const twoSided = !state.getMaterialSelection().getCurrentMaterial().isSided();
        for (let i = 0; i < argc - 1; i++) {
            v[i] = _MgfVertexFaceEntitySupport.getVertex(argv.get(i + 1), state, point, VSDK.EPSILON);
            if (v[i]! < 0) {
                // This is however a reason to stop parsing the input
                return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
            }
            points[i] = point[0]!;
            if (twoSided) {
                state.getGeometry().getSceneBuilder().addBackVertex(v[i]!);
            }
        }
        const normal = _MgfVertexFaceEntitySupport.faceNormal(argc - 1, points, VSDK.EPSILON);
        if (normal === null) {
            _MgfEntityControl.doWarning("degenerate face", state);
            return MgfError.MGF_OK; // Just ignore the generated face
        }
        if (argc === 4) {
            // Triangles
            _MgfVertexFaceEntitySupport.addFace(v[0]!, v[1]!, v[2]!, -1, twoSided, state);
        } else if (
            argc === 5 &&
            (state.getGeometry().isInComplex() || _MgfVertexFaceEntitySupport.faceIsConvex(argc - 1, points, normal))
        ) {
            // Convex quadrilaterals
            _MgfVertexFaceEntitySupport.addFace(v[0]!, v[1]!, v[2]!, v[3]!, twoSided, state);
        } else {
            // Concave quadrilaterals and more than 4 vertices
            _MgfVertexFaceEntitySupport.doComplexFace(argc - 1, v, points, twoSided, state, VSDK.EPSILON);
        }
        return MgfError.MGF_OK;
    }

    public static handleSurfaceEntity(argv: ArrayList<string>, state: _MgfReaderState): number {
        if (state.getGeometry().isInComplex()) {
            // mgfEntitySphere calls mgfEntityCone
            return _MgfVertexFaceEntitySupport.doDiscreteConic(argv, state);
        } else {
            state.getGeometry().setInComplex(true);
            if (state.getGeometry().isInSurface()) {
                _MgfObjectNameSupport.mgfObjectSurfaceDone(state);
            }
            _MgfObjectNameSupport.mgfObjectNewSurface(state);
            _MgfMaterialEntitySupport.mgfGetCurrentMaterial(state.getConfiguration().isSingleSided(), state);
            const errcode = _MgfVertexFaceEntitySupport.doDiscreteConic(argv, state);
            _MgfObjectNameSupport.mgfObjectSurfaceDone(state);
            state.getGeometry().setInComplex(false);
            return errcode;
        }
    }

    /**
    Handle a vertex entity
    */
    public static handleVertexEntity(av: ArrayList<string>, state: _MgfReaderState): number {
        const ac = av.size();
        const vertices = state.getVertices();
        let currentVertexContext: _MgfVertexContext | null = vertices.getCurrentVertex();
        let templateVertex: _MgfVertexContext | null;
        switch (_MgfEntity.number(av.get(0))) {
            case _MgfEntity.VERTEX:
                // get/set vertex context
                if (ac > 4) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (ac === 1) {
                    // Set unnamed vertex context
                    vertices.selectUnnamed();
                    return MgfError.MGF_OK;
                }
                if (!_MgfTokenValidator.isName(av.get(1))) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentVertexContext = vertices.find(av.get(1)); // Lookup context
                vertices.setCurrent(currentVertexContext);
                if (ac === 2) {
                    // Re-establish previous context
                    if (currentVertexContext === null) {
                        return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                    }
                    return MgfError.MGF_OK;
                }
                if (av.get(2) !== "=") {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                if (currentVertexContext === null) {
                    // Create new vertex context
                    currentVertexContext = vertices.create(av.get(1));
                    vertices.setCurrent(currentVertexContext);
                }
                if (ac === 3) {
                    // Use default template
                    currentVertexContext.assign(vertices.getDefaultVertexContext());
                    return MgfError.MGF_OK;
                }
                templateVertex = vertices.find(av.get(3)); // Lookup template
                if (templateVertex === null) {
                    return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                }
                currentVertexContext.assign(templateVertex);
                currentVertexContext.markChanged();
                return MgfError.MGF_OK;
            case _MgfEntity.MGF_POINT:
                // Set point
                if (ac !== 4) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (
                    !_MgfTokenValidator.isFloat(av.get(1)) ||
                    !_MgfTokenValidator.isFloat(av.get(2)) ||
                    !_MgfTokenValidator.isFloat(av.get(3))
                ) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                currentVertexContext!.setPoint(
                    new Vector3Dd(
                        _MgfTokenValidator.parseFloat(av.get(1)),
                        _MgfTokenValidator.parseFloat(av.get(2)),
                        _MgfTokenValidator.parseFloat(av.get(3)),
                    ),
                );
                return MgfError.MGF_OK;
            case _MgfEntity.MGF_NORMAL: {
                // Set normal
                if (ac !== 4) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (
                    !_MgfTokenValidator.isFloat(av.get(1)) ||
                    !_MgfTokenValidator.isFloat(av.get(2)) ||
                    !_MgfTokenValidator.isFloat(av.get(3))
                ) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                const normal = [
                    new Vector3Dd(
                        _MgfTokenValidator.parseFloat(av.get(1)),
                        _MgfTokenValidator.parseFloat(av.get(2)),
                        _MgfTokenValidator.parseFloat(av.get(3)),
                    ),
                ];
                _MgfTessellationMath.normalizeAndGivePreviousNorm(normal, VSDK.EPSILON);
                currentVertexContext!.setNormal(normal[0]!);
                return MgfError.MGF_OK;
            }
            default:
                break;
        }
        return MgfError.MGF_ERROR_UNKNOWN_ENTITY;
    }

    /**
    Get a named vertex
    */
    public static getNamedVertex(name: string, state: _MgfReaderState): _MgfVertexContext | null {
        return state.getVertices().find(name);
    }

    public static initGeometryContextTables(state: _MgfReaderState): void {
        state.getVertices().reset();
    }
}

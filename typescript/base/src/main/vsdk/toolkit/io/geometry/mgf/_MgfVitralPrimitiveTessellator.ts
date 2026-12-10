import { VSDK } from "../../../common/VSDK.js";
import { Vector2Dd } from "../../../common/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
import { Cone } from "../../../environment/geometry/volume/Cone.js";
import { Prism } from "../../../environment/geometry/volume/Prism.js";
import { Sphere } from "../../../environment/geometry/volume/Sphere.js";
import { Torus } from "../../../environment/geometry/volume/Torus.js";
import { Tube } from "../../../environment/geometry/volume/Tube.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { MgfError } from "./MgfError.js";
import { _MgfBoundaryFaceEmitter } from "./_MgfBoundaryFaceEmitter.js";
import { _MgfEntity } from "./_MgfEntity.js";
import { _MgfEntityControl } from "./_MgfEntityControl.js";
import type { _MgfReaderState } from "./_MgfReaderState.js";
import { _MgfSurfaceNormalModel } from "./_MgfSurfaceNormalModel.js";
import { _MgfTessellationMath } from "./_MgfTessellationMath.js";
import { _MgfTokenValidator } from "./_MgfTokenValidator.js";
import type { _MgfVertexContext } from "./_MgfVertexContext.js";
import { _MgfVertexFaceEntitySupport } from "./_MgfVertexFaceEntitySupport.js";

/**
Handlers of the MGF surface primitives (`sph`, `cyl`, `cone`, `torus`,
`ring` and `prism`) that build each one as the matching VITRAL geometry
(`Sphere`, `Cone`, `Torus`, `Tube.createWasherLamina` and `Prism`),
export it to a `PolyhedralBoundedSolid` and turn its faces into MGF faces
(see `_MgfBoundaryFaceEmitter`).
The tessellation follows the classic MGF one: 4 * n divisions around each
circle and 2 * n along the meridians of the sphere, for n quarter circle
divisions, quadrilaterals with triangle fans at the poles and apexes, open
cones and cylinders, and the vertex normals of `_MgfSurfaceNormalModel`.
The local frame of each primitive is the one of the classic tessellation
(`_MgfTessellationMath.mgfMakeAxes` on the axis of the primitive), so the
vertices are at the same angles.
VITRAL primitives have positive sizes: an MGF primitive with negative radii
(whose surface faces inwards) is built with the absolute values and its
faces are turned inside out.
*/
export class _MgfVitralPrimitiveTessellator {
    private constructor() {}

    private static circleDivisions(state: _MgfReaderState): number {
        return 4 * Math.max(1, state.getConfiguration().getQuarterCircleDivisions());
    }

    /**
    sph center radius
    */
    public static handleSphere(argumentValues: ArrayList<string>, state: _MgfReaderState): number {
        const argumentCount = argumentValues.size();
        if (argumentCount !== 3) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        const center = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(1), state);
        if (center === null) {
            return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if (!_MgfTokenValidator.isFloat(argumentValues.get(2))) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        const radius = _MgfTokenValidator.parseFloat(argumentValues.get(2));
        if (Math.abs(radius) <= VSDK.EPSILON) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }

        // As the classic tessellation, the axis of the sphere is +Z
        const w = new Vector3Dd(0.0, 0.0, 1.0);
        const axes = _MgfTessellationMath.mgfMakeAxes(w, VSDK.EPSILON);

        const n = _MgfVitralPrimitiveTessellator.circleDivisions(state);
        const sphere = new Sphere(Math.abs(radius));
        const solid = sphere.exportToPolyhedralBoundedSolid(n, Math.trunc(n / 2));
        const emitter = new _MgfBoundaryFaceEmitter(center.getPoint(), axes[0]!, axes[1]!, w, radius < 0.0);
        return emitter.emitSolid(solid, _MgfSurfaceNormalModel.sphere(), state, VSDK.EPSILON);
    }

    /**
    cyl bottomCenter radius topCenter: a cone with equal radii
    */
    public static handleCylinder(argumentValues: ArrayList<string>, state: _MgfReaderState): number {
        const argumentCount = argumentValues.size();
        if (argumentCount !== 4) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        const coneArguments = new ArrayList<string>(5);
        coneArguments.add(_MgfEntity.name(_MgfEntity.CONE));
        coneArguments.add(argumentValues.get(1));
        coneArguments.add(argumentValues.get(2));
        coneArguments.add(argumentValues.get(3));
        coneArguments.add(argumentValues.get(2));
        return _MgfVitralPrimitiveTessellator.handleCone(coneArguments, state);
    }

    /**
    cone center1 radius1 center2 radius2: the open lateral surface of a cone.
    Radii of opposite signs are illegal, one radius may be 0 (the apex) and
    negative radii turn the surface inwards
    */
    public static handleCone(argumentValues: ArrayList<string>, state: _MgfReaderState): number {
        const argumentCount = argumentValues.size();
        if (argumentCount !== 5) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        const v1Context = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(1), state);
        const v2Context = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(3), state);
        if (v1Context === null || v2Context === null) {
            return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if (!_MgfTokenValidator.isFloat(argumentValues.get(2)) || !_MgfTokenValidator.isFloat(argumentValues.get(4))) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        let radius1 = _MgfTokenValidator.parseFloat(argumentValues.get(2));
        radius1 = _MgfTessellationMath.roundDeltaToZero(radius1, VSDK.EPSILON);
        let radius2 = _MgfTokenValidator.parseFloat(argumentValues.get(4));
        radius2 = _MgfTessellationMath.roundDeltaToZero(radius2, VSDK.EPSILON);
        if (radius1 === 0.0 && radius2 === 0.0) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        if (radius1 !== 0.0 && radius2 !== 0.0 && radius1 < 0.0 !== radius2 < 0.0) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        // The base of the VITRAL cone is the end with the non zero radius,
        // the classic tessellation took the end 2 when it could
        if (radius2 === 0.0) {
            return _MgfVitralPrimitiveTessellator.emitCone(
                v1Context.getPoint(),
                radius1,
                v2Context.getPoint(),
                radius2,
                state,
                VSDK.EPSILON,
            );
        }
        return _MgfVitralPrimitiveTessellator.emitCone(
            v2Context.getPoint(),
            radius2,
            v1Context.getPoint(),
            radius1,
            state,
            VSDK.EPSILON,
        );
    }

    private static emitCone(
        bottomCenter: Vector3Dd,
        bottomRadius: number,
        topCenter: Vector3Dd,
        topRadius: number,
        state: _MgfReaderState,
        epsilon: number,
    ): number {
        const w = [
            new Vector3Dd(
                topCenter.x() - bottomCenter.x(),
                topCenter.y() - bottomCenter.y(),
                topCenter.z() - bottomCenter.z(),
            ),
        ];
        const height = _MgfTessellationMath.normalizeAndGivePreviousNorm(w, epsilon);
        if (_MgfTessellationMath.doubleEqual(height, 0.0, epsilon)) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        const axes = _MgfTessellationMath.mgfMakeAxes(w[0]!, epsilon);
        const inwards = bottomRadius < 0.0;
        const bottom = Math.abs(bottomRadius);
        const top = Math.abs(topRadius);
        const cone = new Cone(bottom, top, height);
        const solid = cone.exportToPolyhedralBoundedSolid(
            _MgfVitralPrimitiveTessellator.circleDivisions(state),
            1,
            false,
        );
        const emitter = new _MgfBoundaryFaceEmitter(bottomCenter, axes[0]!, axes[1]!, w[0]!, inwards);
        return emitter.emitSolid(solid, _MgfSurfaceNormalModel.coneLamina(bottom, top, height), state, epsilon);
    }

    /**
    torus center minorRadius maxRadius: the center vertex gives the axis as its
    normal. The distance from the axis goes from the first radius to the second
    one; both negative turn the surface inwards
    */
    public static handleTorus(argumentValues: ArrayList<string>, state: _MgfReaderState): number {
        const argumentCount = argumentValues.size();
        if (argumentCount !== 4) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        const center = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(1), state);
        if (center === null) {
            return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if (_MgfTessellationMath.isNull(center.getNormal(), VSDK.EPSILON)) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        if (!_MgfTokenValidator.isFloat(argumentValues.get(2)) || !_MgfTokenValidator.isFloat(argumentValues.get(3))) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        let minRadius = _MgfTokenValidator.parseFloat(argumentValues.get(2));
        minRadius = _MgfTessellationMath.roundDeltaToZero(minRadius, VSDK.EPSILON);
        const maxRadius = _MgfTokenValidator.parseFloat(argumentValues.get(3));
        if (minRadius === 0.0 || (minRadius > 0.0 ? maxRadius - minRadius : minRadius - maxRadius) <= 0.0) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        const axes = _MgfTessellationMath.mgfMakeAxes(center.getNormal(), VSDK.EPSILON);
        const majorRadius = Math.abs(0.5 * (minRadius + maxRadius));
        const tubeRadius = Math.abs(0.5 * (maxRadius - minRadius));
        const n = _MgfVitralPrimitiveTessellator.circleDivisions(state);
        const torus = new Torus(majorRadius, tubeRadius);
        const solid = torus.exportToPolyhedralBoundedSolid(n, n);
        const emitter = new _MgfBoundaryFaceEmitter(
            center.getPoint(),
            axes[0]!,
            axes[1]!,
            center.getNormal(),
            minRadius < 0.0,
        );
        return emitter.emitSolid(solid, _MgfSurfaceNormalModel.torus(majorRadius), state, VSDK.EPSILON);
    }

    /**
    ring center innerRadius outerRadius: a planar disk (inner radius 0) or
    annulus facing the normal of the center vertex
    */
    public static handleRing(argumentValues: ArrayList<string>, state: _MgfReaderState): number {
        const argumentCount = argumentValues.size();
        if (argumentCount !== 4) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        const center = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(1), state);
        if (center === null) {
            return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if (_MgfTessellationMath.isNull(center.getNormal(), VSDK.EPSILON)) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        if (!_MgfTokenValidator.isFloat(argumentValues.get(2)) || !_MgfTokenValidator.isFloat(argumentValues.get(3))) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        let minRadius = _MgfTokenValidator.parseFloat(argumentValues.get(2));
        minRadius = _MgfTessellationMath.roundDeltaToZero(minRadius, VSDK.EPSILON);
        const maxRadius = _MgfTokenValidator.parseFloat(argumentValues.get(3));
        if (minRadius < 0.0 || maxRadius <= minRadius) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        const axes = _MgfTessellationMath.mgfMakeAxes(center.getNormal(), VSDK.EPSILON);
        const innerRadius = _MgfTessellationMath.doubleEqual(minRadius, 0.0, VSDK.EPSILON) ? 0.0 : minRadius;
        const solid = Tube.createWasherLamina(
            innerRadius,
            maxRadius,
            0.0,
            _MgfVitralPrimitiveTessellator.circleDivisions(state),
            true,
        );
        const emitter = new _MgfBoundaryFaceEmitter(center.getPoint(), axes[0]!, axes[1]!, center.getNormal(), false);
        return emitter.emitSolid(solid, _MgfSurfaceNormalModel.flatLamina(), state, VSDK.EPSILON);
    }

    /**
    prism v1 v2 ... vn length: the polygon v1 .. vn (counterclockwise around its
    normal) extruded `length` units against its normal; a negative length
    extrudes it along the normal, with the surface facing inwards. The walls
    take the normals of the vertices of the polygon, if any of them has one
    */
    public static handlePrism(argumentValues: ArrayList<string>, state: _MgfReaderState): number {
        const argumentCount = argumentValues.size();
        const maximumVertices = _MgfBoundaryFaceEmitter.MAXIMUM_FACE_VERTICES;
        const polygon: _MgfVertexContext[] = [];
        if (argumentCount < 5 || argumentCount - 2 > maximumVertices) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!_MgfTokenValidator.isFloat(argumentValues.get(argumentCount - 1))) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        const length = _MgfTokenValidator.parseFloat(argumentValues.get(argumentCount - 1));
        if (length <= VSDK.EPSILON && length >= -VSDK.EPSILON) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }

        // Normal of the polygon, as the classic tessellation
        const numberOfVertices = argumentCount - 2;
        let hasNormals = false;
        const normal = [new Vector3Dd(0.0, 0.0, 0.0)];
        let previous = new Vector3Dd(0.0, 0.0, 0.0);
        for (let i = 0; i < numberOfVertices; i++) {
            const vertex = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(i + 1), state);
            if (vertex === null) {
                return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
            }
            polygon[i] = vertex;
            if (i === 0) {
                continue;
            }
            if (!_MgfTessellationMath.isNull(vertex.getNormal(), VSDK.EPSILON)) {
                hasNormals = true;
            }
            const current = vertex.getPoint().subtract(polygon[0]!.getPoint());
            normal[0] = normal[0]!.add(previous.crossProduct(current));
            previous = current;
        }
        if (_MgfTessellationMath.normalizeAndGivePreviousNorm(normal, VSDK.EPSILON) === 0.0) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }

        // Local frame: the polygon on z = 0, extruded along +Z
        const w = length > 0.0 ? normal[0]!.multiply(-1.0) : normal[0]!;
        const axes = _MgfTessellationMath.mgfMakeAxes(w, VSDK.EPSILON);
        const u = axes[0]!;
        const v = axes[1]!;
        const emitter = new _MgfBoundaryFaceEmitter(polygon[0]!.getPoint(), u, v, w, length < 0.0);

        const base = new ArrayList<Vector2Dd>();
        for (let i = 0; i < numberOfVertices; i++) {
            const d = polygon[i]!.getPoint().subtract(polygon[0]!.getPoint());
            base.add(new Vector2Dd(d.dotProduct(u), d.dotProduct(v)));
        }
        const prism = new Prism(base, Math.abs(length));
        if (!prism.hasValidParameters()) {
            _MgfEntityControl.doWarning("prism base is not a simple polygon", state);
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        const solid = prism.exportToPolyhedralBoundedSolid();

        const points: Vector3Dd[] = [];
        const normals: Vector3Dd[] = [];
        let errorCode = MgfError.MGF_OK;
        for (let f = 0; f < solid.getPolygonsList().size() && errorCode === MgfError.MGF_OK; f++) {
            const faceSize = _MgfBoundaryFaceEmitter.faceVertices(solid, f, points, maximumVertices);
            if (faceSize < 3) {
                errorCode = MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                break;
            }
            const faceNormal = _MgfBoundaryFaceEmitter.polygonNormal(faceSize, points);
            const wall = Math.abs(faceNormal.z()) < 0.5 * faceNormal.length();
            let faceNormals: Vector3Dd[] | null = null;
            if (hasNormals && wall) {
                // Each wall vertex takes the normal of its polygon vertex
                for (let k = 0; k < faceSize; k++) {
                    let closest = 0;
                    let closestDistance = -1.0;
                    for (let i = 0; i < numberOfVertices; i++) {
                        const dx = points[k]!.x() - base.get(i).x;
                        const dy = points[k]!.y() - base.get(i).y;
                        const distance = dx * dx + dy * dy;
                        if (closestDistance < 0.0 || distance < closestDistance) {
                            closest = i;
                            closestDistance = distance;
                        }
                    }
                    // The classic tessellation kept them as given, also when
                    // the faces are reversed (and so their normals negated)
                    normals[k] =
                        length < 0.0 ? polygon[closest]!.getNormal().multiply(-1.0) : polygon[closest]!.getNormal();
                }
                faceNormals = normals;
            }
            errorCode = emitter.emitFace(faceSize, points, faceNormals, state);
        }
        return errorCode;
    }
}

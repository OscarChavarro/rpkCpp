package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.geometry.volume.Prism;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.geometry.volume.Torus;
import vsdk.toolkit.environment.geometry.volume.Tube;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;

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
public final class _MgfVitralPrimitiveTessellator {
    private static int circleDivisions(_MgfReaderState state)
    {
        return 4 * Math.max(1, state.getConfiguration().getQuarterCircleDivisions());
    }

    /**
    sph center radius
    */
    public static int handleSphere(ArrayList<String> argumentValues, _MgfReaderState state)
    {
        int argumentCount = argumentValues.size();
        if ( argumentCount != 3 ) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        _MgfVertexContext center = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(1), state);
        if ( center == null ) {
            return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if ( !_MgfTokenValidator.isFloat(argumentValues.get(2)) ) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        double radius = _MgfTokenValidator.parseFloat(argumentValues.get(2));
        if ( Math.abs(radius) <= VSDK.EPSILON ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }

        // As the classic tessellation, the axis of the sphere is +Z
        Vector3Dd w = new Vector3Dd(0.0, 0.0, 1.0);
        Vector3Dd[] axes = _MgfTessellationMath.mgfMakeAxes(w, VSDK.EPSILON);

        int n = circleDivisions(state);
        Sphere sphere = new Sphere(Math.abs(radius));
        PolyhedralBoundedSolid solid = sphere.exportToPolyhedralBoundedSolid(n, n / 2);
        _MgfBoundaryFaceEmitter emitter = new _MgfBoundaryFaceEmitter(center.getPoint(), axes[0], axes[1], w, radius < 0.0);
        return emitter.emitSolid(solid, _MgfSurfaceNormalModel.sphere(), state, VSDK.EPSILON);
    }

    /**
    cyl bottomCenter radius topCenter: a cone with equal radii
    */
    public static int handleCylinder(ArrayList<String> argumentValues, _MgfReaderState state)
    {
        int argumentCount = argumentValues.size();
        if ( argumentCount != 4 ) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        ArrayList<String> coneArguments = new ArrayList<String>(5);
        coneArguments.add(_MgfEntity.name(_MgfEntity.CONE));
        coneArguments.add(argumentValues.get(1));
        coneArguments.add(argumentValues.get(2));
        coneArguments.add(argumentValues.get(3));
        coneArguments.add(argumentValues.get(2));
        return handleCone(coneArguments, state);
    }

    /**
    cone center1 radius1 center2 radius2: the open lateral surface of a cone.
    Radii of opposite signs are illegal, one radius may be 0 (the apex) and
    negative radii turn the surface inwards
    */
    public static int handleCone(ArrayList<String> argumentValues, _MgfReaderState state)
    {
        int argumentCount = argumentValues.size();
        if ( argumentCount != 5 ) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        _MgfVertexContext v1Context = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(1), state);
        _MgfVertexContext v2Context = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(3), state);
        if ( v1Context == null || v2Context == null ) {
            return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if ( !_MgfTokenValidator.isFloat(argumentValues.get(2)) || !_MgfTokenValidator.isFloat(argumentValues.get(4)) ) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        double radius1 = _MgfTokenValidator.parseFloat(argumentValues.get(2));
        radius1 = _MgfTessellationMath.roundDeltaToZero(radius1, VSDK.EPSILON);
        double radius2 = _MgfTokenValidator.parseFloat(argumentValues.get(4));
        radius2 = _MgfTessellationMath.roundDeltaToZero(radius2, VSDK.EPSILON);
        if ( radius1 == 0.0 && radius2 == 0.0 ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        if ( radius1 != 0.0 && radius2 != 0.0 && ((radius1 < 0.0) != (radius2 < 0.0)) ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        // The base of the VITRAL cone is the end with the non zero radius,
        // the classic tessellation took the end 2 when it could
        if ( radius2 == 0.0 ) {
            return emitCone(v1Context.getPoint(), radius1, v2Context.getPoint(), radius2, state, VSDK.EPSILON);
        }
        return emitCone(v2Context.getPoint(), radius2, v1Context.getPoint(), radius1, state, VSDK.EPSILON);
    }

    private static int emitCone(
        Vector3Dd bottomCenter,
        double bottomRadius,
        Vector3Dd topCenter,
        double topRadius,
        _MgfReaderState state,
        double epsilon)
    {
        Vector3Dd[] w = {new Vector3Dd(topCenter.x() - bottomCenter.x(), topCenter.y() - bottomCenter.y(), topCenter.z() - bottomCenter.z())};
        double height = _MgfTessellationMath.normalizeAndGivePreviousNorm(w, epsilon);
        if ( _MgfTessellationMath.doubleEqual(height, 0.0, epsilon) ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        Vector3Dd[] axes = _MgfTessellationMath.mgfMakeAxes(w[0], epsilon);
        boolean inwards = bottomRadius < 0.0;
        double bottom = Math.abs(bottomRadius);
        double top = Math.abs(topRadius);
        Cone cone = new Cone(bottom, top, height);
        PolyhedralBoundedSolid solid = cone.exportToPolyhedralBoundedSolid(circleDivisions(state), 1, false);
        _MgfBoundaryFaceEmitter emitter = new _MgfBoundaryFaceEmitter(bottomCenter, axes[0], axes[1], w[0], inwards);
        return emitter.emitSolid(solid, _MgfSurfaceNormalModel.coneLamina(bottom, top, height), state, epsilon);
    }

    /**
    torus center minorRadius maxRadius: the center vertex gives the axis as its
    normal. The distance from the axis goes from the first radius to the second
    one; both negative turn the surface inwards
    */
    public static int handleTorus(ArrayList<String> argumentValues, _MgfReaderState state)
    {
        int argumentCount = argumentValues.size();
        if ( argumentCount != 4 ) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        _MgfVertexContext center = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(1), state);
        if ( center == null ) {
            return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if ( _MgfTessellationMath.isNull(center.getNormal(), VSDK.EPSILON) ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        if ( !_MgfTokenValidator.isFloat(argumentValues.get(2)) || !_MgfTokenValidator.isFloat(argumentValues.get(3)) ) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        double minRadius = _MgfTokenValidator.parseFloat(argumentValues.get(2));
        minRadius = _MgfTessellationMath.roundDeltaToZero(minRadius, VSDK.EPSILON);
        double maxRadius = _MgfTokenValidator.parseFloat(argumentValues.get(3));
        if ( minRadius == 0.0 || (minRadius > 0.0 ? maxRadius - minRadius : minRadius - maxRadius) <= 0.0 ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        Vector3Dd[] axes = _MgfTessellationMath.mgfMakeAxes(center.getNormal(), VSDK.EPSILON);
        double majorRadius = Math.abs(0.5 * (minRadius + maxRadius));
        double tubeRadius = Math.abs(0.5 * (maxRadius - minRadius));
        int n = circleDivisions(state);
        Torus torus = new Torus(majorRadius, tubeRadius);
        PolyhedralBoundedSolid solid = torus.exportToPolyhedralBoundedSolid(n, n);
        _MgfBoundaryFaceEmitter emitter = new _MgfBoundaryFaceEmitter(center.getPoint(), axes[0], axes[1], center.getNormal(), minRadius < 0.0);
        return emitter.emitSolid(solid, _MgfSurfaceNormalModel.torus(majorRadius), state, VSDK.EPSILON);
    }

    /**
    ring center innerRadius outerRadius: a planar disk (inner radius 0) or
    annulus facing the normal of the center vertex
    */
    public static int handleRing(ArrayList<String> argumentValues, _MgfReaderState state)
    {
        int argumentCount = argumentValues.size();
        if ( argumentCount != 4 ) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        _MgfVertexContext center = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(1), state);
        if ( center == null ) {
            return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if ( _MgfTessellationMath.isNull(center.getNormal(), VSDK.EPSILON) ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        if ( !_MgfTokenValidator.isFloat(argumentValues.get(2)) || !_MgfTokenValidator.isFloat(argumentValues.get(3)) ) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        double minRadius = _MgfTokenValidator.parseFloat(argumentValues.get(2));
        minRadius = _MgfTessellationMath.roundDeltaToZero(minRadius, VSDK.EPSILON);
        double maxRadius = _MgfTokenValidator.parseFloat(argumentValues.get(3));
        if ( minRadius < 0.0 || maxRadius <= minRadius ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        Vector3Dd[] axes = _MgfTessellationMath.mgfMakeAxes(center.getNormal(), VSDK.EPSILON);
        double innerRadius = _MgfTessellationMath.doubleEqual(minRadius, 0.0, VSDK.EPSILON) ? 0.0 : minRadius;
        PolyhedralBoundedSolid solid = Tube.createWasherLamina(innerRadius, maxRadius, 0.0, circleDivisions(state), true);
        _MgfBoundaryFaceEmitter emitter = new _MgfBoundaryFaceEmitter(center.getPoint(), axes[0], axes[1], center.getNormal(), false);
        return emitter.emitSolid(solid, _MgfSurfaceNormalModel.flatLamina(), state, VSDK.EPSILON);
    }

    /**
    prism v1 v2 ... vn length: the polygon v1 .. vn (counterclockwise around its
    normal) extruded `length` units against its normal; a negative length
    extrudes it along the normal, with the surface facing inwards. The walls
    take the normals of the vertices of the polygon, if any of them has one
    */
    public static int handlePrism(ArrayList<String> argumentValues, _MgfReaderState state)
    {
        int argumentCount = argumentValues.size();
        int maximumVertices = _MgfBoundaryFaceEmitter.MAXIMUM_FACE_VERTICES;
        _MgfVertexContext[] polygon = new _MgfVertexContext[_MgfBoundaryFaceEmitter.MAXIMUM_FACE_VERTICES];
        if ( argumentCount < 5 || argumentCount - 2 > maximumVertices ) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if ( !_MgfTokenValidator.isFloat(argumentValues.get(argumentCount - 1)) ) {
            return MgfError.MGF_ERROR_ARGUMENT_TYPE;
        }
        double length = _MgfTokenValidator.parseFloat(argumentValues.get(argumentCount - 1));
        if ( length <= VSDK.EPSILON && length >= -VSDK.EPSILON ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }

        // Normal of the polygon, as the classic tessellation
        int numberOfVertices = argumentCount - 2;
        boolean hasNormals = false;
        Vector3Dd[] normal = {new Vector3Dd(0.0, 0.0, 0.0)};
        Vector3Dd previous = new Vector3Dd(0.0, 0.0, 0.0);
        for ( int i = 0; i < numberOfVertices; i++ ) {
            polygon[i] = _MgfVertexFaceEntitySupport.getNamedVertex(argumentValues.get(i + 1), state);
            if ( polygon[i] == null ) {
                return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
            }
            if ( i == 0 ) {
                continue;
            }
            if ( !_MgfTessellationMath.isNull(polygon[i].getNormal(), VSDK.EPSILON) ) {
                hasNormals = true;
            }
            Vector3Dd current = polygon[i].getPoint().subtract(polygon[0].getPoint());
            normal[0] = normal[0].add(previous.crossProduct(current));
            previous = current;
        }
        if ( _MgfTessellationMath.normalizeAndGivePreviousNorm(normal, VSDK.EPSILON) == 0.0 ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }

        // Local frame: the polygon on z = 0, extruded along +Z
        Vector3Dd w = length > 0.0 ? normal[0].multiply(-1.0) : normal[0];
        Vector3Dd[] axes = _MgfTessellationMath.mgfMakeAxes(w, VSDK.EPSILON);
        Vector3Dd u = axes[0];
        Vector3Dd v = axes[1];
        _MgfBoundaryFaceEmitter emitter = new _MgfBoundaryFaceEmitter(polygon[0].getPoint(), u, v, w, length < 0.0);

        ArrayList<Vector2Dd> base = new ArrayList<Vector2Dd>();
        for ( int i = 0; i < numberOfVertices; i++ ) {
            Vector3Dd d = polygon[i].getPoint().subtract(polygon[0].getPoint());
            base.add(new Vector2Dd(d.dotProduct(u), d.dotProduct(v)));
        }
        Prism prism = new Prism(base, Math.abs(length));
        if ( !prism.hasValidParameters() ) {
            _MgfEntityControl.doWarning("prism base is not a simple polygon", state);
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        PolyhedralBoundedSolid solid = prism.exportToPolyhedralBoundedSolid();

        Vector3Dd[] points = new Vector3Dd[_MgfBoundaryFaceEmitter.MAXIMUM_FACE_VERTICES];
        Vector3Dd[] normals = new Vector3Dd[_MgfBoundaryFaceEmitter.MAXIMUM_FACE_VERTICES];
        int errorCode = MgfError.MGF_OK;
        for ( int f = 0; f < solid.getPolygonsList().size() && errorCode == MgfError.MGF_OK; f++ ) {
            int faceSize = _MgfBoundaryFaceEmitter.faceVertices(solid, f, points, maximumVertices);
            if ( faceSize < 3 ) {
                errorCode = MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                break;
            }
            Vector3Dd faceNormal = _MgfBoundaryFaceEmitter.polygonNormal(faceSize, points);
            boolean wall = Math.abs(faceNormal.z()) < 0.5 * faceNormal.length();
            Vector3Dd[] faceNormals = null;
            if ( hasNormals && wall ) {
                // Each wall vertex takes the normal of its polygon vertex
                for ( int k = 0; k < faceSize; k++ ) {
                    int closest = 0;
                    double closestDistance = -1.0;
                    for ( int i = 0; i < numberOfVertices; i++ ) {
                        double dx = points[k].x() - base.get(i).x;
                        double dy = points[k].y() - base.get(i).y;
                        double distance = dx * dx + dy * dy;
                        if ( closestDistance < 0.0 || distance < closestDistance ) {
                            closest = i;
                            closestDistance = distance;
                        }
                    }
                    // The classic tessellation kept them as given, also when
                    // the faces are reversed (and so their normals negated)
                    normals[k] = length < 0.0 ? polygon[closest].getNormal().multiply(-1.0) : polygon[closest].getNormal();
                }
                faceNormals = normals;
            }
            errorCode = emitter.emitFace(faceSize, points, faceNormals, state);
        }
        return errorCode;
    }
}

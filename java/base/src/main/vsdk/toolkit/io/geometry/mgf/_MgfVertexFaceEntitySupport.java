package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.linealAlgebra.CoordinateAxis;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;

public class _MgfVertexFaceEntitySupport {
    private static final int MAXIMUM_FACE_VERTICES = 100;

    private static long transformXid(_MgfTransformContext xf)
    {
        return xf == null ? 0L : xf.getId();
    }

    /**
    Turns a surface primitive (sphere, torus, cylinder, ring, cone or prism)
    into faces, through the VITRAL geometry of _MgfVitralPrimitiveTessellator
    */
    private static int doDiscreteConic(ArrayList<String> argv, _MgfReaderState state)
    {
        int en = _MgfEntity.number(argv.get(0));
        switch ( en ) {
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
                Logger.reportMessage(null, Logger.FATAL_ERROR, "mgf.c: doDiscreteConic", String.format("Unsupported geometry entity number %d", en));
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
    private static int getVertex(String name, _MgfReaderState state, Vector3Dd[] point, double epsilon)
    {
        _MgfVertexContext vp = _MgfVertexFaceEntitySupport.getNamedVertex(name, state);
        if ( vp == null ) {
            return -1;
        }
        long transformId = _MgfVertexFaceEntitySupport.transformXid(state.getTransforms().getCurrent());
        if ( vp.getBuilderVertex() < 0
             || vp.getClock() >= 1
             || vp.getTransformId() != transformId
             || _MgfTessellationMath.isNull(vp.getNormal(), epsilon) ) {
            // New vertex, or updated vertex or same vertex, but other transform, or
            // vertex without normal: create a new Vertex
            int handle;
            Vector3Dd vert = _MgfTransformationSupport.mgfTransformPoint(vp.getPoint(), state);
            if ( _MgfTessellationMath.isNull(vp.getNormal(), epsilon) ) {
                handle = state.getGeometry().getSceneBuilder().addVertex(vert, null);
            }
            else {
                Vector3Dd norm = _MgfTransformationSupport.mgfTransformVector(vp.getNormal(), state);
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
    private static void addFace(int vertex0, int vertex1, int vertex2, int vertex3, boolean twoSided, _MgfReaderState state)
    {
        int[] vertexHandles = {vertex0, vertex1, vertex2, vertex3};
        boolean reversed = state.getTransforms().getCurrent() != null && state.getTransforms().getCurrent().isReversed();
        state.getGeometry().getSceneBuilder().addFace(vertex3 < 0 ? 3 : 4, vertexHandles, reversed, twoSided);
    }

    /**
    Computes the normal to the patch plane
    @return the normal, or null for a degenerate polygon
    */
    private static Vector3Dd faceNormal(int numberOfVertices, Vector3Dd[] points, double epsilon)
    {
        Vector3Dd cur;
        Vector3Dd n;
        n = new Vector3Dd(0, 0, 0);
        cur = points[numberOfVertices - 1].subtract(points[0]);
        for ( int i = 0; i < numberOfVertices; i++ ) {
            Vector3Dd prev = cur;
            cur = points[i].subtract(points[0]);
            n = n.withX(n.x() + ((prev.y() - cur.y()) * (prev.z() + cur.z())));
            n = n.withY(n.y() + ((prev.z() - cur.z()) * (prev.x() + cur.x())));
            n = n.withZ(n.z() + ((prev.x() - cur.x()) * (prev.y() + cur.y())));
        }
        double localNorm = n.length();
        if ( localNorm < epsilon ) {
            // Degenerate normal --> degenerate polygon
            return null;
        }
        return n.multiplyByInverse(localNorm, epsilon);
    }

    /**
    Given a vector p in 3D space and an index i, which is X, Y
    or Z, projects the vector on the YZ, XZ or XY plane respectively
    */
    private static Vector2Dd vectorProject(Vector3Dd p, CoordinateAxis i)
    {
        Vector2Dd r = new Vector2Dd();
        switch ( i ) {
            case X:
                r = r.withX(p.y());
                r = r.withY(p.z());
                break;
            case Y:
                r = r.withX(p.x());
                r = r.withY(p.z());
                break;
            case Z:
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
    private static boolean faceIsConvex(int numberOfVertices, Vector3Dd[] points, Vector3Dd normal)
    {
        Vector2Dd[] v2d = new Vector2Dd[MAXIMUM_FACE_VERTICES + 1];
        Vector2Dd p;
        Vector2Dd c;
        int i;
        CoordinateAxis index = CoordinateAxis.values()[normal.dominantAxis()];
        for ( i = 0; i < numberOfVertices; i++ ) {
            v2d[i] = vectorProject(points[i], index);
        }
        p = new Vector2Dd(v2d[3].x - v2d[2].x, v2d[3].y - v2d[2].y);
        c = new Vector2Dd(v2d[0].x - v2d[3].x, v2d[0].y - v2d[3].y);
        int sign = (p.x * c.y > c.x * p.y) ? 1 : -1;
        for ( i = 1; i < numberOfVertices; i++ ) {
            p = new Vector2Dd(c.x, c.y);
            c = new Vector2Dd(v2d[i].x - v2d[i - 1].x, v2d[i].y - v2d[i - 1].y);
            if ( ((p.x * c.y > c.x * p.y) ? 1 : -1) != sign ) {
                return false;
            }
        }
        return true;
    }

    /**
    Returns true if the 2D point p is inside the 2D triangle p1-p2-p3
    */
    private static boolean pointInsideTriangle2D(Vector2Dd p, Vector2Dd p1, Vector2Dd p2, Vector2Dd p3, double epsilon)
    {
        // From Graphics Gems I, Didier Badouel, An Efficient Ray-Polygon Intersection, p390
        double u0 = p.x - p1.x;
        double v0 = p.y - p1.y;
        double u1 = p2.x - p1.x;
        double v1 = p2.y - p1.y;
        double u2 = p3.x - p1.x;
        double v2 = p3.y - p1.y;
        double a = 10.0;
        double b = 10.0; // Values large enough so the result would be false
        if ( Math.abs(u1) < epsilon ) {
            if ( Math.abs(u2) > epsilon && Math.abs(v1) > epsilon ) {
                b = u0 / u2;
                if ( b < epsilon || b > 1.0 - epsilon ) {
                    return false;
                }
                else {
                    a = (v0 - b * v2) / v1;
                }
            }
        }
        else {
            b = v2 * u1 - u2 * v1;
            if ( Math.abs(b) > epsilon ) {
                b = (v0 * u1 - u0 * v1) / b;
                if ( b < epsilon || b > 1.0 - epsilon ) {
                    return false;
                }
                else {
                    a = (u0 - b * u2) / u1;
                }
            }
        }
        return (a >= epsilon && a <= 1.0 - epsilon && (a + b) <= 1.0 - epsilon);
    }

    /**
    Returns true if the 2D segments p1-p2 and p3-p4 intersect
    */
    private static boolean segmentsIntersect2D(Vector2Dd p1, Vector2Dd p2, Vector2Dd p3, Vector2Dd p4, double epsilon)
    {
        double a;
        double b;
        double c;
        boolean coLinear = false;
        // From Graphics Gems II, Mukesh Prasad, Intersection of Line Segments, p7
        double du = Math.abs(p2.x - p1.x);
        double dv = Math.abs(p2.y - p1.y);
        if ( du > epsilon || dv > epsilon ) {
            if ( dv > du ) {
                a = 1.0;
                b = -(p2.x - p1.x) / (p2.y - p1.y);
                c = -(p1.x + b * p1.y);
            }
            else {
                a = -(p2.y - p1.y) / (p2.x - p1.x);
                b = 1.0;
                c = -(a * p1.x + p1.y);
            }
            double r3 = a * p3.x + b * p3.y + c;
            double r4 = a * p4.x + b * p4.y + c;
            if ( Math.abs(r3) < epsilon && Math.abs(r4) < epsilon ) {
                coLinear = true;
            }
            else if ( (r3 > -epsilon && r4 > -epsilon) || (r3 < epsilon && r4 < epsilon) ) {
                return false;
            }
        }
        if ( !coLinear ) {
            du = Math.abs(p4.x - p3.x);
            dv = Math.abs(p4.y - p3.y);
            if ( du > epsilon || dv > epsilon ) {
                if ( dv > du ) {
                    a = 1.0;
                    b = -(p4.x - p3.x) / (p4.y - p3.y);
                    c = -(p3.x + b * p3.y);
                }
                else {
                    a = -(p4.y - p3.y) / (p4.x - p3.x);
                    b = 1.0;
                    c = -(a * p3.x + p3.y);
                }
                double r1 = a * p1.x + b * p1.y + c;
                double r2 = a * p2.x + b * p2.y + c;
                if ( Math.abs(r1) < epsilon && Math.abs(r2) < epsilon ) {
                    coLinear = true;
                }
                else if ( (r1 > -epsilon && r2 > -epsilon) || (r1 < epsilon && r2 < epsilon) ) {
                    return false;
                }
            }
        }
        if ( !coLinear ) {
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
    private static void doComplexFace(int n, int[] v, Vector3Dd[] points, boolean twoSided, _MgfReaderState state, double epsilon)
    {
        Vector3Dd center;
        center = new Vector3Dd(0.0, 0.0, 0.0);
        for ( int i = 0; i < n; i++ ) {
            center = center.add(points[i]);
        }
        center = center.multiplyByInverse((double)n, epsilon);
        double maxD = center.distance(points[0]);
        int max = 0;
        for ( int i = 1; i < n; i++ ) {
            double d = center.distance(points[i]);
            if ( d > maxD ) {
                maxD = d;
                max = i;
            }
        }
        boolean[] out = new boolean[MAXIMUM_FACE_VERTICES + 1];
        for ( int i = 0; i < n; i++ ) {
            out[i] = false;
        }
        int p1 = max;
        int p0 = p1 - 1;
        if ( p0 < 0 ) {
            p0 = n - 1;
        }
        int p2 = (p1 + 1) % n;
        Vector3Dd normal = points[p2].subtract(points[p1]).crossProduct(points[p0].subtract(points[p1]));
        normal = normal.normalized(epsilon);
        CoordinateAxis index = CoordinateAxis.values()[normal.dominantAxis()];
        Vector2Dd[] q = new Vector2Dd[MAXIMUM_FACE_VERTICES + 1];
        for ( int i = 0; i < n; i++ ) {
            q[i] = vectorProject(points[i], index);
        }
        boolean good = false;
        int corners = n;
        Vector3Dd nn;
        p0 = -1;
        while ( corners >= 3 ) {
            int start = p0;
            double d = 0.0;
            double a = 0.0;
            do {
                p0 = (p0 + 1) % n;
                while ( out[p0] ) {
                    p0 = (p0 + 1) % n;
                }
                p1 = (p0 + 1) % n;
                while ( out[p1] ) {
                    p1 = (p1 + 1) % n;
                }
                p2 = (p1 + 1) % n;
                while ( out[p2] ) {
                    p2 = (p2 + 1) % n;
                }
                if ( p0 == start ) {
                    break;
                }
                nn = points[p2].subtract(points[p1]).crossProduct(points[p0].subtract(points[p1]));
                a = nn.length();
                nn = nn.multiplyByInverse(a, epsilon);
                d = nn.distance(normal);
                good = true;
                if ( d <= 1.0 ) {
                    for ( int i = 0; i < n && good; i++ ) {
                        if ( out[i] || v[i] == v[p0] || v[i] == v[p1] || v[i] == v[p2] ) {
                            continue;
                        }
                        if ( pointInsideTriangle2D(q[i], q[p0], q[p1], q[p2], epsilon) ) {
                            good = false;
                        }
                        int j = (i + 1) % n;
                        if ( out[j] || v[j] == v[p0] ) {
                            continue;
                        }
                        if ( segmentsIntersect2D(q[p2], q[p0], q[i], q[j], epsilon) ) {
                            good = false;
                        }
                    }
                }
            } while ( d > 1.0 || !good );
            if ( p0 == start ) {
                _MgfEntityControl.doError("mis-built polygonal face", state);
                return; // Don't stop parsing the input however
            }
            if ( Math.abs(a) > epsilon ) {
                // Avoid degenerate faces
                addFace(v[p0], v[p1], v[p2], -1, twoSided, state);
            }
            out[p1] = true;
            corners--;
        }
    }

    public static int handleFaceEntity(ArrayList<String> argv, _MgfReaderState state)
    {
        int argc = argv.size();
        if ( argc < 4 ) {
            _MgfEntityControl.doError("too few vertices in face", state);
            return MgfError.MGF_OK; // Don't stop parsing the input
        }
        if ( argc - 1 > MAXIMUM_FACE_VERTICES ) {
            _MgfEntityControl.doWarning(
                "too many vertices in face (more than 100), skipped",
                state);
            return MgfError.MGF_OK; // No reason to stop parsing the input
        }
        // A new surface when the material changes, or when there is none (after
        // the end of an empty object)
        if ( !state.getGeometry().isInComplex()
             && (!state.getGeometry().isInSurface() || _MgfMaterialEntitySupport.mgfMaterialChanged(state.getMaterialSelection().getCurrentMaterial(), state)) ) {
            if ( state.getGeometry().isInSurface() ) {
                _MgfObjectNameSupport.mgfObjectSurfaceDone(state);
            }
            _MgfObjectNameSupport.mgfObjectNewSurface(state);
            _MgfMaterialEntitySupport.mgfGetCurrentMaterial(state.getConfiguration().isSingleSided(), state);
        }
        int[] v = new int[MAXIMUM_FACE_VERTICES + 1];
        Vector3Dd[] points = new Vector3Dd[MAXIMUM_FACE_VERTICES + 1];
        Vector3Dd[] point = new Vector3Dd[1];
        boolean twoSided = !state.getMaterialSelection().getCurrentMaterial().isSided();
        for ( int i = 0; i < argc - 1; i++ ) {
            v[i] = getVertex(argv.get(i + 1), state, point, VSDK.EPSILON);
            if ( v[i] < 0 ) {
                // This is however a reason to stop parsing the input
                return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
            }
            points[i] = point[0];
            if ( twoSided ) {
                state.getGeometry().getSceneBuilder().addBackVertex(v[i]);
            }
        }
        Vector3Dd normal = faceNormal(argc - 1, points, VSDK.EPSILON);
        if ( normal == null ) {
            _MgfEntityControl.doWarning("degenerate face", state);
            return MgfError.MGF_OK; // Just ignore the generated face
        }
        if ( argc == 4 ) {
            // Triangles
            addFace(v[0], v[1], v[2], -1, twoSided, state);
        }
        else if ( argc == 5 && (state.getGeometry().isInComplex() || faceIsConvex(argc - 1, points, normal)) ) {
            // Convex quadrilaterals
            addFace(v[0], v[1], v[2], v[3], twoSided, state);
        }
        else {
            // Concave quadrilaterals and more than 4 vertices
            doComplexFace(argc - 1, v, points, twoSided, state, VSDK.EPSILON);
        }
        return MgfError.MGF_OK;
    }

    public static int handleSurfaceEntity(ArrayList<String> argv, _MgfReaderState state)
    {
        if ( state.getGeometry().isInComplex() ) {
            // mgfEntitySphere calls mgfEntityCone
            return doDiscreteConic(argv, state);
        }
        else {
            state.getGeometry().setInComplex(true);
            if ( state.getGeometry().isInSurface() ) {
                _MgfObjectNameSupport.mgfObjectSurfaceDone(state);
            }
            _MgfObjectNameSupport.mgfObjectNewSurface(state);
            _MgfMaterialEntitySupport.mgfGetCurrentMaterial(state.getConfiguration().isSingleSided(), state);
            int errcode = doDiscreteConic(argv, state);
            _MgfObjectNameSupport.mgfObjectSurfaceDone(state);
            state.getGeometry().setInComplex(false);
            return errcode;
        }
    }

    /**
    Handle a vertex entity
    */
    public static int handleVertexEntity(ArrayList<String> av, _MgfReaderState state)
    {
        int ac = av.size();
        _MgfVertexRegistry vertices = state.getVertices();
        _MgfVertexContext currentVertexContext = vertices.getCurrentVertex();
        _MgfVertexContext templateVertex;
        switch ( _MgfEntity.number(av.get(0)) ) {
            case _MgfEntity.VERTEX:
                // get/set vertex context
                if ( ac > 4 ) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if ( ac == 1 ) {
                    // Set unnamed vertex context
                    vertices.selectUnnamed();
                    return MgfError.MGF_OK;
                }
                if ( !_MgfTokenValidator.isName(av.get(1)) ) {
                    return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentVertexContext = vertices.find(av.get(1)); // Lookup context
                vertices.setCurrent(currentVertexContext);
                if ( ac == 2 ) {
                    // Re-establish previous context
                    if ( currentVertexContext == null ) {
                        return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                    }
                    return MgfError.MGF_OK;
                }
                if ( !av.get(2).equals("=") ) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                if ( currentVertexContext == null ) {
                    // Create new vertex context
                    currentVertexContext = vertices.create(av.get(1));
                    vertices.setCurrent(currentVertexContext);
                }
                if ( ac == 3 ) {
                    // Use default template
                    currentVertexContext.assign(vertices.getDefaultVertexContext());
                    return MgfError.MGF_OK;
                }
                templateVertex = vertices.find(av.get(3)); // Lookup template
                if ( templateVertex == null ) {
                    return MgfError.MGF_ERROR_UNDEFINED_REFERENCE;
                }
                currentVertexContext.assign(templateVertex);
                currentVertexContext.markChanged();
                return MgfError.MGF_OK;
            case _MgfEntity.MGF_POINT:
                // Set point
                if ( ac != 4 ) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if ( !_MgfTokenValidator.isFloat(av.get(1)) || !_MgfTokenValidator.isFloat(av.get(2)) || !_MgfTokenValidator.isFloat(av.get(3)) ) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                currentVertexContext.setPoint(new Vector3Dd(_MgfTokenValidator.parseFloat(av.get(1)), _MgfTokenValidator.parseFloat(av.get(2)), _MgfTokenValidator.parseFloat(av.get(3))));
                return MgfError.MGF_OK;
            case _MgfEntity.MGF_NORMAL: {
                // Set normal
                if ( ac != 4 ) {
                    return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if ( !_MgfTokenValidator.isFloat(av.get(1)) || !_MgfTokenValidator.isFloat(av.get(2)) || !_MgfTokenValidator.isFloat(av.get(3)) ) {
                    return MgfError.MGF_ERROR_ARGUMENT_TYPE;
                }
                Vector3Dd[] normal = {new Vector3Dd(_MgfTokenValidator.parseFloat(av.get(1)), _MgfTokenValidator.parseFloat(av.get(2)), _MgfTokenValidator.parseFloat(av.get(3)))};
                _MgfTessellationMath.normalizeAndGivePreviousNorm(normal, VSDK.EPSILON);
                currentVertexContext.setNormal(normal[0]);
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
    public static _MgfVertexContext getNamedVertex(String name, _MgfReaderState state)
    {
        return state.getVertices().find(name);
    }

    public static void initGeometryContextTables(_MgfReaderState state)
    {
        state.getVertices().reset();
    }
}

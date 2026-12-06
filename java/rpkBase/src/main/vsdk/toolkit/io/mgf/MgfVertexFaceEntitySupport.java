package vsdk.toolkit.io.mgf;

import java.util.ArrayList;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.linealAlgebra.CoordinateAxis;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.io.context.EntityTypeContext;
import vsdk.toolkit.io.context.ParseErrorContext;
import vsdk.toolkit.io.context.ParseRuntimeContext;
import vsdk.toolkit.io.context.TokenValidationContext;
import vsdk.toolkit.io.context.TransformStackContext;
import vsdk.toolkit.io.context.VertexContext;
import vsdk.toolkit.io.context.VertexRegistryContext;

public class MgfVertexFaceEntitySupport {
    private static final int MAXIMUM_FACE_VERTICES = 100;

    private static long transformXid(TransformStackContext xf) {
        return xf == null ? 0L : xf.xid;
    }

    /**
Turns a surface primitive (sphere, torus, cylinder, ring, cone or prism)
into faces, through the VITRAL geometry of MgfVitralPrimitiveTessellator
    */
    private static int doDiscreteConic(ArrayList<String> argv, ParseRuntimeContext context) {
        int en = MgfEntityControl.mgfEntity(argv.get(0), context);

        switch (en) {
            case EntityTypeContext.SPHERE:
                return MgfVitralPrimitiveTessellator.handleSphere(argv, context);
            case EntityTypeContext.TORUS:
                return MgfVitralPrimitiveTessellator.handleTorus(argv, context);
            case EntityTypeContext.CYLINDER:
                return MgfVitralPrimitiveTessellator.handleCylinder(argv, context);
            case EntityTypeContext.RING:
                return MgfVitralPrimitiveTessellator.handleRing(argv, context);
            case EntityTypeContext.CONE:
                return MgfVitralPrimitiveTessellator.handleCone(argv, context);
            case EntityTypeContext.PRISM:
                return MgfVitralPrimitiveTessellator.handlePrism(argv, context);
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "mgf.c: doDiscreteConic", String.format("Unsupported geometry entity number %d", en));
                return ParseErrorContext.MGF_ERROR_UNKNOWN_ENTITY;
        }
    }

    /**
    Returns the scene builder handle of the vertex with the given name, under the
    current transform, and its transformed point in points[index]; -1 when the
    name is undefined. The builder gets a new vertex when the named one is new
    or changed, when the transform changed since its last use, or when it has
    no normal
    */
    private static int getVertex(String name, ParseRuntimeContext context, Vector3Dd[] points, int index, double epsilon) {
        VertexContext vp = MgfVertexFaceEntitySupport.getNamedVertex(name, context);
        if (vp == null) {
            return -1;
        }

        if (vp.vertexHandle < 0
         || vp.clock >= 1
         || vp.xid != MgfVertexFaceEntitySupport.transformXid(context.transformContext)
         || MgfTessellationMath.isNull(vp.n, epsilon)) {
            // New vertex, or updated vertex or same vertex, but other transform, or
            // vertex without normal: create a new Vertex
            Vector3Dd vert = MgfTransformationSupport.mgfTransformPoint(vp.p, context);
            if (MgfTessellationMath.isNull(vp.n, epsilon)) {
                vp.vertexHandle = context.geometryBuildState.sceneBuilder.addVertex(vert, null);
            } else {
                Vector3Dd norm = MgfTransformationSupport.mgfTransformVector(vp.n, context);
                vp.vertexHandle = context.geometryBuildState.sceneBuilder.addVertex(vert, norm);
            }
            vp.vertexPoint = vert;
            vp.xid = MgfVertexFaceEntitySupport.transformXid(context.transformContext);
        }
        vp.clock = 0;

        points[index] = vp.vertexPoint;
        return vp.vertexHandle;
    }

    /**
    Gives the scene builder a triangle (vertex3 < 0) or a quadrilateral, with its
    back face when the current material is two-sided
    */
    private static void addFace(int vertex0, int vertex1, int vertex2, int vertex3, boolean twoSided, ParseRuntimeContext context) {
        final int[] vertexHandles = {vertex0, vertex1, vertex2, vertex3};
        final boolean reversed = context.transformContext != null && context.transformContext.rev != 0;
        context.geometryBuildState.sceneBuilder.addFace(vertex3 < 0 ? 3 : 4, vertexHandles, reversed, twoSided);
    }

    /**
Computes the normal to the patch plane (null for a degenerate polygon)
    */
    private static Vector3Dd faceNormal(int numberOfVertices, Vector3Dd[] points, double epsilon) {
        Vector3Dd n = new Vector3Dd(0, 0, 0);
        Vector3Dd cur = points[numberOfVertices - 1].subtract(points[0]);
        for (int i = 0; i < numberOfVertices; i++) {
            Vector3Dd prev = cur;
            cur = points[i].subtract(points[0]);
            n = new Vector3Dd(
                n.x() + ((prev.y() - cur.y()) * (prev.z() + cur.z())),
                n.y() + ((prev.z() - cur.z()) * (prev.x() + cur.x())),
                n.z() + ((prev.x() - cur.x()) * (prev.y() + cur.y())));
        }
        double localNorm = n.length();

        if (localNorm < epsilon) {
            // Degenerate normal --> degenerate polygon
            return null;
        }
        return n.multiplyByInverse((double)localNorm, epsilon);
    }

    /**
Given a vector p in 3D space and an index i, which is X, Y
or Z, projects the vector on the YZ, XZ or XY plane respectively
    */
    private static Vector2Dd vectorProject(Vector2Dd r, Vector3Dd p, CoordinateAxis i) {
        switch (i) {
            case X:
                return new Vector2Dd(p.y(), p.z());
            case Y:
                return new Vector2Dd(p.x(), p.z());
            case Z:
                return new Vector2Dd(p.x(), p.y());
            default:
                return r;
        }
    }

    /**
Tests whether the polygon is convex or concave. This is accomplished by projecting
onto the coordinate plane "most parallel" to the polygon and checking the signs
the cross product of succeeding edges: the signs are all equal for a convex polygon
    */
    private static boolean faceIsConvex(int numberOfVertices, Vector3Dd[] points, Vector3Dd normal) {
        Vector2Dd[] v2d = new Vector2Dd[MAXIMUM_FACE_VERTICES + 1];
        for (int i = 0; i < v2d.length; i++) {
            v2d[i] = new Vector2Dd();
        }
        Vector2Dd p = new Vector2Dd();
        Vector2Dd c = new Vector2Dd();
        int i;

        CoordinateAxis index = CoordinateAxis.values()[normal.dominantAxis()];
        for (i = 0; i < numberOfVertices; i++) {
            v2d[i] = vectorProject(v2d[i], points[i], index);
        }

        p = p.withX(v2d[3].x() - v2d[2].x());
        p = p.withY(v2d[3].y() - v2d[2].y());
        c = c.withX(v2d[0].x() - v2d[3].x());
        c = c.withY(v2d[0].y() - v2d[3].y());
        int sign = (p.x() * c.y() > c.x() * p.y()) ? 1 : -1;

        for (i = 1; i < numberOfVertices; i++) {
            p = p.withX(c.x());
            p = p.withY(c.y());
            c = c.withX(v2d[i].x() - v2d[i - 1].x());
            c = c.withY(v2d[i].y() - v2d[i - 1].y());
            if (((p.x() * c.y() > c.x() * p.y()) ? 1 : -1) != sign) {
                return false;
            }
        }

        return true;
    }

    /**
Returns true if the 2D point p is inside the 2D triangle p1-p2-p3
    */
    private static boolean pointInsideTriangle2D(Vector2Dd p, Vector2Dd p1, Vector2Dd p2, Vector2Dd p3, double epsilon) {
        // From Graphics Gems I, Didier Badouel, An Efficient Ray-Polygon Intersection, p390
        double u0 = p.x() - p1.x();
        double v0 = p.y() - p1.y();
        double u1 = p2.x() - p1.x();
        double v1 = p2.y() - p1.y();
        double u2 = p3.x() - p1.x();
        double v2 = p3.y() - p1.y();

        double a = 10.0;
        double b = 10.0; // Values large enough so the result would be false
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

        return (a >= epsilon && a <= 1.0 - epsilon && (a + b) <= 1.0 - epsilon);
    }

    /**
Returns true if the 2D segments p1-p2 and p3-p4 intersect
    */
    private static boolean segmentsIntersect2D(Vector2Dd p1, Vector2Dd p2, Vector2Dd p3, Vector2Dd p4, double epsilon) {
        double a;
        double b;
        double c;
        boolean coLinear = false;

        // From Graphics Gems II, Mukesh Prasad, Intersection of Line Segments, p7
        double du = Math.abs(p2.x() - p1.x());
        double dv = Math.abs(p2.y() - p1.y());
        if (du > epsilon || dv > epsilon) {
            if (dv > du) {
                a = 1.0;
                b = -(p2.x() - p1.x()) / (p2.y() - p1.y());
                c = -(p1.x() + b * p1.y());
            } else {
                a = -(p2.y() - p1.y()) / (p2.x() - p1.x());
                b = 1.0;
                c = -(a * p1.x() + p1.y());
            }

            double r3 = a * p3.x() + b * p3.y() + c;
            double r4 = a * p4.x() + b * p4.y() + c;

            if (Math.abs(r3) < epsilon && Math.abs(r4) < epsilon) {
                coLinear = true;
            } else if ((r3 > -epsilon && r4 > -epsilon) || (r3 < epsilon && r4 < epsilon)) {
                return false;
            }
        }

        if (coLinear == false) {
            du = Math.abs(p4.x() - p3.x());
            dv = Math.abs(p4.y() - p3.y());
            if (du > epsilon || dv > epsilon) {
                if (dv > du) {
                    a = 1.0;
                    b = -(p4.x() - p3.x()) / (p4.y() - p3.y());
                    c = -(p3.x() + b * p3.y());
                } else {
                    a = -(p4.y() - p3.y()) / (p4.x() - p3.x());
                    b = 1.0;
                    c = -(a * p3.x() + p3.y());
                }

                double r1 = a * p1.x() + b * p1.y() + c;
                double r2 = a * p2.x() + b * p2.y() + c;

                if (Math.abs(r1) < epsilon && Math.abs(r2) < epsilon) {
                    coLinear = true;
                } else if ((r1 > -epsilon && r2 > -epsilon) || (r1 < epsilon && r2 < epsilon)) {
                    return false;
                }
            }
        }

        if (coLinear == false) {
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
    private static void doComplexFace(int n, int[] v, Vector3Dd[] points, Vector3Dd normal, boolean twoSided, ParseRuntimeContext context, double epsilon) {
        Vector3Dd center = new Vector3Dd();
        center = new Vector3Dd(0.0, 0.0, 0.0);
        for (int i = 0; i < n; i++) {
            center = center.add(points[i]);
        }
        center = center.multiplyByInverse((double)n, epsilon);

        double maxD = center.distance(points[0]);
        int max = 0;
        for (int i = 1; i < n; i++) {
            double d = center.distance(points[i]);
            if (d > maxD) {
                maxD = d;
                max = i;
            }
        }

        boolean[] out = new boolean[MAXIMUM_FACE_VERTICES + 1];
        for (int i = 0; i < n; i++) {
            out[i] = false;
        }

        int p1 = max;
        int p0 = p1 - 1;
        if (p0 < 0) {
            p0 = n - 1;
        }
        int p2 = (p1 + 1) % n;
        normal = points[p2].subtract(points[p1]).crossProduct(points[p0].subtract(points[p1]));
        normal = normal.normalized(epsilon);
        CoordinateAxis index = CoordinateAxis.values()[normal.dominantAxis()];

        Vector2Dd[] q = new Vector2Dd[MAXIMUM_FACE_VERTICES + 1];
        for (int i = 0; i < n; i++) {
            q[i] = new Vector2Dd();
            q[i] = vectorProject(q[i], points[i], index);
        }

        int corners = n;
        Vector3Dd nn = new Vector3Dd();

        p0 = -1;
        while (corners >= 3) {
            int start = p0;
            double d;
            double a = 0.0;
            boolean good;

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

                if (p0 == start) {
                    break;
                }

                nn = points[p2].subtract(points[p1]).crossProduct(points[p0].subtract(points[p1]));
                a = nn.length();
                nn = nn.multiplyByInverse((double)a, epsilon);
                d = nn.distance(normal);

                good = true;
                if (d <= 1.0) {
                    for (int i = 0; i < n && good; i++) {
                        if (out[i] || v[i] == v[p0] || v[i] == v[p1] || v[i] == v[p2]) {
                            continue;
                        }

                        if (pointInsideTriangle2D(q[i], q[p0], q[p1], q[p2], epsilon)) {
                            good = false;
                        }

                        int j = (i + 1) % n;
                        if (out[j] || v[j] == v[p0]) {
                            continue;
                        }

                        if (segmentsIntersect2D(q[p2], q[p0], q[i], q[j], epsilon)) {
                            good = false;
                        }
                    }
                }
            } while (d > 1.0 || !good);

            if (p0 == start) {
                MgfEntityControl.doError("mis-built polygonal face", context);
                return;
            }

            if (Math.abs(a) > epsilon) {
                // Avoid degenerate faces
                addFace(v[p0], v[p1], v[p2], -1, twoSided, context);
            }

            out[p1] = true;
            corners--;
        }
    }

    public static int handleFaceEntity(ArrayList<String> argv, ParseRuntimeContext context) {
        final int argc = argv.size();
        if (argc < 4) {
            MgfEntityControl.doError("too few vertices in face", context);
            return ParseErrorContext.MGF_OK; // Don't stop parsing the input
        }

        if (argc - 1 > MAXIMUM_FACE_VERTICES) {
            MgfEntityControl.doWarning(
                "too many vertices in face. Recompile the program with larger MAXIMUM_FACE_VERTICES constant in read mgf",
                context);
            return ParseErrorContext.MGF_OK; // No reason to stop parsing the input
        }

        // A new surface when the material changes, or when there is none (after
        // the end of an empty object)
        if (context.inComplex == false
         && (!context.inSurface || MgfMaterialEntitySupport.mgfMaterialChanged(context.currentMaterial, context))) {
            if (context.inSurface) {
                MgfObjectNameSupport.mgfObjectSurfaceDone(context);
            }
            MgfObjectNameSupport.mgfObjectNewSurface(context);
            MgfMaterialEntitySupport.mgfGetCurrentMaterial(context.singleSided, context, VSDK.EPSILON);
        }

        int[] v = new int[MAXIMUM_FACE_VERTICES + 1];
        Vector3Dd[] points = new Vector3Dd[MAXIMUM_FACE_VERTICES + 1];
        final boolean twoSided = !context.currentMaterial.isSided();

        for (int i = 0; i < argc - 1; i++) {
            v[i] = getVertex(argv.get(i + 1), context, points, i, VSDK.EPSILON);
            if (v[i] < 0) {
                // This is however a reason to stop parsing the input
                return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
            }
            if (twoSided) {
                context.geometryBuildState.sceneBuilder.addBackVertex(v[i]);
            }
        }

        Vector3Dd normal = faceNormal(argc - 1, points, VSDK.EPSILON);

        if (normal == null) {
            MgfEntityControl.doWarning("degenerate face", context);
            return ParseErrorContext.MGF_OK; // Just ignore the generated face
        }

        if (argc == 4) {
            // Triangles
            addFace(v[0], v[1], v[2], -1, twoSided, context);
        } else if (argc == 5 && (context.inComplex || faceIsConvex(argc - 1, points, normal))) {
            // Convex quadrilaterals
            addFace(v[0], v[1], v[2], v[3], twoSided, context);
        } else {
            // Concave quadrilaterals and more than 4 vertices
            doComplexFace(argc - 1, v, points, normal, twoSided, context, VSDK.EPSILON);
        }

        return ParseErrorContext.MGF_OK;
    }

    public static int handleSurfaceEntity(ArrayList<String> argv, ParseRuntimeContext context) {
        if (context.inComplex) {
            // mgfEntitySphere calls mgfEntityCone
            return doDiscreteConic(argv, context);
        } else {
            context.inComplex = true;
            context.geometryBuildState.inComplex = true;
            if (context.inSurface) {
                MgfObjectNameSupport.mgfObjectSurfaceDone(context);
            }
            MgfObjectNameSupport.mgfObjectNewSurface(context);
            MgfMaterialEntitySupport.mgfGetCurrentMaterial(context.singleSided, context, VSDK.EPSILON);

            int errcode = doDiscreteConic(argv, context);

            MgfObjectNameSupport.mgfObjectSurfaceDone(context);
            context.inComplex = false;
            context.geometryBuildState.inComplex = false;

            return errcode;
        }
    }

    /**
Eliminates the holes by creating seems to the nearest vertex
on another contour. Creates an argument list for the face
without hole entity handling routine MgfVertexFaceEntitySupport::handleFaceEntity() and calls it
    */
    public static int handleFaceWithHolesEntity(ArrayList<String> argv, ParseRuntimeContext context) {
        final int argc = argv.size();
        Vector3Dd[] v = new Vector3Dd[MAXIMUM_FACE_VERTICES + 1]; // v[i] = location of vertex argv[i]
        boolean[] copied = new boolean[MAXIMUM_FACE_VERTICES + 1]; // copied[i] tells if the vertex
                                                                  // argv[i] has been copied to new contour
        int[] newContour = new int[MAXIMUM_FACE_VERTICES]; // newContour[i] will contain the i-th
                                                           // vertex of the face with eliminated holes
        int i;

        if (argc - 1 > MAXIMUM_FACE_VERTICES) {
            MgfEntityControl.doWarning(
                "too many vertices in face. Recompile the program with larger MAXIMUM_FACE_VERTICES constant in read mgf", context);
            return ParseErrorContext.MGF_OK; // No reason to stop parsing the input
        }

        // Get the location of the vertices: the location of the vertex
        // argv[i] is kept in v[i] (i=1 ... argc-1, and argv[i] not a contour
        // separator)
        for (i = 1; i < argc; i++) {
            if (argv.get(i).charAt(0) == '-') {
                // Skip contour separators
                continue;
            }

            VertexContext vp = MgfVertexFaceEntitySupport.getNamedVertex(argv.get(i), context);
            if (vp == null) {
                // Undefined vertex
                return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
            }
            v[i] = MgfTransformationSupport.mgfTransformPoint(vp.p, context); // Transform with the current transform

            copied[i] = false; // Vertex not yet copied to argumentsToFaceWithoutHoles
        }

        // Copy the outer contour
        int numberOfVerticesInNewContour = 0;
        for (i = 1; i < argc && argv.get(i).charAt(0) != '-'; i++) {
            newContour[numberOfVerticesInNewContour++] = i;
            copied[i] = true;
        }

        // Find next not yet copied vertex in argv (i++ should suffice, but
        // this way we can also skip multiple "-"s ...)
        for (; i < argc; i++) {
            if (argv.get(i).charAt(0) == '-') {
                // Skip contour separators
                continue;
            }
            if (!copied[i]) {
                // Not yet copied vertex encountered
                break;
            }
        }

        while (i < argc) {
            // First i vertex of a hole that is not yet eliminated
            int nearestOther;
            int first;
            int last;
            int j;
            int k;

            // Find the not yet copied vertex that is nearest to the already
            // copied ones
            int nearestCopied = nearestOther = 0;
            double minimumDistance = MgfTessellationMath.HUGE_DISTANCE;
            for (j = i; j < argc; j++) {
                if (argv.get(j).charAt(0) == '-' || copied[j]) {
                    // Contour separator or already copied vertex
                    continue;
                }

                for (k = 0; k < numberOfVerticesInNewContour; k++) {
                    int index = newContour[k];
                    double d = MgfTessellationMath.distanceSquared(v[j], v[index]);
                    if (d < minimumDistance) {
                        minimumDistance = d;
                        nearestCopied = k;
                        nearestOther = j;
                    }
                }
            }

            // Find first vertex of this nearest contour
            for (first = nearestOther; argv.get(first).charAt(0) != '-'; first--) {
            }
            first++;

            // Find last vertex in this nearest contour
            for (last = nearestOther; last < argc && argv.get(last).charAt(0) != '-'; last++) {
            }
            last--;

            // Number of vertices in the nearest contour
            int num = last - first + 1;

            // Create num+2 extra vertices in new contour
            if (numberOfVerticesInNewContour + num + 2 > MAXIMUM_FACE_VERTICES) {
                MgfEntityControl.doWarning(
                    "too many vertices in face. Recompile the program with larger MAXIMUM_FACE_VERTICES constant in read mgf", context);
                return ParseErrorContext.MGF_OK; // No reason to stop parsing the input
            }

            // Shift the elements in new contour starting at position nearestCopied
            // num+2 places further. Vertex new contour[nearestCopied] will be connected
            // to vertex nearestOther ... last, first ... nearestOther and
            // back to newContour[nearestCopied]
            for (k = numberOfVerticesInNewContour - 1; k >= nearestCopied; k--) {
                newContour[k + num + 2] = newContour[k];
            }
            numberOfVerticesInNewContour += num + 2;

            // Insert the vertices of the nearest contour (closing the loop)
            k = nearestCopied + 1;
            for (j = nearestOther; j <= last; j++) {
                newContour[k++] = j;
                copied[j] = true;
            }
            for (j = first; j <= nearestOther && j <= MAXIMUM_FACE_VERTICES; j++) {
                newContour[k++] = j;
                copied[j] = true;
            }

            // Find next not yet copied vertex in argv
            for (; i < argc; i++) {
                if (argv.get(i).charAt(0) == '-') {
                    continue;
                }
                // Skip contour separators
                if (!copied[i]) {
                    // Not yet copied vertex encountered
                    break;
                }
            }
        }

        // Build an argument list for the new polygon without holes
        ArrayList<String> argumentsToFaceWithoutHoles = new ArrayList<>(numberOfVerticesInNewContour + 1);
        argumentsToFaceWithoutHoles.add("f");
        for (i = 0; i < numberOfVerticesInNewContour; i++) {
            argumentsToFaceWithoutHoles.add(argv.get(newContour[i]));
        }

        // And handle the face without holes
        return MgfVertexFaceEntitySupport.handleFaceEntity(argumentsToFaceWithoutHoles, context);
    }

    /**
    Handle a vertex entity
    */
    public static int handleVertexEntity(ArrayList<String> av, ParseRuntimeContext context) {
        final int ac = av.size();
        VertexRegistryContext vertices = context.vertexRepository;
        VertexContext currentVertexContext = vertices.currentVertex;
        VertexContext templateVertex;

        switch (MgfEntityControl.mgfEntity(av.get(0), context)) {
            case EntityTypeContext.VERTEX:
                // get/set vertex context
                if (ac > 4) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (ac == 1) {
                    // Set unnamed vertex context
                    context.vertexRepository.unNamedVertexContext.copy(context.vertexRepository.defaultVertexContext);
                    currentVertexContext = context.vertexRepository.unNamedVertexContext;
                    context.vertexRepository.currentVertex = currentVertexContext;
                    context.currentVertexName = "";
                    context.geometryBuildState.currentVertexName = "";
                    return ParseErrorContext.MGF_OK;
                }
                if (TokenValidationContext.isName(av.get(1)) == false) {
                    return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
                }
                currentVertexContext = vertices.find(av.get(1)); // Lookup context
                context.currentVertexName = currentVertexContext != null ? av.get(1) : "";
                context.geometryBuildState.currentVertexName = context.currentVertexName;
                context.vertexRepository.currentVertex = currentVertexContext;
                if (ac == 2) {
                    // Re-establish previous context
                    if (currentVertexContext == null) {
                        return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
                    }
                    return ParseErrorContext.MGF_OK;
                }
                if (av.get(2).length() != 1 || av.get(2).charAt(0) != '=') {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                if (currentVertexContext == null) {
                    // Create new vertex context
                    context.currentVertexName = av.get(1);
                    context.geometryBuildState.currentVertexName = context.currentVertexName;
                    currentVertexContext = vertices.create(context.currentVertexName);
                    context.vertexRepository.currentVertex = currentVertexContext;
                }
                if (ac == 3) {
                    // Use default template
                    currentVertexContext.copy(context.vertexRepository.defaultVertexContext);
                    return ParseErrorContext.MGF_OK;
                }
                templateVertex = vertices.find(av.get(3)); // Lookup template
                if (templateVertex == null) {
                    return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
                }
                currentVertexContext.copy(templateVertex);
                currentVertexContext.clock++;
                return ParseErrorContext.MGF_OK;
            case EntityTypeContext.MGF_POINT:
                // Set point
                if (ac != 4) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (TokenValidationContext.isFloat(av.get(1)) == false || TokenValidationContext.isFloat(av.get(2)) == false || TokenValidationContext.isFloat(av.get(3)) == false) {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                currentVertexContext.p = new Vector3Dd(Double.parseDouble(av.get(1)), Double.parseDouble(av.get(2)), Double.parseDouble(av.get(3)));
                currentVertexContext.clock++;
                return ParseErrorContext.MGF_OK;
            case EntityTypeContext.MGF_NORMAL:
                // Set normal
                if (ac != 4) {
                    return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
                }
                if (TokenValidationContext.isFloat(av.get(1)) == false || TokenValidationContext.isFloat(av.get(2)) == false || TokenValidationContext.isFloat(av.get(3)) == false) {
                    return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
                }
                Vector3Dd[] normalHolder = new Vector3Dd[] {
                    new Vector3Dd(Double.parseDouble(av.get(1)), Double.parseDouble(av.get(2)), Double.parseDouble(av.get(3)))
                };
                MgfTessellationMath.normalizeAndGivePreviousNorm(normalHolder, VSDK.EPSILON);
                currentVertexContext.n = normalHolder[0];
                currentVertexContext.clock++;
                return ParseErrorContext.MGF_OK;
            default:
                break;
        }
        return ParseErrorContext.MGF_ERROR_UNKNOWN_ENTITY;
    }

    /**
    Get a named vertex
    */
    public static VertexContext getNamedVertex(String name, ParseRuntimeContext context) {
        return context.vertexRepository.find(name);
    }

    public static void initGeometryContextTables(ParseRuntimeContext context) {
        context.vertexRepository.reset();
        context.currentVertexName = "";
        context.geometryBuildState.currentVertexName = "";
    }
}

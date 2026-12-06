import { MgfTessellationMath } from "./MgfTessellationMath";
import { String as JavaString } from "vitral/dist/java/lang/String";
import { Logger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { CoordinateAxis } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/CoordinateAxis";
import { Vector2Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector2Dd";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { EntityTypeContext } from "../context/EntityTypeContext";
import { ParseErrorContext } from "../context/ParseErrorContext";
import { ParseRuntimeContext } from "../context/ParseRuntimeContext";
import { TokenValidationContext } from "../context/TokenValidationContext";
import { TransformStackContext } from "../context/TransformStackContext";
import { VertexContext } from "../context/VertexContext";
import { MgfEntityControl } from "./MgfEntityControl";
import { MgfMaterialEntitySupport } from "./MgfMaterialEntitySupport";
import { MgfObjectNameSupport } from "./MgfObjectNameSupport";
import { MgfSceneBuilder } from "../mgfBuilder/MgfSceneBuilder";
import { MgfTransformationSupport } from "./MgfTransformationSupport";
import { MgfVitralPrimitiveTessellator } from "./MgfVitralPrimitiveTessellator";
import { VSDK } from "vitral/dist/vsdk/toolkit/common/VSDK";

export class MgfVertexFaceEntitySupport {
  private static readonly MAXIMUM_FACE_VERTICES = 100;

  private constructor() {
  }

  private static transformXid(xf: TransformStackContext | null): number {
    return xf === null ? 0 : xf.xid;
  }

  /**
  Turns a surface primitive (sphere, torus, cylinder, ring, cone or prism)
  into faces, through the VITRAL geometry of MgfVitralPrimitiveTessellator
  */
  private static doDiscreteConic(argv: string[], context: ParseRuntimeContext): number {
    const argc = argv.length;
    const en = MgfEntityControl.mgfEntity(argv[0]!, context);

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
        Logger.reportMessage(null, Logger.FATAL_ERROR, "mgf.c: doDiscreteConic", JavaString.format("Unsupported geometry entity number %d", en).toString());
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
  private static getVertex(name: string, context: ParseRuntimeContext, points: Vector3Dd[], index: number, epsilon: number): number {
    const vp = MgfVertexFaceEntitySupport.getNamedVertex(name, context);
    if (vp === null) {
      return -1;
    }

    if (
      vp.vertexHandle < 0
      || vp.clock >= 1
      || vp.xid !== MgfVertexFaceEntitySupport.transformXid(context.transformContext)
      || MgfTessellationMath.isNull(vp.n, epsilon)
    ) {
      // New vertex, updated vertex, different transform, or no normal
      const builder = context.geometryBuildState.sceneBuilder as MgfSceneBuilder;
      const vert = MgfTransformationSupport.mgfTransformPoint(vp.p, context);
      if (MgfTessellationMath.isNull(vp.n, epsilon)) {
        vp.vertexHandle = builder.addVertex(vert, null);
      }
      else {
        const norm = MgfTransformationSupport.mgfTransformVector(vp.n, context);
        vp.vertexHandle = builder.addVertex(vert, norm);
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
  private static addFace(vertex0: number, vertex1: number, vertex2: number, vertex3: number, twoSided: boolean, context: ParseRuntimeContext): void {
    const vertexHandles = [vertex0, vertex1, vertex2, vertex3];
    const reversed = context.transformContext !== null && context.transformContext.rev !== 0;
    (context.geometryBuildState.sceneBuilder as MgfSceneBuilder).addFace(vertex3 < 0 ? 3 : 4, vertexHandles, reversed, twoSided);
  }

  /**
  Computes the normal to the patch plane.
  */
  private static faceNormal(numberOfVertices: number, points: Vector3Dd[], epsilon: number): Vector3Dd | null {
    // The C++ `Vector3Dd *normal` output is the returned vector
    let cur = new Vector3Dd();
    let n = new Vector3Dd();

    n = new Vector3Dd(0, 0, 0);
    cur = points[numberOfVertices - 1]!.subtract(points[0]!);
    for (let i = 0; i < numberOfVertices; i++) {
      const prev = new Vector3Dd(cur.x(), cur.y(), cur.z());
      cur = points[i]!.subtract(points[0]!);
      n = n.withX(n.x() + ((prev.y() - cur.y()) * (prev.z() + cur.z())));
      n = n.withY(n.y() + ((prev.z() - cur.z()) * (prev.x() + cur.x())));
      n = n.withZ(n.z() + ((prev.x() - cur.x()) * (prev.y() + cur.y())));
    }
    const localNorm = n.length();

    if (localNorm < epsilon) {
      // Degenerate normal -> degenerate polygon
      return null;
    }
    n = n.multiplyByInverse(localNorm, epsilon);

    return n;
  }

  /**
  Given a vector p in 3D space and an index i (X/Y/Z), project on YZ/XZ/XY.
  */
  private static vectorProject(p: Vector3Dd, i: CoordinateAxis): Vector2Dd {
    // The C++ `Vector2Dd &r` output is the returned vector
    switch (i) {
      case CoordinateAxis.X:
        return new Vector2Dd(p.y(), p.z());
      case CoordinateAxis.Y:
        return new Vector2Dd(p.x(), p.z());
      case CoordinateAxis.Z:
        return new Vector2Dd(p.x(), p.y());
      default:
        return new Vector2Dd();
    }
  }

  /**
  Test whether polygon is convex by projected edge-cross sign consistency.
  */
  private static faceIsConvex(numberOfVertices: number, points: Vector3Dd[], normal: Vector3Dd): boolean {
    const v2d = new Array<Vector2Dd>(MgfVertexFaceEntitySupport.MAXIMUM_FACE_VERTICES + 1);
    for (let i = 0; i < v2d.length; i++) {
      v2d[i] = new Vector2Dd();
    }
    let p = new Vector2Dd();
    let c = new Vector2Dd();

    const index = (normal.dominantAxis() as CoordinateAxis);
    for (let i = 0; i < numberOfVertices; i++) {
      v2d[i] = MgfVertexFaceEntitySupport.vectorProject(points[i]!, index);
    }

    p = p.withX(v2d[3]!.x - v2d[2]!.x);
    p = p.withY(v2d[3]!.y - v2d[2]!.y);
    c = c.withX(v2d[0]!.x - v2d[3]!.x);
    c = c.withY(v2d[0]!.y - v2d[3]!.y);
    const sign = (p.x * c.y > c.x * p.y) ? 1 : -1;

    for (let i = 1; i < numberOfVertices; i++) {
      p = p.withX(c.x);
      p = p.withY(c.y);
      c = c.withX(v2d[i]!.x - v2d[i - 1]!.x);
      c = c.withY(v2d[i]!.y - v2d[i - 1]!.y);
      if (((p.x * c.y > c.x * p.y) ? 1 : -1) !== sign) {
        return false;
      }
    }

    return true;
  }

  /**
  Returns true if 2D point p is inside triangle p1-p2-p3.
  */
  private static pointInsideTriangle2D(p: Vector2Dd, p1: Vector2Dd, p2: Vector2Dd, p3: Vector2Dd, epsilon: number): boolean {
    // Graphics Gems I, Didier Badouel
    const u0 = p.x - p1.x;
    const v0 = p.y - p1.y;
    const u1 = p2.x - p1.x;
    const v1 = p2.y - p1.y;
    const u2 = p3.x - p1.x;
    const v2 = p3.y - p1.y;

    let a = 10.0;
    let b = 10.0; // Large enough so result would be false
    if (globalThis.Math.abs(u1) < epsilon) {
      if (globalThis.Math.abs(u2) > epsilon && globalThis.Math.abs(v1) > epsilon) {
        b = u0 / u2;
        if (b < epsilon || b > 1.0 - epsilon) {
          return false;
        }
        else {
          a = (v0 - b * v2) / v1;
        }
      }
    }
    else {
      b = v2 * u1 - u2 * v1;
      if (globalThis.Math.abs(b) > epsilon) {
        b = (v0 * u1 - u0 * v1) / b;
        if (b < epsilon || b > 1.0 - epsilon) {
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
  Returns true if 2D segments p1-p2 and p3-p4 intersect.
  */
  private static segmentsIntersect2D(p1: Vector2Dd, p2: Vector2Dd, p3: Vector2Dd, p4: Vector2Dd, epsilon: number): boolean {
    let a: number;
    let b: number;
    let c: number;
    let coLinear = false;

    // Graphics Gems II, Mukesh Prasad
    let du = globalThis.Math.abs(p2.x - p1.x);
    let dv = globalThis.Math.abs(p2.y - p1.y);
    if (du > epsilon || dv > epsilon) {
      if (dv > du) {
        a = 1.0;
        b = -(p2.x - p1.x) / (p2.y - p1.y);
        c = -(p1.x + b * p1.y);
      }
      else {
        a = -(p2.y - p1.y) / (p2.x - p1.x);
        b = 1.0;
        c = -(a * p1.x + p1.y);
      }

      const r3 = a * p3.x + b * p3.y + c;
      const r4 = a * p4.x + b * p4.y + c;

      if (globalThis.Math.abs(r3) < epsilon && globalThis.Math.abs(r4) < epsilon) {
        coLinear = true;
      }
      else if ((r3 > -epsilon && r4 > -epsilon) || (r3 < epsilon && r4 < epsilon)) {
        return false;
      }
    }

    if (coLinear === false) {
      du = globalThis.Math.abs(p4.x - p3.x);
      dv = globalThis.Math.abs(p4.y - p3.y);
      if (du > epsilon || dv > epsilon) {
        if (dv > du) {
          a = 1.0;
          b = -(p4.x - p3.x) / (p4.y - p3.y);
          c = -(p3.x + b * p3.y);
        }
        else {
          a = -(p4.y - p3.y) / (p4.x - p3.x);
          b = 1.0;
          c = -(a * p3.x + p3.y);
        }

        const r1 = a * p1.x + b * p1.y + c;
        const r2 = a * p2.x + b * p2.y + c;

        if (globalThis.Math.abs(r1) < epsilon && globalThis.Math.abs(r2) < epsilon) {
          coLinear = true;
        }
        else if ((r1 > -epsilon && r2 > -epsilon) || (r1 < epsilon && r2 < epsilon)) {
          return false;
        }
      }
    }

    if (coLinear === false) {
      return true;
    }

    // Co-linear segments never intersect: treat as slightly apart.
    return false;
  }

  /**
  Handles concave faces and faces with >4 vertices.
  */
  private static doComplexFace(
    n: number,
    v: number[],
    points: Vector3Dd[],
    normalHolder: Vector3Dd[], // One-element holder (C++ `Vector3Dd *normal`)
    twoSided: boolean,
    context: ParseRuntimeContext,
    epsilon: number,
  ): void {
    let center = new Vector3Dd();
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

    const out = new Array<boolean>(MgfVertexFaceEntitySupport.MAXIMUM_FACE_VERTICES + 1).fill(false);
    for (let i = 0; i < n; i++) {
      out[i] = false;
    }

    let p1 = max;
    let p0 = p1 - 1;
    if (p0 < 0) {
      p0 = n - 1;
    }
    let p2 = (p1 + 1) % n;
    let normal = points[p2]!.subtract(points[p1]!).crossProduct(points[p0]!.subtract(points[p1]!));
    normal = normal.normalized(epsilon);
    normalHolder[0] = normal;
    const index = (normal.dominantAxis() as CoordinateAxis);

    const q = new Array<Vector2Dd>(MgfVertexFaceEntitySupport.MAXIMUM_FACE_VERTICES + 1);
    for (let i = 0; i < n; i++) {
      q[i] = new Vector2Dd();
      q[i] = MgfVertexFaceEntitySupport.vectorProject(points[i]!, index);
    }

    let corners = n;
    let nn = new Vector3Dd();

    p0 = -1;
    while (corners >= 3) {
      const start = p0;
      let d = 0.0;
      let a = 0.0;
      let good: boolean;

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

            if (MgfVertexFaceEntitySupport.pointInsideTriangle2D(q[i]!, q[p0]!, q[p1]!, q[p2]!, epsilon)) {
              good = false;
            }

            const j = (i + 1) % n;
            if (out[j] || v[j] === v[p0]) {
              continue;
            }

            if (MgfVertexFaceEntitySupport.segmentsIntersect2D(q[p2]!, q[p0]!, q[i]!, q[j]!, epsilon)) {
              good = false;
            }
          }
        }
      } while (d > 1.0 || !good!);

      if (p0 === start) {
        MgfEntityControl.doError("mis-built polygonal face", context);
        return;
      }

      if (globalThis.Math.abs(a) > epsilon) {
        // Avoid degenerate faces
        MgfVertexFaceEntitySupport.addFace(v[p0]!, v[p1]!, v[p2]!, -1, twoSided, context);
      }

      out[p1] = true;
      corners--;
    }
  }

  public static handleFaceEntity(argv: string[], context: ParseRuntimeContext): number {
    const argc = argv.length;
    if (argc < 4) {
      MgfEntityControl.doError("too few vertices in face", context);
      return ParseErrorContext.MGF_OK; // Don't stop parsing
    }

    if (argc - 1 > MgfVertexFaceEntitySupport.MAXIMUM_FACE_VERTICES) {
      MgfEntityControl.doWarning(
        "too many vertices in face. Recompile the program with larger MAXIMUM_FACE_VERTICES constant in read mgf",
        context,
      );
      return ParseErrorContext.MGF_OK;
    }

    // A new surface when the material changes, or when there is none (after
    // the end of an empty object)
    if (
      context.inComplex === false
      && (!context.inSurface || MgfMaterialEntitySupport.mgfMaterialChanged(context.currentMaterial, context))
    ) {
      if (context.inSurface) {
        MgfObjectNameSupport.mgfObjectSurfaceDone(context);
      }
      MgfObjectNameSupport.mgfObjectNewSurface(context);
      MgfMaterialEntitySupport.mgfGetCurrentMaterial(context.singleSided, context, VSDK.EPSILON);
    }

    const v = new Array<number>(MgfVertexFaceEntitySupport.MAXIMUM_FACE_VERTICES + 1);
    const points = new Array<Vector3Dd>(MgfVertexFaceEntitySupport.MAXIMUM_FACE_VERTICES + 1);
    const twoSided = context.currentMaterial !== null && context.currentMaterial.isSided() === false;

    for (let i = 0; i < argc - 1; i++) {
      v[i] = MgfVertexFaceEntitySupport.getVertex(argv[i + 1]!, context, points, i, VSDK.EPSILON);
      if (v[i]! < 0) {
        return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
      }
      if (twoSided) {
        (context.geometryBuildState.sceneBuilder as MgfSceneBuilder).addBackVertex(v[i]!);
      }
    }

    const normal = MgfVertexFaceEntitySupport.faceNormal(argc - 1, points, VSDK.EPSILON);
    if (normal === null) {
      MgfEntityControl.doWarning("degenerate face", context);
      return ParseErrorContext.MGF_OK; // Ignore generated face
    }

    if (argc === 4) {
      // Triangles
      MgfVertexFaceEntitySupport.addFace(v[0]!, v[1]!, v[2]!, -1, twoSided, context);
    }
    else if (argc === 5 && (context.inComplex || MgfVertexFaceEntitySupport.faceIsConvex(argc - 1, points, normal))) {
      // Convex quadrilaterals
      MgfVertexFaceEntitySupport.addFace(v[0]!, v[1]!, v[2]!, v[3]!, twoSided, context);
    }
    else {
      // Concave quadrilaterals and more than 4 vertices
      MgfVertexFaceEntitySupport.doComplexFace(argc - 1, v, points, [normal], twoSided, context, VSDK.EPSILON);
    }

    return ParseErrorContext.MGF_OK;
  }

  public static handleSurfaceEntity(argv: string[], context: ParseRuntimeContext): number {
    const argc = argv.length;
    if (context.inComplex) {
      // mgfEntitySphere calls mgfEntityCone
      return MgfVertexFaceEntitySupport.doDiscreteConic(argv, context);
    }
    context.inComplex = true;
    context.geometryBuildState.inComplex = true;
    if (context.inSurface) {
      MgfObjectNameSupport.mgfObjectSurfaceDone(context);
    }
    MgfObjectNameSupport.mgfObjectNewSurface(context);
    MgfMaterialEntitySupport.mgfGetCurrentMaterial(context.singleSided, context, VSDK.EPSILON);

    const errcode = MgfVertexFaceEntitySupport.doDiscreteConic(argv, context);

    MgfObjectNameSupport.mgfObjectSurfaceDone(context);
    context.inComplex = false;
    context.geometryBuildState.inComplex = false;

    return errcode;
  }

  /**
  Eliminates the holes by creating seems to the nearest vertex
  on another contour. Creates an argument list for the face
  without hole entity handling routine MgfVertexFaceEntitySupport.handleFaceEntity() and calls it
  */
  public static handleFaceWithHolesEntity(argv: string[], context: ParseRuntimeContext): number {
    const argc = argv.length;
    const maximumFaceVertices = MgfVertexFaceEntitySupport.MAXIMUM_FACE_VERTICES;
    // v[i] = location of vertex argv[i]
    const v = new Array<Vector3Dd>(maximumFaceVertices + 1);
    // copied[i] tells if the vertex argv[i] has been copied to new contour
    const copied = new Array<boolean>(maximumFaceVertices + 1).fill(false);
    // newContour[i] will contain the i-th vertex of the face with eliminated holes
    const newContour = new Array<number>(maximumFaceVertices).fill(0);
    let i: number;

    if (argc - 1 > maximumFaceVertices) {
      MgfEntityControl.doWarning(
        "too many vertices in face. Recompile the program with larger MAXIMUM_FACE_VERTICES constant in read mgf",
        context,
      );
      return ParseErrorContext.MGF_OK; // No reason to stop parsing the input
    }

    // Get the location of the vertices: the location of the vertex
    // argv[i] is kept in v[i] (i=1 ... argc-1, and argv[i] not a contour
    // separator)
    for (i = 1; i < argc; i++) {
      if (argv[i]!.charAt(0) === "-") {
        // Skip contour separators
        continue;
      }

      const vp = MgfVertexFaceEntitySupport.getNamedVertex(argv[i]!, context);
      if (vp === null) {
        // Undefined vertex
        return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
      }
      v[i] = MgfTransformationSupport.mgfTransformPoint(vp.p, context); // Transform with the current transform

      copied[i] = false; // Vertex not yet copied to argumentsToFaceWithoutHoles
    }

    // Copy the outer contour
    let numberOfVerticesInNewContour = 0;
    for (i = 1; i < argc && argv[i]!.charAt(0) !== "-"; i++) {
      newContour[numberOfVerticesInNewContour++] = i;
      copied[i] = true;
    }

    // Find next not yet copied vertex in argv (i++ should suffice, but
    // this way we can also skip multiple "-"s ...)
    for (; i < argc; i++) {
      if (argv[i]!.charAt(0) === "-") {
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
      let first: number;
      let last: number;
      let j: number;
      let k: number;

      // Find the not yet copied vertex that is nearest to the already
      // copied ones
      let nearestCopied = 0;
      let nearestOther = 0;
      let minimumDistance = MgfTessellationMath.HUGE_DISTANCE;
      for (j = i; j < argc; j++) {
        if (argv[j]!.charAt(0) === "-" || copied[j]) {
          // Contour separator or already copied vertex
          continue;
        }

        for (k = 0; k < numberOfVerticesInNewContour; k++) {
          const index = newContour[k]!;
          const d = MgfTessellationMath.distanceSquared(v[j]!, v[index]!);
          if (d < minimumDistance) {
            minimumDistance = d;
            nearestCopied = k;
            nearestOther = j;
          }
        }
      }

      // Find first vertex of this nearest contour
      for (first = nearestOther; argv[first]!.charAt(0) !== "-"; first--) {
      }
      first++;

      // Find last vertex in this nearest contour
      for (last = nearestOther; last < argc && argv[last]!.charAt(0) !== "-"; last++) {
      }
      last--;

      // Number of vertices in the nearest contour
      const num = last - first + 1;

      // Create num+2 extra vertices in new contour
      if (numberOfVerticesInNewContour + num + 2 > maximumFaceVertices) {
        MgfEntityControl.doWarning(
          "too many vertices in face. Recompile the program with larger MAXIMUM_FACE_VERTICES constant in read mgf",
          context,
        );
        return ParseErrorContext.MGF_OK; // No reason to stop parsing the input
      }

      // Shift the elements in new contour starting at position nearestCopied
      // num+2 places further. Vertex new contour[nearestCopied] will be connected
      // to vertex nearestOther ... last, first ... nearestOther and
      // back to newContour[nearestCopied]
      for (k = numberOfVerticesInNewContour - 1; k >= nearestCopied; k--) {
        newContour[k + num + 2] = newContour[k]!;
      }
      numberOfVerticesInNewContour += num + 2;

      // Insert the vertices of the nearest contour (closing the loop)
      k = nearestCopied + 1;
      for (j = nearestOther; j <= last; j++) {
        newContour[k++] = j;
        copied[j] = true;
      }
      for (j = first; j <= nearestOther && j <= maximumFaceVertices; j++) {
        newContour[k++] = j;
        copied[j] = true;
      }

      // Find next not yet copied vertex in argv
      for (; i < argc; i++) {
        if (argv[i]!.charAt(0) === "-") {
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
    const argumentsToFaceWithoutHoles: string[] = ["f"];
    for (i = 0; i < numberOfVerticesInNewContour; i++) {
      argumentsToFaceWithoutHoles.push(argv[newContour[i]!]!);
    }

    // And handle the face without holes
    return MgfVertexFaceEntitySupport.handleFaceEntity(argumentsToFaceWithoutHoles, context);
  }

  /**
  Handle a vertex entity.
  */
  public static handleVertexEntity(av: string[], context: ParseRuntimeContext): number {
    const ac = av.length;
    const vertices = context.vertexRepository;
    let currentVertexContext = vertices.currentVertex;
    let templateVertex: VertexContext | null;

    switch (MgfEntityControl.mgfEntity(av[0]!, context)) {
      case EntityTypeContext.VERTEX:
        // Get/set vertex context
        if (ac > 4) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (ac === 1) {
          // Set unnamed vertex context
          vertices.unNamedVertexContext.copy(vertices.defaultVertexContext);
          currentVertexContext = vertices.unNamedVertexContext;
          vertices.currentVertex = currentVertexContext;
          context.currentVertexName = "";
          context.geometryBuildState.currentVertexName = "";
          return ParseErrorContext.MGF_OK;
        }
        if (TokenValidationContext.isName(av[1]!) === false) {
          return ParseErrorContext.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        currentVertexContext = vertices.find(av[1]!); // Lookup context
        vertices.currentVertex = currentVertexContext;
        context.currentVertexName = currentVertexContext !== null ? av[1]! : "";
        context.geometryBuildState.currentVertexName = context.currentVertexName;
        if (ac === 2) {
          // Re-establish previous context
          if (currentVertexContext === null) {
            return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
          }
          return ParseErrorContext.MGF_OK;
        }
        if (av[2]!.length !== 1 || av[2]!.charAt(0) !== "=") {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        if (currentVertexContext === null) {
          // Create new vertex context
          context.currentVertexName = av[1]!;
          context.geometryBuildState.currentVertexName = context.currentVertexName;
          currentVertexContext = vertices.create(context.currentVertexName);
          vertices.currentVertex = currentVertexContext;
        }
        if (ac === 3) {
          // Use default template
          currentVertexContext.copy(vertices.defaultVertexContext);
          return ParseErrorContext.MGF_OK;
        }
        templateVertex = vertices.find(av[3]!); // Lookup template
        if (templateVertex === null) {
          return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        currentVertexContext.copy(templateVertex);
        currentVertexContext.clock++;
        return ParseErrorContext.MGF_OK;
      case EntityTypeContext.MGF_POINT:
        // Set point
        if (ac !== 4) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (
          TokenValidationContext.isFloat(av[1]!) === false
          || TokenValidationContext.isFloat(av[2]!) === false
          || TokenValidationContext.isFloat(av[3]!) === false
        ) {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        if (currentVertexContext === null) {
          return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        currentVertexContext.p = new Vector3Dd(Number.parseFloat(av[1]!), Number.parseFloat(av[2]!), Number.parseFloat(av[3]!));
        currentVertexContext.clock++;
        return ParseErrorContext.MGF_OK;
      case EntityTypeContext.MGF_NORMAL:
        // Set normal
        if (ac !== 4) {
          return ParseErrorContext.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (
          TokenValidationContext.isFloat(av[1]!) === false
          || TokenValidationContext.isFloat(av[2]!) === false
          || TokenValidationContext.isFloat(av[3]!) === false
        ) {
          return ParseErrorContext.MGF_ERROR_ARGUMENT_TYPE;
        }
        if (currentVertexContext === null) {
          return ParseErrorContext.MGF_ERROR_UNDEFINED_REFERENCE;
        }
        const normalHolder: Vector3Dd[] = [
          new Vector3Dd(Number.parseFloat(av[1]!), Number.parseFloat(av[2]!), Number.parseFloat(av[3]!))
        ];
        MgfTessellationMath.normalizeAndGivePreviousNorm(normalHolder, VSDK.EPSILON);
        currentVertexContext.n = normalHolder[0]!;
        currentVertexContext.clock++;
        return ParseErrorContext.MGF_OK;
      default:
        break;
    }
    return ParseErrorContext.MGF_ERROR_UNKNOWN_ENTITY;
  }

  /**
  Get a named vertex.
  */
  public static getNamedVertex(name: string, context: ParseRuntimeContext): VertexContext | null {
    return context.vertexRepository.find(name);
  }

  public static initGeometryContextTables(context: ParseRuntimeContext): void {
    context.vertexRepository.reset();
    context.currentVertexName = "";
    context.geometryBuildState.currentVertexName = "";
  }
}

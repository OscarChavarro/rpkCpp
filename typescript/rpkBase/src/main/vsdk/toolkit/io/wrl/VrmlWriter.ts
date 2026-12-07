/**
Saves a model as a VRML 2.0 file: the viewpoints of the camera and one
IndexedFaceSet with a color per vertex, taken from a VrmlFaceSet. Building the
face set from the result of a radiance computation is the caller's work
*/

import { OutputStream } from "vitral/dist/java/io/OutputStream";
import { String as JavaString } from "vitral/dist/java/lang/String";
import { Matrix4x4d } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Matrix4x4d";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { Camera } from "vitral/dist/vsdk/toolkit/environment/camera/Camera";
import { VSDK } from "vitral/dist/vsdk/toolkit/common/VSDK";
import { Logger as VsdkLogger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { VrmlFaceSet } from "./VrmlFaceSet";

export class VrmlWriter {
  private static readonly MAXIMUM_CAMERA_STACK = 20;
  private static readonly RPK_HOME = "http://www.cs.kuleuven.ac.be/cwis/research/graphics/RENDERPARK/";
  private static readonly cameraStack: Camera[] = (() => {
    const stack = new Array<Camera>(VrmlWriter.MAXIMUM_CAMERA_STACK);
    for (let i = 0; i < stack.length; i++) {
      stack[i] = new Camera();
    }
    return stack;
  })();

  private constructor() {
  }

  private static formatToString(format: string | null, ...argumentsList: unknown[]): string {
    if (format === null) {
      return "";
    }
    return JavaString.format(format, ...argumentsList).toString();
  }

  private static writeFormatted(outputStream: OutputStream | null, format: string | null, ...argumentsList: unknown[]): void {
    if (outputStream === null || format === null) {
      return;
    }

    let text = "";
    try {
      text = VrmlWriter.formatToString(format, ...argumentsList);
    }
    catch (_ignored) {
      text = "";
    }

    if (text.length <= 0) {
      return;
    }

    const bytes = Buffer.from(text, "utf8");
    try {
      outputStream.writeBytes(bytes, 0, bytes.length);
    }
    catch (_ignored) {
    }
  }

  private static nextSavedCamera(previous: Camera | null): Camera | null {
    if (previous === null) {
      return null;
    }

    let index = -1;
    for (let i = 0; i < VrmlWriter.cameraStack.length; i++) {
      if (VrmlWriter.cameraStack[i] === previous) {
        index = i;
        break;
      }
    }

    if (index <= 0) {
      return null;
    }
    return VrmlWriter.cameraStack[index - 1] ?? null;
  }

  /**
  @param modelRotationAxis one-element holder (C++ `Vector3Dd *`)
  @param modelRotationAngle one-element holder (C++ `double *`)
  */
  private static transformModel(camera: Camera, modelRotationAxis: Vector3Dd[], modelRotationAngle: number[], epsilon: number): Matrix4x4d {
    let upAxis = new Vector3Dd();
    upAxis = new Vector3Dd(0.0, 1.0, 0.0);
    const cosA = camera.getUp().dotProduct(upAxis);
    if (cosA < 1.0 - epsilon) {
      modelRotationAngle[0] = globalThis.Math.acos(cosA);
      modelRotationAxis[0] = camera.getUp().crossProduct(upAxis);
      modelRotationAxis[0] = modelRotationAxis[0].normalized(epsilon);
      return new Matrix4x4d().axisRotation(modelRotationAngle[0], modelRotationAxis[0]);
    }

    modelRotationAxis[0] = new Vector3Dd(0.0, 1.0, 0.0);
    modelRotationAngle[0] = 0.0;
    return new Matrix4x4d();
  }

  /**
  Recovers the rotation axis and angle from the given rotation matrix.
  There is no check whether the transform really is a rotation.
  @param angle one-element holder (C++ `double *`)
  @param axis one-element holder (C++ `Vector3Dd *`)
  */
  private static recoverRotationParameters(rotation: Matrix4x4d, angle: number[], axis: Vector3Dd[], epsilon: number): void {
    const c = (((rotation.get(0, 0) + rotation.get(1, 1)) + rotation.get(2, 2)) - 1.0) * 0.5;
    if (c > 1.0 - epsilon) {
      angle[0] = 0.0;
      axis[0] = new Vector3Dd(0.0, 0.0, 1.0);
    }
    else if (c < -1.0 + epsilon) {
      angle[0] = globalThis.Math.PI;
      const x = globalThis.Math.sqrt((rotation.get(0, 0) + 1.0) * 0.5);
      let y = globalThis.Math.sqrt((rotation.get(1, 1) + 1.0) * 0.5);
      let z = globalThis.Math.sqrt((rotation.get(2, 2) + 1.0) * 0.5);

      // Assume x positive, determine sign of y and z
      if (rotation.get(1, 0) < 0.0) {
        y = -y;
      }
      if (rotation.get(2, 0) < 0.0) {
        z = -z;
      }
      axis[0] = new Vector3Dd(x, y, z);
    }
    else {
      angle[0] = globalThis.Math.acos(c);
      const s = globalThis.Math.sqrt(1.0 - (c * c));
      const r = 1.0 / (2.0 * s);
      axis[0] = new Vector3Dd(
        (rotation.get(2, 1) - rotation.get(1, 2)) * r,
        (rotation.get(0, 2) - rotation.get(2, 0)) * r,
        (rotation.get(1, 0) - rotation.get(0, 1)) * r);
    }
  }

  private static writeViewPoint(
    outputStream: OutputStream | null,
    modelTransform: Matrix4x4d,
    camera: Camera,
    viewPointName: string,
    epsilon: number
  ): void {
    let X = new Vector3Dd();
    let Y = new Vector3Dd();
    let Z = new Vector3Dd();
    const viewRotationAxisHolder = [new Vector3Dd()];
    const viewRotationAngle = [0.0];

    X = camera.getLeft().multiply(-1.0); // Right in window
    Y = camera.getUp(); // VRML wants y up
    Z = camera.getFront().multiply(-1.0); // VRML wants Z to point towards viewer

    // Apply model transform (its rotation part)
    const modelRotation = modelTransform.withoutTranslation();
    X = modelRotation.multiply(X);
    Y = modelRotation.multiply(Y);
    Z = modelRotation.multiply(Z);

    const orientation = [
      [X.x(), Y.x(), Z.x(), 0.0],
      [X.y(), Y.y(), Z.y(), 0.0],
      [X.z(), Y.z(), Z.z(), 0.0],
      [0.0, 0.0, 0.0, 1.0]
    ];
    VrmlWriter.recoverRotationParameters(new Matrix4x4d(orientation), viewRotationAngle, viewRotationAxisHolder, epsilon);
    const viewRotationAxis = viewRotationAxisHolder[0]!;

    const eyePosition = modelRotation.multiply(camera.getPosition());

    // VRML field of view is the full angle of the smaller window side;
    // the camera's is the full vertical angle
    let fieldOfView = camera.getFov() * globalThis.Math.PI / 180.0;
    const aspect = camera.getViewportXSize() / camera.getViewportYSize();
    if (aspect < 1.0) {
      fieldOfView = 2.0 * globalThis.Math.atan(aspect * globalThis.Math.tan(fieldOfView / 2.0));
    }

    VrmlWriter.writeFormatted(
      outputStream,
      "Viewpoint {\n  position %g %g %g\n  orientation %g %g %g %g\n  fieldOfView %g\n  description \"%s\"\n}\n\n",
      eyePosition.x(),
      eyePosition.y(),
      eyePosition.z(),
      viewRotationAxis.x(),
      viewRotationAxis.y(),
      viewRotationAxis.z(),
      viewRotationAngle[0],
      fieldOfView,
      viewPointName
    );
  }

  private static writeViewPoints(camera: Camera, outputStream: OutputStream | null, modelTransform: Matrix4x4d, epsilon: number): void {
    let localCamera: Camera | null = null;
    let count = 1;
    VrmlWriter.writeViewPoint(outputStream, modelTransform, camera, "ViewPoint 1", epsilon);
    while ((localCamera = VrmlWriter.nextSavedCamera(localCamera)) !== null) {
      count++;
      const viewPointName = `ViewPoint ${count}`;
      VrmlWriter.writeViewPoint(outputStream, modelTransform, localCamera, viewPointName, epsilon);
    }
  }

  private static writeHeader(camera: Camera, outputStream: OutputStream | null, backfaceCulling: boolean, epsilon: number): void {
    const modelRotationAxisHolder = [new Vector3Dd()];
    const modelRotationAngle = [0.0];

    VrmlWriter.writeFormatted(outputStream, "#VRML V2.0 utf8\n\n");
    VrmlWriter.writeFormatted(
      outputStream,
      "WorldInfo {\n  title \"%s\"\n  info [ \"Created using RenderPark (%s)\" ]\n}\n\n",
      "Some nice model",
      VrmlWriter.RPK_HOME
    );
    VrmlWriter.writeFormatted(outputStream, "NavigationInfo {\n type \"WALK\"\n headlight FALSE\n}\n\n");

    const modelTransform = VrmlWriter.transformModel(camera, modelRotationAxisHolder, modelRotationAngle, epsilon);
    const modelRotationAxis = modelRotationAxisHolder[0]!;
    VrmlWriter.writeViewPoints(camera, outputStream, modelTransform, epsilon);

    VrmlWriter.writeFormatted(
      outputStream,
      "Transform {\n  rotation %g %g %g %g\n  children [\n    Shape {\n      geometry IndexedFaceSet {\n",
      modelRotationAxis.x(),
      modelRotationAxis.y(),
      modelRotationAxis.z(),
      modelRotationAngle[0]
    );
    VrmlWriter.writeFormatted(outputStream, "\tsolid %s\n", backfaceCulling ? "TRUE" : "FALSE");
  }

  private static writeTrailer(outputStream: OutputStream | null): void {
    VrmlWriter.writeFormatted(outputStream, "      }\n    }\n  ]\n}\n\n");
  }

  /**
  Writes the vertex positions, four per line
  */
  private static writeCoordinates(outputStream: OutputStream | null, faceSet: VrmlFaceSet): void {
    VrmlWriter.writeFormatted(outputStream, "%s", "\tcoord Coordinate {\n\t  point [ ");
    for (let i = 0; i < faceSet.getNumberOfVertices(); i++) {
      if (i > 0) {
        VrmlWriter.writeFormatted(outputStream, "%s", ", ");
      }
      if ((i + 1) % 4 === 0) {
        VrmlWriter.writeFormatted(outputStream, "%s", "\n\t  ");
      }
      const point = faceSet.getPoint(i);
      VrmlWriter.writeFormatted(outputStream, "%g %g %g", point.x(), point.y(), point.z());
    }
    VrmlWriter.writeFormatted(outputStream, "%s", " ] ");
    VrmlWriter.writeFormatted(outputStream, "%s", "\n\t}\n");
  }

  /**
  Writes the color of each vertex, four per line
  */
  private static writeColors(outputStream: OutputStream | null, smoothShading: boolean, faceSet: VrmlFaceSet): void {
    if (!smoothShading) {
      VsdkLogger.reportMessage(null, VsdkLogger.WARNING, "", "I assume you want a smooth shaded model ...");
    }
    VrmlWriter.writeFormatted(outputStream, "\tcolorPerVertex %s\n", "TRUE");
    VrmlWriter.writeFormatted(outputStream, "%s", "\tcolor Color {\n\t  color [ ");
    for (let i = 0; i < faceSet.getNumberOfVertices(); i++) {
      if (i > 0) {
        VrmlWriter.writeFormatted(outputStream, "%s", ", ");
      }
      if ((i + 1) % 4 === 0) {
        VrmlWriter.writeFormatted(outputStream, "%s", "\n\t  ");
      }
      const color = faceSet.getColor(i);
      VrmlWriter.writeFormatted(outputStream, "%.3g %.3g %.3g", color.r, color.g, color.b);
    }
    VrmlWriter.writeFormatted(outputStream, "%s", " ] ");
    VrmlWriter.writeFormatted(outputStream, "%s", "\n\t}\n");
  }

  /**
  Writes one entry of the coordIndex list, twenty per line
  @param numberOfWrites one-element holder (C++ `int *`)
  */
  private static writeCoordinateIndex(outputStream: OutputStream | null, index: number, numberOfWrites: number[]): void {
    numberOfWrites[0]!++;
    if (numberOfWrites[0]! % 20 === 0) {
      VrmlWriter.writeFormatted(outputStream, "%s", "\n\t  ");
    }
    VrmlWriter.writeFormatted(outputStream, "%d ", index);
  }

  /**
  Writes the faces: the indices of their vertices, which follow one another in
  the coordinate list, each face closed by -1
  */
  private static writeCoordinateIndices(outputStream: OutputStream | null, faceSet: VrmlFaceSet): void {
    const numberOfWrites = [0];
    let vertex = 0;
    VrmlWriter.writeFormatted(outputStream, "%s", "\tcoordIndex [ ");
    for (let face = 0; face < faceSet.getNumberOfFaces(); face++) {
      for (let i = 0; i < faceSet.getFaceSize(face); i++) {
        VrmlWriter.writeCoordinateIndex(outputStream, vertex, numberOfWrites);
        vertex++;
      }
      VrmlWriter.writeCoordinateIndex(outputStream, -1, numberOfWrites);
    }
    VrmlWriter.writeFormatted(outputStream, "%s", " ]\n");
  }

  /**
  @param backfaceCulling true to mark the face set as solid, so that viewers
  may cull its back faces
  @param smoothShading false only to warn that the vertex colors are
  written anyway (the model is always smooth shaded)
  */
  public static write(
    camera: Camera,
    outputStream: OutputStream | null,
    backfaceCulling: boolean,
    smoothShading: boolean,
    faceSet: VrmlFaceSet,
    epsilon: number
  ): void {
    if (outputStream === null) {
      return;
    }
    VrmlWriter.writeHeader(camera, outputStream, backfaceCulling, epsilon);
    VrmlWriter.writeCoordinates(outputStream, faceSet);
    VrmlWriter.writeColors(outputStream, smoothShading, faceSet);
    VrmlWriter.writeCoordinateIndices(outputStream, faceSet);
    VrmlWriter.writeTrailer(outputStream);
  }
}

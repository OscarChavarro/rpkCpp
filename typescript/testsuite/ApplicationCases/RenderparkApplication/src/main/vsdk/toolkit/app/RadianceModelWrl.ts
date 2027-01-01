import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { Matrix4x4d } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { Camera } from "@vitral/base/vsdk/toolkit/environment/camera/Camera";
import { WriterWrl } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/WriterWrl";
import { WrlBuiltInNodeTypes } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/WrlBuiltInNodeTypes";
import { WrlCameraMapping } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/WrlCameraMapping";
import { WrlDocument } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/WrlDocument";
import { WrlFieldDeclaration } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/WrlFieldDeclaration";
import { WrlFieldTypeId } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/WrlFieldTypeId";
import { WrlFieldValue } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/WrlFieldValue";
import { WrlNode } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/WrlNode";
import { WrlNodeField } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/WrlNodeField";
import { WrlPrototype } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/WrlPrototype";
import { WrlRoute } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/WrlRoute";
import { WrlStatement } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/WrlStatement";

/**
The model of a radiance computation as a VRML 97 document, for VITRAL's
`WriterWrl` (plan doc/wrlWriterAlignmentPlan.md, section 8). It holds
polygonal faces, each with its own vertices (not shared with other faces)
and a display color per vertex, and knows nothing about the radiance method
that produced them.

The document has:
- a `WorldInfo` and a `NavigationInfo` (WALK, no headlight);
- the camera as a `Viewpoint` (`WrlCameraMapping`);
- a `Transform` that turns the camera's up vector onto +Y, the up of VRML,
  with one `Shape` of one `IndexedFaceSet`: the faces, a color per vertex,
  and `solid` set by back-face culling.

The colors keep three significant digits, as RenderPark always wrote them.
*/
export class RadianceModelWrl {
  private static readonly RPK_HOME = "http://www.cs.kuleuven.ac.be/cwis/research/graphics/RENDERPARK/";
  private static readonly COLOR_DIGITS = 3;

  private readonly points: ArrayList<Vector3Dd>; // Vertex positions, face after face
  private readonly colors: ArrayList<ColorRgb>; // One display color per vertex position
  private readonly faceSizes: ArrayList<number>; // Number of vertices of each face

  public constructor() {
    this.points = new ArrayList<Vector3Dd>();
    this.colors = new ArrayList<ColorRgb>();
    this.faceSizes = new ArrayList<number>();
  }

  public addFace(numberOfVertices: number, facePoints: Vector3Dd[], faceColors: ColorRgb[]): void {
    for (let i = 0; i < numberOfVertices; i++) {
      this.points.add(facePoints[i]!);
      this.colors.add(faceColors[i]!);
    }
    this.faceSizes.add(numberOfVertices);
  }

  public getNumberOfFaces(): number {
    return this.faceSizes.size();
  }

  private static roundedColor(value: number): number {
    return Number(WriterWrl.formatNumber(value, RadianceModelWrl.COLOR_DIGITS));
  }

  /**
  The rotation that takes the up vector onto +Y. When up is -Y any axis
  normal to it serves; X is taken
  @param axis one-element output holder
  @param angle one-element output holder
  */
  private static upToY(up: Vector3Dd, epsilon: number, axis: Vector3Dd[], angle: number[]): void {
    const yAxis = new Vector3Dd(0.0, 1.0, 0.0);
    const cosA = up.dotProduct(yAxis);
    if (cosA >= 1.0 - epsilon) {
      axis[0] = yAxis;
      angle[0] = 0.0;
      return;
    }
    angle[0] = Math.acos(cosA);
    if (cosA <= -1.0 + epsilon) {
      axis[0] = new Vector3Dd(1.0, 0.0, 0.0);
      return;
    }
    axis[0] = up.crossProduct(yAxis).normalized(epsilon);
  }

  private static addNode(typeName: string, fields: ArrayList<WrlNodeField>, nodes: ArrayList<WrlNode>): WrlNode {
    const node = new WrlNode(
      WrlBuiltInNodeTypes.find(typeName)!,
      "",
      fields,
      new ArrayList<WrlFieldDeclaration>(),
      new ArrayList<WrlStatement>(),
      0);
    nodes.add(node);
    return node;
  }

  private static listOf(node: WrlNode): ArrayList<WrlNode> {
    const list = new ArrayList<WrlNode>();
    list.add(node);
    return list;
  }

  private static numbersOf(...values: number[]): ArrayList<number> {
    const list = new ArrayList<number>();
    for (const value of values) {
      list.add(value);
    }
    return list;
  }

  private static stringsOf(value: string): ArrayList<string> {
    const list = new ArrayList<string>();
    list.add(value);
    return list;
  }

  /**
  The faces, each closed by -1 in coordIndex; their vertices follow one
  another in the coordinate list
  */
  private addFaceSet(backfaceCulling: boolean, nodes: ArrayList<WrlNode>): WrlNode {
    const coordinates = new ArrayList<number>();
    const vertexColors = new ArrayList<number>();
    for (let i = 0; i < this.points.size(); i++) {
      coordinates.add(this.points.get(i).x());
      coordinates.add(this.points.get(i).y());
      coordinates.add(this.points.get(i).z());
      vertexColors.add(RadianceModelWrl.roundedColor(this.colors.get(i).getR()));
      vertexColors.add(RadianceModelWrl.roundedColor(this.colors.get(i).getG()));
      vertexColors.add(RadianceModelWrl.roundedColor(this.colors.get(i).getB()));
    }
    const indices = new ArrayList<number>();
    let vertex = 0;
    for (let face = 0; face < this.faceSizes.size(); face++) {
      for (let i = 0; i < this.faceSizes.get(face); i++) {
        indices.add(vertex);
        vertex++;
      }
      indices.add(-1.0);
    }

    const coordinateFields = new ArrayList<WrlNodeField>();
    coordinateFields.add(new WrlNodeField("point", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_MFVEC3F, coordinates)));
    const colorFields = new ArrayList<WrlNodeField>();
    colorFields.add(new WrlNodeField("color", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_MFCOLOR, vertexColors)));

    const coordinate = RadianceModelWrl.listOf(RadianceModelWrl.addNode("Coordinate", coordinateFields, nodes));
    const color = RadianceModelWrl.listOf(RadianceModelWrl.addNode("Color", colorFields, nodes));

    const fields = new ArrayList<WrlNodeField>();
    fields.add(new WrlNodeField("solid", WrlFieldValue.ofBoolean(backfaceCulling)));
    fields.add(new WrlNodeField("coord", WrlFieldValue.ofNodes(WrlFieldTypeId.WRL_SFNODE, coordinate)));
    fields.add(new WrlNodeField("colorPerVertex", WrlFieldValue.ofBoolean(true)));
    fields.add(new WrlNodeField("color", WrlFieldValue.ofNodes(WrlFieldTypeId.WRL_SFNODE, color)));
    fields.add(new WrlNodeField("coordIndex", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_MFINT32, indices)));
    return RadianceModelWrl.addNode("IndexedFaceSet", fields, nodes);
  }

  /**
  The document of the faces seen by the camera.
  @param backfaceCulling true to mark the face set as solid, so that
  viewers may cull its back faces
  */
  public toDocument(camera: Camera, backfaceCulling: boolean, epsilon: number): WrlDocument {
    const nodes = new ArrayList<WrlNode>();
    const statements = new ArrayList<WrlStatement>();

    const worldInfo = new ArrayList<WrlNodeField>();
    worldInfo.add(new WrlNodeField("title", WrlFieldValue.ofString("Some nice model")));
    worldInfo.add(new WrlNodeField("info", WrlFieldValue.ofStrings(WrlFieldTypeId.WRL_MFSTRING,
      RadianceModelWrl.stringsOf("Created using RenderPark (" + RadianceModelWrl.RPK_HOME + ")"))));
    statements.add(WrlStatement.ofNode(RadianceModelWrl.addNode("WorldInfo", worldInfo, nodes)));

    const navigationInfo = new ArrayList<WrlNodeField>();
    navigationInfo.add(new WrlNodeField("type", WrlFieldValue.ofStrings(WrlFieldTypeId.WRL_MFSTRING,
      RadianceModelWrl.stringsOf("WALK"))));
    navigationInfo.add(new WrlNodeField("headlight", WrlFieldValue.ofBoolean(false)));
    statements.add(WrlStatement.ofNode(RadianceModelWrl.addNode("NavigationInfo", navigationInfo, nodes)));

    const modelAxis: Vector3Dd[] = [new Vector3Dd()];
    const modelAngle: number[] = [0.0];
    RadianceModelWrl.upToY(camera.getUp(), epsilon, modelAxis, modelAngle);
    const modelRotation = new Matrix4x4d().axisRotation(modelAngle[0]!, modelAxis[0]!);

    // The Viewpoint is a sibling of the Transform: it is placed by the same rotation
    const position: Vector3Dd[] = [new Vector3Dd()];
    const axis: Vector3Dd[] = [new Vector3Dd()];
    const angle = new Float64Array(1);
    const fieldOfView = new Float64Array(1);
    WrlCameraMapping.computeViewpoint(camera, modelRotation, position, axis, angle, fieldOfView);
    const viewpoint = new ArrayList<WrlNodeField>();
    viewpoint.add(new WrlNodeField("position", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_SFVEC3F,
      RadianceModelWrl.numbersOf(position[0]!.x(), position[0]!.y(), position[0]!.z()))));
    viewpoint.add(new WrlNodeField("orientation", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_SFROTATION,
      RadianceModelWrl.numbersOf(axis[0]!.x(), axis[0]!.y(), axis[0]!.z(), angle[0]!))));
    viewpoint.add(new WrlNodeField("fieldOfView", WrlFieldValue.ofNumber(WrlFieldTypeId.WRL_SFFLOAT, fieldOfView[0]!)));
    viewpoint.add(new WrlNodeField("description", WrlFieldValue.ofString("ViewPoint 1")));
    statements.add(WrlStatement.ofNode(RadianceModelWrl.addNode("Viewpoint", viewpoint, nodes)));

    const faceSet = RadianceModelWrl.listOf(this.addFaceSet(backfaceCulling, nodes));
    const shape = new ArrayList<WrlNodeField>();
    shape.add(new WrlNodeField("geometry", WrlFieldValue.ofNodes(WrlFieldTypeId.WRL_SFNODE, faceSet)));
    const children = RadianceModelWrl.listOf(RadianceModelWrl.addNode("Shape", shape, nodes));

    const transform = new ArrayList<WrlNodeField>();
    transform.add(new WrlNodeField("rotation", WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_SFROTATION,
      RadianceModelWrl.numbersOf(modelAxis[0]!.x(), modelAxis[0]!.y(), modelAxis[0]!.z(), modelAngle[0]!))));
    transform.add(new WrlNodeField("children", WrlFieldValue.ofNodes(WrlFieldTypeId.WRL_MFNODE, children)));
    statements.add(WrlStatement.ofNode(RadianceModelWrl.addNode("Transform", transform, nodes)));

    return new WrlDocument(
      "",
      statements,
      nodes,
      new ArrayList<WrlPrototype>(),
      new ArrayList<WrlRoute>());
  }
}

import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { Patch } from "../../environment/geometry/elements/Patch";
import { Vertex } from "../../environment/geometry/elements/Vertex";
import { MgfMaterialDefinition } from "../mgfBuilder/MgfMaterialDefinition";
import { MgfSceneBuilder } from "../mgfBuilder/MgfSceneBuilder";
import { Material } from "../../material/Material";
import { MaterialColorFlags } from "../../material/MaterialColorFlags";
import { PhongBidirectionalReflectanceDistributionFunction } from "../../material/PhongBidirectionalReflectanceDistributionFunction";
import { PhongBidirectionalScatteringDistributionFunction } from "../../material/PhongBidirectionalScatteringDistributionFunction";
import { PhongBidirectionalTransmittanceDistributionFunction } from "../../material/PhongBidirectionalTransmittanceDistributionFunction";
import { PhongEmittanceDistributionFunction } from "../../material/PhongEmittanceDistributionFunction";
import { MeshSurfaceVisitor } from "../../numericalAnalysis/MeshSurfaceVisitor";
import { Compound } from "../../skin/Compound";
import { Geometry } from "../../skin/Geometry";
import { GeometryClassId } from "../../skin/GeometryClassId";
import { MeshSurface } from "../../skin/MeshSurface";

/**
Builds RenderPark's scene model from the MGF reader: Vertex, Patch and its
back face twin, MeshSurface per surface and Compound per object. It owns
every geometry and material it creates. It builds the same scene from the
calls of a scene build file (io/bin) as from the MGF reader.
*/
export class MgfRpkSceneBuilder extends MgfSceneBuilder {
  public static readonly MAXIMUM_GEOMETRY_STACK_DEPTH = 100;

  private readonly initialMaterial: Material;
  private readonly epsilon: number;

  // Materials defined, in definition order (handles), and the selected one
  private materials: Material[] | null;
  private currentMaterial: Material;

  // Vertex handles: every front vertex created, in creation order
  private readonly vertices: Vertex[];

  // Lists of the open surface: they go to its MeshSurface
  private currentPointList: Vector3Dd[] | null;
  private currentNormalList: Vector3Dd[] | null;
  private currentVertexList: Vertex[] | null;
  private currentFaceList: Patch[] | null;

  // Geometry lists of the open objects
  private geometryStackHeadIndex: number;
  private readonly geometryStack: Array<Geometry[] | null>;
  private currentGeometryList: Geometry[] | null;

  // Every geometry created, for deletion
  private allGeometries: Geometry[];

  // Scene output
  private geometries: Geometry[] | null;

  /**
  initialMaterial is the material of the faces read before any material is
  selected
  */
  public constructor(initialMaterial: Material, epsilon: number) {
    super();
    this.initialMaterial = initialMaterial;
    this.epsilon = epsilon;
    this.materials = null;
    this.currentMaterial = initialMaterial;
    this.vertices = [];
    this.currentPointList = null;
    this.currentNormalList = null;
    this.currentVertexList = null;
    this.currentFaceList = null;
    this.geometryStackHeadIndex = 0;
    this.geometryStack = new Array<Geometry[] | null>(MgfRpkSceneBuilder.MAXIMUM_GEOMETRY_STACK_DEPTH).fill(null);
    this.currentGeometryList = null;
    this.allGeometries = [];
    this.geometries = null;
  }

  public beginScene(): void {
    this.currentGeometryList = [];
    if (this.materials === null) {
      this.materials = [];
    }
    this.geometryStackHeadIndex = 0;
  }

  public defineMaterial(definition: MgfMaterialDefinition): number {
    const emission = definition.getEmission();
    const reflection = definition.getReflection();
    const transmission = definition.getTransmission();

    let edf: PhongEmittanceDistributionFunction | null = null;
    if (emission !== null) {
      edf = new PhongEmittanceDistributionFunction(emission.getDiffuse(), emission.getSpecular(), emission.getExponent());
    }

    let brdf: PhongBidirectionalReflectanceDistributionFunction | null = null;
    if (reflection !== null) {
      brdf = new PhongBidirectionalReflectanceDistributionFunction(reflection.getDiffuse(), reflection.getSpecular(), reflection.getExponent());
    }

    let btdf: PhongBidirectionalTransmittanceDistributionFunction | null = null;
    if (transmission !== null) {
      btdf = new PhongBidirectionalTransmittanceDistributionFunction(
        transmission.getDiffuse(),
        transmission.getSpecular(),
        transmission.getExponent(),
        definition.getRefractionIndexReal(),
        definition.getRefractionIndexImaginary(),
      );
    }

    const bsdf = new PhongBidirectionalScatteringDistributionFunction(brdf, btdf, null);
    const material = new Material(
      definition.getName(),
      edf as unknown as PhongEmittanceDistributionFunction,
      bsdf,
      definition.isSided(),
    );
    const materials = this.materials as Material[];
    materials.push(material);
    return materials.length - 1;
  }

  public selectMaterial(materialHandle: number): void {
    this.currentMaterial = materialHandle < 0 ? this.initialMaterial : (this.materials as Material[])[materialHandle]!;
  }

  private installPoint(point: Vector3Dd): Vector3Dd {
    const coord = new Vector3Dd(point.x(), point.y(), point.z());
    (this.currentPointList as Vector3Dd[]).push(coord);
    return coord;
  }

  private installNormal(x: number, y: number, z: number): Vector3Dd {
    const norm = new Vector3Dd(x, y, z);
    (this.currentNormalList as Vector3Dd[]).push(norm);
    return norm;
  }

  private installVertex(point: Vector3Dd, normal: Vector3Dd | null): Vertex {
    const newPatchList: Patch[] = [];
    const vertex = new Vertex(point, normal, null, newPatchList);
    (this.currentVertexList as Vertex[]).push(vertex);
    return vertex;
  }

  public addVertex(point: Vector3Dd, normal: Vector3Dd | null): number {
    const thePoint = this.installPoint(point);
    let theNormal: Vector3Dd | null = null;
    if (normal !== null) {
      theNormal = this.installNormal(normal.x(), normal.y(), normal.z());
    }
    this.vertices.push(this.installVertex(thePoint, theNormal));
    return this.vertices.length - 1;
  }

  /**
  Creates the vertex at the same position as the given one, with the reversed
  normal, for the back faces of two-sided surfaces
  */
  public addBackVertex(vertexHandle: number): void {
    const vertex = this.vertices[vertexHandle]!;
    if (vertex.back === null) {
      let normal = vertex.normal;
      if (normal !== null) {
        normal = this.installNormal(-normal.x(), -normal.y(), -normal.z());
      }
      const back = this.installVertex(vertex.point, normal);
      vertex.back = back;
      back.back = vertex;
    }
  }

  private backVertexOf(vertexHandle: number): Vertex | null {
    return this.vertices[vertexHandle]!.back;
  }

  private newFace(v1: Vertex | null, v2: Vertex | null, v3: Vertex | null, v4: Vertex | null, reversed: boolean): Patch | null {
    if (v1 === null || v2 === null || v3 === null) {
      return null;
    }

    const numberOfVertices = v4 !== null ? 4 : 3;
    let theFace: Patch;
    if (reversed) {
      theFace = new Patch(numberOfVertices, v3, v2, v1, v4, this.epsilon);
    }
    else {
      theFace = new Patch(numberOfVertices, v1, v2, v3, v4, this.epsilon);
    }

    (this.currentFaceList as Patch[]).push(theFace);

    return theFace;
  }

  public addFace(numberOfVertices: number, vertexHandles: number[], reversed: boolean, withBackFace: boolean): void {
    const v4 = numberOfVertices === 4 ? this.vertices[vertexHandles[3]!]! : null;
    const face = this.newFace(
      this.vertices[vertexHandles[0]!]!,
      this.vertices[vertexHandles[1]!]!,
      this.vertices[vertexHandles[2]!]!,
      v4,
      reversed,
    );

    if (withBackFace && face !== null) {
      let twin: Patch | null;
      if (numberOfVertices === 4) {
        twin = this.newFace(
          this.backVertexOf(vertexHandles[3]!),
          this.backVertexOf(vertexHandles[2]!),
          this.backVertexOf(vertexHandles[1]!),
          this.backVertexOf(vertexHandles[0]!),
          reversed,
        );
      }
      else {
        twin = this.newFace(
          this.backVertexOf(vertexHandles[2]!),
          this.backVertexOf(vertexHandles[1]!),
          this.backVertexOf(vertexHandles[0]!),
          null,
          reversed,
        );
      }
      face.twin = twin;
      if (twin !== null) {
        twin.twin = face;
      }
    }
  }

  public beginSurface(): void {
    // The lists created here go to the MeshSurface of the surface
    this.currentPointList = [];
    this.currentNormalList = [];
    this.currentVertexList = [];
    this.currentFaceList = [];
  }

  private disposeCurrentSurfaceLists(): void {
    if (this.currentPointList !== null) {
      this.currentPointList.length = 0;
      this.currentPointList = null;
    }
    if (this.currentNormalList !== null) {
      this.currentNormalList.length = 0;
      this.currentNormalList = null;
    }
    if (this.currentVertexList !== null) {
      this.currentVertexList.length = 0;
      this.currentVertexList = null;
    }
    if (this.currentFaceList !== null) {
      this.currentFaceList.length = 0;
      this.currentFaceList = null;
    }
  }

  public endSurface(objectName: string): boolean {
    if (this.currentGeometryList === null) {
      this.currentGeometryList = [];
    }

    if (this.currentFaceList === null || this.currentFaceList.length === 0) {
      this.disposeCurrentSurfaceLists();
      return false;
    }

    // The mesh gets the object name (null when there is none)
    const newGeometry = new MeshSurface(
      (objectName.length > 0 ? objectName : null) as unknown as string,
      this.currentMaterial,
      this.currentPointList,
      this.currentNormalList,
      null, // texture coordinate list
      this.currentVertexList,
      this.currentFaceList,
      MaterialColorFlags.NO_COLORS, this.epsilon
    );
    MeshSurfaceVisitor.initializeFacesDefaults(newGeometry);
    this.currentGeometryList.push(newGeometry);
    this.allGeometries.push(newGeometry);
    this.currentPointList = null;
    this.currentNormalList = null;
    this.currentVertexList = null;
    this.currentFaceList = null;
    return true;
  }

  public beginObject(): boolean {
    if (this.geometryStackHeadIndex >= MgfRpkSceneBuilder.MAXIMUM_GEOMETRY_STACK_DEPTH) {
      return false;
    }
    this.geometryStack[this.geometryStackHeadIndex] = this.currentGeometryList;
    this.geometryStackHeadIndex++;
    this.currentGeometryList = null;
    return true;
  }

  public endObject(): number {
    let newGeometry: Geometry | null = null;
    if (this.currentGeometryList !== null && this.currentGeometryList.length > 0) {
      newGeometry = new Compound(this.currentGeometryList, this.epsilon);
    }

    if (this.geometryStackHeadIndex <= 0) {
      this.currentGeometryList = null;
      return MgfSceneBuilder.OBJECT_STACK_UNDERFLOW;
    }
    this.geometryStackHeadIndex--;
    this.currentGeometryList = this.geometryStack[this.geometryStackHeadIndex] ?? null;

    if (newGeometry !== null && this.currentGeometryList !== null) {
      this.currentGeometryList.push(newGeometry);
      this.geometries = this.currentGeometryList;
      this.allGeometries.push(newGeometry);
      return MgfSceneBuilder.OBJECT_CLOSED_WITH_GEOMETRY;
    }
    return MgfSceneBuilder.OBJECT_CLOSED_EMPTY;
  }

  public endScene(): void {
    this.geometries = this.currentGeometryList;
  }

  /**
  Top-level geometries of the scene, null before endScene
  */
  public getGeometries(): Geometry[] | null {
    return this.geometries;
  }

  /**
  Drops the mesh surfaces without vertices from the list and frees them
  */
  public removeEmptyMeshSurfaces(geometryList: Geometry[] | null): void {
    if (geometryList === null) {
      return;
    }

    for (let i = 0; i < geometryList.length; i++) {
      const geometry = geometryList[i]!;
      if (geometry.className === GeometryClassId.SURFACE_MESH) {
        const mesh = geometry as MeshSurface;
        if (mesh.vertices !== null && mesh.vertices.length === 0) {
          for (let j = 0; j < this.allGeometries.length; j++) {
            const deletionCandidate = this.allGeometries[j];
            if (deletionCandidate === geometry) {
              this.allGeometries.splice(j, 1);
              break;
            }
          }
          Geometry.destroy(geometry);
          geometryList.splice(i, 1);
          i--;
        }
      }
    }
  }

  /**
  Prints the geometry counts and frees every geometry and material
  */
  public freeModel(): void {
    if (this.currentGeometryList !== null) {
      let surfaces = 0;
      let patchSets = 0;
      let compounds = 0;
      let compoundChildren = 0;
      const innerCompoundChildren = 0;
      let unknowns = 0;
      for (let i = 0; i < this.currentGeometryList.length; i++) {
        const geometry = this.currentGeometryList[i]!;
        if (geometry.className === GeometryClassId.SURFACE_MESH) {
          surfaces++;
        }
        else if (geometry.className === GeometryClassId.PATCH_SET) {
          patchSets++;
        }
        else if (geometry.className === GeometryClassId.COMPOUND) {
          const compound = geometry as Compound;
          if (compound.children !== null) {
            compoundChildren += compound.children.length;
          }
          compounds++;
        }
        else {
          unknowns++;
        }
      }
      process.stdout.write(`  - MeshSurfaces: ${surfaces}\n`);
      process.stdout.write(`  - Patch sets: ${patchSets}\n`);
      process.stdout.write(`  - Compounds: ${compounds}\n`);
      process.stdout.write(`    . Children: ${compoundChildren}\n`);
      process.stdout.write(`    . Inner children: ${innerCompoundChildren}\n`);
      process.stdout.write(`  - Unknowns: ${unknowns}\n`);
    }

    this.allGeometries.length = 0;

    if (this.currentGeometryList !== null) {
      this.currentGeometryList.length = 0;
      this.currentGeometryList = null;
      this.geometries = null;
    }

    if (this.materials !== null) {
      this.materials.length = 0;
      this.materials = null;
    }
    this.currentMaterial = this.initialMaterial;
  }
}

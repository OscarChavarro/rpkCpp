import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { Patch } from "../../environment/geometry/elements/Patch";
import { RpkVertex } from "../../environment/geometry/elements/RpkVertex";
import { MgfMaterialConverter } from "@vitral/base/vsdk/toolkit/io/geometry/mgf/MgfMaterialConverter";
import type { MgfMaterialDefinition } from "@vitral/base/vsdk/toolkit/io/geometry/mgf/MgfMaterialDefinition";
import { MgfSceneBuilder } from "@vitral/base/vsdk/toolkit/io/geometry/mgf/MgfSceneBuilder";
import type { MgfWarningReporter } from "@vitral/base/vsdk/toolkit/io/geometry/mgf/MgfWarningReporter";
import { PhongMaterial } from "@vitral/base/vsdk/toolkit/environment/material/PhongMaterial";
import { MaterialColorFlags } from "../../environment/geometry/patchHierarchy/MaterialColorFlags";
import { MeshSurfaceInitializer } from "./MeshSurfaceInitializer";
import { Compound } from "../../environment/geometry/patchHierarchy/Compound";
import { RpkGeometry } from "../../environment/geometry/patchHierarchy/RpkGeometry";
import { GeometryClassId } from "../../environment/geometry/patchHierarchy/GeometryClassId";
import { MeshSurface } from "../../environment/geometry/patchHierarchy/MeshSurface";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";

/**
Builds RenderPark's scene model from the MGF reader: RpkVertex, Patch and its
back face twin, MeshSurface per surface and Compound per object. It owns
every geometry and material it creates. Materials are converted by its
MgfMaterialConverter, whose color space and monochrome option the application
sets before reading.
*/
export class MgfRpkSceneBuilder implements MgfSceneBuilder {
  public static readonly MAXIMUM_GEOMETRY_STACK_DEPTH = 100;

  private readonly epsilon: number;
  private readonly materialConverter: MgfMaterialConverter;

  // Materials defined, in definition order (handles), and the selected one:
  // null (no material) for the faces read before any material is selected
  private materials: PhongMaterial[] | null;
  private currentMaterial: PhongMaterial | null;

  // Vertex handles: every front vertex created, in creation order
  private readonly vertices: RpkVertex[];

  // Lists of the open surface: they go to its MeshSurface
  private currentPointList: Vector3Dd[] | null;
  private currentNormalList: Vector3Dd[] | null;
  private currentVertexList: RpkVertex[] | null;
  private currentFaceList: Patch[] | null;

  // Geometry lists of the open objects
  private geometryStackHeadIndex: number;
  private readonly geometryStack: Array<RpkGeometry[] | null>;
  private currentGeometryList: RpkGeometry[] | null;

  // Every geometry created, for deletion
  private allGeometries: RpkGeometry[];

  // Scene output
  private geometries: RpkGeometry[] | null;

  public constructor(epsilon: number) {
    this.epsilon = epsilon;
    this.materialConverter = new MgfMaterialConverter();
    this.materials = null;
    this.currentMaterial = null;
    this.vertices = [];
    this.currentPointList = null;
    this.currentNormalList = null;
    this.currentVertexList = null;
    this.currentFaceList = null;
    this.geometryStackHeadIndex = 0;
    this.geometryStack = new Array<RpkGeometry[] | null>(MgfRpkSceneBuilder.MAXIMUM_GEOMETRY_STACK_DEPTH).fill(null);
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

  public getMaterialConverter(): MgfMaterialConverter {
    return this.materialConverter;
  }

  public defineMaterial(definition: MgfMaterialDefinition, warnings: MgfWarningReporter): number {
    const material = this.materialConverter.convert(definition, warnings);
    const emission = material.getEmission();
    if (emission !== null && !emission.getNonDiffuse().isBlack()) {
      Logger.reportMessage("MgfRpkSceneBuilder", Logger.WARNING, "defineMaterial", "Non-diffuse light sources not yet implemented");
    }
    const materials = this.materials as PhongMaterial[];
    materials.push(material);
    return materials.length - 1;
  }

  public selectMaterial(materialHandle: number): void {
    this.currentMaterial = materialHandle < 0 ? null : (this.materials as PhongMaterial[])[materialHandle]!;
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

  private installVertex(point: Vector3Dd, normal: Vector3Dd | null): RpkVertex {
    const newPatchList: Patch[] = [];
    const vertex = new RpkVertex(point, normal, newPatchList);
    (this.currentVertexList as RpkVertex[]).push(vertex);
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

  private backVertexOf(vertexHandle: number): RpkVertex | null {
    return this.vertices[vertexHandle]!.back;
  }

  private newFace(v1: RpkVertex | null, v2: RpkVertex | null, v3: RpkVertex | null, v4: RpkVertex | null, reversed: boolean): Patch | null {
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
      this.currentVertexList,
      this.currentFaceList,
      MaterialColorFlags.NO_COLORS, this.epsilon
    );
    MeshSurfaceInitializer.initializeFacesDefaults(newGeometry);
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
    let newGeometry: RpkGeometry | null = null;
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
  public getGeometries(): RpkGeometry[] | null {
    return this.geometries;
  }

  /**
  Drops the mesh surfaces without vertices from the list and frees them
  */
  public removeEmptyMeshSurfaces(geometryList: RpkGeometry[] | null): void {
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
          RpkGeometry.destroy(geometry);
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
      process.stdout.write(`Freeing ${this.currentGeometryList.length} geometries\n`);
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
    this.currentMaterial = null;
  }
}

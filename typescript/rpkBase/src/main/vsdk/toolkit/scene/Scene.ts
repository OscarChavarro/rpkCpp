import { Compound } from "../environment/geometry/patchHierarchy/Compound";
import { RpkGeometry } from "../environment/geometry/patchHierarchy/RpkGeometry";
import { GeometryClassId } from "../environment/geometry/patchHierarchy/GeometryClassId";
import { MeshSurface } from "../environment/geometry/patchHierarchy/MeshSurface";
import { Patch } from "../environment/geometry/elements/Patch";
import { PatchSet } from "../environment/geometry/patchHierarchy/PatchSet";
import { String as JavaString } from "@vitral/base/java/lang/String";
import type { ArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/ArrayAllocator";
import { HeapArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/HeapArrayAllocator";
import type { GridSpatialIndex } from "@vitral/base/vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { RpkBackground } from "./RpkBackground";
import { Camera } from "@vitral/base/vsdk/toolkit/environment/camera/Camera";
import { AxisAlignedBoundingBox } from "@vitral/base/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { DirectPotentialTable } from "./DirectPotentialTable";
import { FaceBoundsTable } from "./FaceBoundsTable";
import { FaceColorTable } from "../environment/geometry/elements/FaceColorTable";
import { FaceVisibilityTable } from "./FaceVisibilityTable";
import { RadianceElementTable } from "./RadianceElementTable";
import { SceneAccelerationMethod } from "./SceneAccelerationMethod";
import { SceneQuery, type SceneQueryArrays, SceneQueryWorkspace } from "./SceneQuery";
import { SceneRadiometry } from "./SceneRadiometry";

export class Scene {
  private static readonly compoundType = "Compound";
  private static readonly meshSurfaceType = "MeshSurface";
  private static readonly patchSetType = "PatchSet";
  private static readonly unknownType = "<unknown>";

  // Face table: every patch of the scene, in depth-first order of
  // clusteredRootGeometry, indexed by Patch.getFaceIndex(); patches not
  // owned. Each geometry and cluster covers a contiguous range.
  private faceTable: Patch[];
  private numberOfFaces: number;
  private faceBounds: FaceBoundsTable | null; // Bounds of the faceTable entries
  private directPotentials: DirectPotentialTable | null; // Direct potential of the faceTable entries
  private faceVisibility: FaceVisibilityTable | null; // Direct visibility of the faceTable entries
  private faceColors: FaceColorTable | null; // Display color of the faceTable entries
  private radianceElements: RadianceElementTable | null; // Top-level radiance element of the faceTable entries
  private accelerationMethod: SceneAccelerationMethod; // Index of sceneQuery; WALD2007 unless an option says otherwise
  private sceneQuery: SceneQuery | null; // Built by buildSceneQuery
  private sceneQueryWorkspace: SceneQueryWorkspace | null; // Query scratch of the single-threaded callers
  private radiometry: SceneRadiometry; // Radiometric summary of patchList; set while the scene is being built
  private queryArrayAllocator: ArrayAllocator; // Of the arrays of a WALD2007 index; the heap unless workers attach it
  private acceptedCameraVersion: number; // Camera modification version of the last acceptCameraChange; -1 before it

  public background: RpkBackground | null;
  public camera: Camera | null;
  public geometryList: RpkGeometry[] | null;
  public clusteredGeometryList: RpkGeometry[] | null;
  public clusteredRootGeometry: RpkGeometry | null;
  public patchList: Patch[] | null;
  public lightSourcePatchList: Patch[] | null;

  public constructor() {
    this.faceTable = [];
    this.numberOfFaces = 0;
    this.faceBounds = null;
    this.directPotentials = null;
    this.faceVisibility = null;
    this.faceColors = null;
    this.radianceElements = null;
    this.accelerationMethod = SceneAccelerationMethod.WALD2007_ACCELERATION;
    this.sceneQuery = null;
    this.sceneQueryWorkspace = null;
    this.radiometry = new SceneRadiometry();
    this.queryArrayAllocator = HeapArrayAllocator.getInstance();
    this.acceptedCameraVersion = -1;
    this.background = null;
    this.camera = new Camera();
    this.geometryList = null;
    this.clusteredGeometryList = [];
    this.clusteredRootGeometry = null;
    this.patchList = null;
    this.lightSourcePatchList = null;
  }

  /**
  Whether the camera changed since the last acceptCameraChange, which the
  view-dependent computations (direct importance) call when they have
  used the current view; true before the first call
  */
  public isCameraChanged(): boolean {
    return this.camera!.getModificationVersion() !== this.acceptedCameraVersion;
  }

  public acceptCameraChange(): void {
    this.acceptedCameraVersion = this.camera!.getModificationVersion();
  }

  /**
  Sets the near and far clipping distances of the camera from the bounds of
  the geometries projected onto its viewing direction, with 2% extra
  distance on both sides and fallbacks when the range is not in front of
  the eye; 0.1 and 10 when there is no geometry. Every software and
  hardware renderer needs these before rendering, including the ID renders
  of the importance computations, which run before any image is drawn.
  */
  public static fitCameraClippingPlanes(camera: Camera, geometries: RpkGeometry[] | null, epsilon: number): void {
    if (geometries === null || geometries.length === 0) {
      camera.setNearPlaneDistance(0.1);
      camera.setFarPlaneDistance(10.0);
      camera.updateVectors();
      return;
    }

    const bounds = RpkGeometry.listBounds(geometries, AxisAlignedBoundingBox.empty());
    const corners = new Array<Vector3Dd>(8);
    bounds.corners(corners);

    const eye = camera.getPosition();
    const front = camera.getFront();
    let far = -Number.MAX_VALUE;
    let near = Number.MAX_VALUE;
    for (let i = 0; i < 8; i++) {
      const z = corners[i]!.subtract(eye).dotProduct(front);
      if (z > far) {
        far = z;
      }
      if (z < near) {
        near = z;
      }
    }

    // Take 2% extra distance for near as well as far clipping plane
    far += 0.02 * far;
    near -= 0.02 * near;
    const viewDistance = camera.getFocusedPosition().subtract(eye).length();
    if (far < epsilon) {
      far = viewDistance;
    }
    if (near < epsilon) {
      near = viewDistance / 100.0;
    }
    camera.setNearPlaneDistance(near);
    camera.setFarPlaneDistance(far);
    camera.updateVectors();
  }

  /**
  Deletes the top-level radiance elements still bound to faces and the table.
  Radiance methods unbind (and destroy) their elements when they are replaced;
  the elements of the method in use at teardown are released here, as the
  faces' destructors did when they held them
  */
  private deleteRadianceElements(): void {
    if (this.radianceElements !== null) {
      for (let i = 0; i < this.radianceElements.getNumberOfFaces(); i++) {
        this.radianceElements.set(i, null);
      }
    }
    this.radianceElements = null;
  }

  public destroy(): void {
    this.faceBounds = null;
    this.directPotentials = null;
    this.faceVisibility = null;
    this.faceColors = null;
    this.deleteRadianceElements();
    this.faceTable = [];
    this.numberOfFaces = 0;
    if (this.lightSourcePatchList !== null) {
      this.lightSourcePatchList = null;
    }
    if (this.clusteredGeometryList !== null) {
      this.clusteredGeometryList = null;
    }
    if (this.clusteredRootGeometry !== null) {
      this.clusteredRootGeometry = null;
    }
    if (this.patchList !== null) {
      this.patchList = null;
    }
    this.sceneQueryWorkspace = null;
    if (this.sceneQuery !== null) {
      this.sceneQuery.destroy();
      this.sceneQuery = null;
    }
    if (this.background !== null) {
      this.background = null;
    }
    if (this.camera !== null) {
      this.camera = null;
    }
  }

  private static printGeometryType(id: number): string {
    let response = Scene.unknownType;
    if (id === GeometryClassId.SURFACE_MESH) {
      response = Scene.meshSurfaceType;
    }
    else if (id === GeometryClassId.COMPOUND) {
      response = Scene.compoundType;
    }
    else if (id === GeometryClassId.PATCH_SET) {
      response = Scene.patchSetType;
    }
    return response;
  }

  private static printPatchSet(patchSet: PatchSet): void {
    if (patchSet.getPatchList() !== null) {
      process.stdout.write(`  - Patches: ${patchSet.getPatchList()!.length}\n`);
    }
    else {
      process.stdout.write("  - Patches: null list!\n");
    }
  }

  private static printCompound(compound: Compound): void {
    if (compound.children !== null) {
      process.stdout.write(`    . Outer children: ${compound.children.length}\n`);
      for (let i = 0; i < compound.children.length; i++) {
        const child = compound.children[i]!;
        process.stdout.write(`    . Child [${i}] / [${Scene.printGeometryType(child.className)}]\n`);
        if (child.className === GeometryClassId.SURFACE_MESH) {
          Scene.printSurfaceMesh(child as MeshSurface, 6);
        }
      }
    }
  }

  private static printSurfaceMesh(mesh: MeshSurface, level: number): void {
    let spaces = "";
    for (let i = 0; i < level; i++) {
      spaces += " ";
    }

    process.stdout.write(`${spaces}  - Object name: ${mesh.objectName}\n`);
    process.stdout.write(`${spaces}  - Type: SurfaceMesh\n`);
    process.stdout.write(`${spaces}    . Id: ${mesh.id}\n`);
    process.stdout.write(`${spaces}    . Inner id: ${mesh.meshId}\n`);
    process.stdout.write(
      `${spaces}    . Vertices: ${mesh.vertices === null ? 0 : mesh.vertices.length}, positions: ${mesh.positions === null ? 0 : mesh.positions.length}, normals: ${mesh.normals === null ? 0 : mesh.normals.length}, faces: ${mesh.faces === null ? 0 : mesh.faces.length}\n`
    );
  }

  private printGeometries(): void {
    process.stdout.write("= geometryList ================================================================\n");
    process.stdout.write(`Geometries on list: ${this.geometryList!.length}\n`);
    for (let i = 0; i < this.geometryList!.length; i++) {
      const geometry = this.geometryList![i]!;
      process.stdout.write(
        `  - Index: [${i + 1} of ${this.geometryList!.length}] / [${Scene.printGeometryType(geometry.className)}]\n`
      );
      process.stdout.write(`    . Id: ${geometry.id}\n`);
      process.stdout.write(`    . ${geometry.isDuplicate ? "Duplicate" : "Original"}\n`);

      if (geometry.className === GeometryClassId.SURFACE_MESH) {
        Scene.printSurfaceMesh(geometry as MeshSurface, 0);
      }
      else if (geometry.className === GeometryClassId.COMPOUND) {
        Scene.printCompound(geometry as Compound);
      }
      else if (geometry.className === GeometryClassId.PATCH_SET) {
        Scene.printPatchSet(geometry as PatchSet);
      }
    }
  }

  private printClusteredGeometries(): void {
    process.stdout.write("= clusteredGeometryList ================================================================\n");
    process.stdout.write(`Geometry clusters on list: ${this.clusteredGeometryList!.length}\n`);
    for (let i = 0; i < this.clusteredGeometryList!.length; i++) {
      const geometry = this.clusteredGeometryList![i]!;
      process.stdout.write(
        `  - Index: [${i + 1} of ${this.clusteredGeometryList!.length}] / [${Scene.printGeometryType(geometry.className)}]\n`
      );
      process.stdout.write(`    . Id: ${geometry.id}\n`);
      process.stdout.write(`    . ${geometry.isDuplicate ? "Duplicate" : "Original"}\n`);

      if (geometry.className === GeometryClassId.SURFACE_MESH) {
        Scene.printSurfaceMesh(geometry as MeshSurface, 0);
      }
      else if (geometry.className === GeometryClassId.COMPOUND) {
        Scene.printCompound(geometry as Compound);
      }
      else if (geometry.className === GeometryClassId.PATCH_SET) {
        Scene.printPatchSet(geometry as PatchSet);
      }
    }
  }

  private printPatches(): void {
    process.stdout.write("= patchList ================================================================\n");
    if (this.patchList === null) {
      process.stdout.write("Patches on top level scene list: NULL\n");
      return;
    }
    process.stdout.write(`Patches on top level scene list: ${this.patchList.length}\n`);
    for (let i = 0; i < this.patchList.length; i++) {
      const patch = this.patchList[i]!;
      process.stdout.write(`  - patch[${i}]: vertices: ${patch.numberOfVertices}, area: ${patch.getArea().toFixed(3)}\n`);
    }
  }

  private static printClusterHierarchy(node: RpkGeometry, level: number, elementCount: number[]): void {
    if (level === 0) {
      process.stdout.write("= clusteredRootGeometry ================================================================\n");
    }

    switch (level) {
      case 0:
        break;
      case 1:
        process.stdout.write("* ");
        break;
      case 2:
        process.stdout.write("  - ");
        break;
      case 3:
        process.stdout.write("    . ");
        break;
      default:
        process.stdout.write("   ");
        for (let j = 0; j < level; j++) {
          process.stdout.write(" ");
        }
        process.stdout.write(`[${level}] `);
        break;
    }

    if (node.className === GeometryClassId.SURFACE_MESH) {
      process.stdout.write(`Mesh (${elementCount[0]!})\n`);
      elementCount[0]!++;
    }
    else if (node.className === GeometryClassId.COMPOUND) {
      const compound = node as Compound;
      process.stdout.write(`Compound ${compound.id} (${elementCount[0]!})\n`);
      elementCount[0]!++;

      for (let i = 0; compound.children !== null && i < compound.children.length; i++) {
        Scene.printClusterHierarchy(compound.children[i]!, level + 1, elementCount);
      }
    }
    else if (node.className === GeometryClassId.PATCH_SET) {
      const patchSet = node as PatchSet;
      if (patchSet.getPatchList() === null) {
        process.stdout.write(`empty PatchSet (${elementCount[0]!})\n`);
      }
      else {
        process.stdout.write(`PatchSet ${patchSet.id} with ${patchSet.getPatchList()!.length} patches (${elementCount[0]!})\n`);
      }
      elementCount[0]!++;
    }
  }

  private printSceneQuery(): void {
    process.stdout.write(`= scene query (${SceneQuery.methodName(this.accelerationMethod)}) ===========================================================\n`);
    if (this.sceneQuery !== null && this.accelerationMethod === SceneAccelerationMethod.VOXEL_ACCELERATION) {
      const grid = this.sceneQuery.getPreparedScene().getIndex() as GridSpatialIndex;
      process.stdout.write(`${grid.getNumberOfItems()} items in ${grid.getNumberOfGrids()} grids, ${grid.getResolution(0)} cells per axis in the top grid\n`);
    }
  }

  /** The index buildSceneQuery uses; set while the scene is being built */
  public setAccelerationMethod(method: SceneAccelerationMethod): void {
    this.accelerationMethod = method;
  }

  public getAccelerationMethod(): SceneAccelerationMethod {
    return this.accelerationMethod;
  }

  /**
  Builds the scene query over the face table with the acceleration method,
  and the scene's workspace for it. Called once, after buildFaceTable.
  */
  public buildSceneQuery(): void {
    if (this.sceneQuery !== null) {
      this.sceneQuery.destroy();
    }
    this.sceneQuery = new SceneQuery(this, this.accelerationMethod, this.queryArrayAllocator);
    this.sceneQueryWorkspace = new SceneQueryWorkspace(this.sceneQuery);
  }

  /**
  The allocator of the arrays of the query buildSceneQuery builds (WALD2007):
  a SharedArrayAllocator when worker threads will attach it (see
  SceneQuery.attach); the arrays hold the same values, so the queries are
  the same
  */
  public setQueryArrayAllocator(allocator: ArrayAllocator): void {
    this.queryArrayAllocator = allocator;
  }

  /**
  A worker thread: the scene query over the tables of the main thread's scene
  query (its describe arrays), instead of buildSceneQuery. Called once,
  after buildFaceTable.
  */
  public attachSceneQuery(arrays: SceneQueryArrays): void {
    if (this.sceneQuery !== null) {
      this.sceneQuery.destroy();
    }
    this.accelerationMethod = SceneAccelerationMethod.WALD2007_ACCELERATION;
    this.sceneQuery = SceneQuery.attach(this, arrays);
    this.sceneQueryWorkspace = new SceneQueryWorkspace(this.sceneQuery);
  }

  public getSceneQuery(): SceneQuery | null {
    return this.sceneQuery;
  }

  public getSceneQueryWorkspace(): SceneQueryWorkspace | null {
    return this.sceneQueryWorkspace;
  }

  public getNumberOfFaces(): number {
    return this.numberOfFaces;
  }

  public getFace(faceIndex: number): Patch {
    return this.faceTable[faceIndex]!;
  }

  public getFaceBounds(): FaceBoundsTable | null {
    return this.faceBounds;
  }

  // Per-face solver data: written by Potential.updateDirectPotential, read
  // by the importance-driven solvers
  public getDirectPotentials(): DirectPotentialTable | null {
    return this.directPotentials;
  }

  // Written by Potential.updateDirectVisibility, read by the importance-driven
  // stochastic radiosity
  public getFaceVisibility(): FaceVisibilityTable | null {
    return this.faceVisibility;
  }

  // Written by the radiance methods after each step, read by the displays
  public getFaceColors(): FaceColorTable | null {
    return this.faceColors;
  }

  // Filled by Radiance.setRadianceMethod, read by the radiance methods
  public getRadianceElements(): RadianceElementTable | null {
    return this.radianceElements;
  }

  /** The radiometric summary of the patches; all zero until the scene builder sets it */
  public getRadiometry(): SceneRadiometry {
    return this.radiometry;
  }

  public setRadiometry(inRadiometry: SceneRadiometry): void {
    this.radiometry = inRadiometry;
  }

  private static collectFaces(geometry: RpkGeometry | null, table: Patch[], capacity: number, count: number[], conflicts: number[]): void {
    if (geometry === null) {
      return;
    }
    // Faces are numbered depth-first, so the faces below this geometry are
    // exactly the interval [first, count - 1] once its subtree is visited
    const first = count[0]!;
    if (geometry.className === GeometryClassId.COMPOUND) {
      const children = (geometry as Compound).children;
      if (children !== null) {
        for (let i = 0; i < children.length; i++) {
          Scene.collectFaces(children[i]!, table, capacity, count, conflicts);
        }
      }
      geometry.setFaceIndexRange(first, count[0]! - 1);
      return;
    }
    const patches = RpkGeometry.patchListReference(geometry);
    for (let i = 0; patches !== null && i < patches.length; i++) {
      const patch = patches[i]!;
      if (patch.getFaceIndex() >= 0 || count[0]! >= capacity) {
        conflicts[0]!++;
        continue;
      }
      patch.setFaceIndex(count[0]!);
      table[count[0]!] = patch;
      count[0]!++;
    }
    geometry.setFaceIndexRange(first, count[0]! - 1);
  }

  /**
  Assigns the dense face indices and builds the face table and the face
  bounds. Called once, after the cluster hierarchy exists and before the
  scene query. A patch reachable from two geometries, or a patch of
  patchList that clusteredRootGeometry does not reach, is a fatal error.
  */
  public buildFaceTable(): void {
    this.faceBounds = null;
    this.directPotentials = null;
    this.faceVisibility = null;
    this.faceColors = null;
    this.deleteRadianceElements();
    this.faceTable = [];
    this.numberOfFaces = 0;
    const capacity = this.patchList !== null ? this.patchList.length : 0;
    for (let i = 0; i < capacity; i++) {
      this.patchList![i]!.setFaceIndex(-1);
    }
    const count = [0];
    const conflicts = [0];
    Scene.collectFaces(this.clusteredRootGeometry, this.faceTable, capacity, count, conflicts);
    this.numberOfFaces = count[0]!;

    let unreached = 0;
    for (let i = 0; i < capacity; i++) {
      if (this.patchList![i]!.getFaceIndex() < 0) {
        unreached++;
      }
    }
    if (conflicts[0] !== 0 || unreached !== 0 || this.numberOfFaces !== capacity) {
      VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "buildFaceTable", JavaString.format(
        "Face table: %d patches, %d indexed, %d reached twice, %d unreachable from the cluster hierarchy", capacity, this.numberOfFaces, conflicts[0]!, unreached).toString());
    }
    this.faceBounds = new FaceBoundsTable(this.faceTable, this.numberOfFaces);
    this.directPotentials = new DirectPotentialTable(this.numberOfFaces);
    this.faceVisibility = new FaceVisibilityTable(this.numberOfFaces);
    this.faceColors = new FaceColorTable(this.numberOfFaces);
    this.radianceElements = new RadianceElementTable(this.numberOfFaces);
  }

  public print(): void {
    this.printGeometries();
    this.printClusteredGeometries();
    this.printPatches();
    const elementCount = [0];
    Scene.printClusterHierarchy(this.clusteredRootGeometry as RpkGeometry, 0, elementCount);
    this.printSceneQuery();
    process.stdout.write(`*** Total number of geometry elements on cluster hierarchy: ${elementCount[0]!}\n`);
  }
}

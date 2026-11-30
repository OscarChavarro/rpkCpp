import { AxisAlignedBoundingBox } from "vitral/dist/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox";
import type { WorkerTransferValue } from "vitral/dist/java/concurrent/WorkerProtocol";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { Logger as VsdkLogger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import type { ArrayAllocator } from "vitral/dist/vsdk/toolkit/common/memoryManagement/ArrayAllocator";
import type { BinnedSahSpatialIndexArrays } from "vitral/dist/vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex";
import { ColorRgbMutable } from "../common/color/ColorRgbMutable";
import { Patch } from "../environment/geometry/elements/Patch";
import { PatchSet } from "../skin/PatchSet";
import { Vertex } from "../environment/geometry/elements/Vertex";
import { Material } from "../material/Material";
import { PhongBidirectionalReflectanceDistributionFunction } from "../material/PhongBidirectionalReflectanceDistributionFunction";
import { PhongBidirectionalScatteringDistributionFunction } from "../material/PhongBidirectionalScatteringDistributionFunction";
import { PhongBidirectionalTransmittanceDistributionFunction } from "../material/PhongBidirectionalTransmittanceDistributionFunction";
import { PhongEmittanceDistributionFunction } from "../material/PhongEmittanceDistributionFunction";
import { Texture } from "../material/Texture";
import { Compound } from "../skin/Compound";
import { Geometry } from "../skin/Geometry";
import { GeometryClassId } from "../skin/GeometryClassId";
import { Scene } from "./Scene";
import { SceneAccelerationMethod } from "./SceneAccelerationMethod";

/**
A material of the shared scene input, by the values its constructors take
(few and small: a clone per worker, as the data-shape table of the plan
says): the emittance (Kd, Ks, Ns), the reflectance (Kd, Ks, Ns) and the
transmittance (Kd, Ks, Ns, nr, ni) as numbers, or null; the texture with its
bytes in shared memory, or null
*/
export interface SharedMaterialData {
  readonly [key: string]: WorkerTransferValue;
  readonly name: string;
  readonly sided: boolean;
  readonly edf: number[] | null;
  readonly hasBsdf: boolean;
  readonly brdf: number[] | null;
  readonly btdf: number[] | null;
  readonly texture: { readonly width: number; readonly height: number; readonly channels: number; readonly data: Uint8Array | null } | null;
}

/**
The scene input as flat arrays (step 10 of
`doc/typeScriptSharedMemoryAllocationPlan.md`): what a parallel Jacobi worker
needs of the scene, in the order of the scene's face table. Plain numbers and
typed arrays only, so that the structured clone of a worker message shares
the arrays when they are over shared memory (a SharedArrayAllocator).
*/
export interface SharedSceneInputData {
  readonly [key: string]: WorkerTransferValue;
  readonly accelerationMethod: number;
  // The main thread's WALD2007 index (SceneQuery.describeIndex), or null for
  // the other methods
  readonly sceneIndex: BinnedSahSpatialIndexArrays | null;
  // Vertices: the distinct Vertex objects of the faces, in their first use
  readonly vertexPoints: Float64Array; // 3 per vertex
  readonly vertexNormals: Float64Array; // 3 per vertex, when the flag says so
  readonly vertexTextureCoordinates: Float64Array; // 3 per vertex, when the flag says so
  readonly vertexFlags: Uint8Array; // VERTEX_HAS_NORMAL, VERTEX_HAS_TEXTURE_COORDINATES
  readonly vertexIds: Int32Array;
  // Faces, by face index (Patch.getFaceIndex())
  readonly faceIds: Int32Array;
  readonly faceVertexCounts: Uint8Array;
  readonly faceVertices: Int32Array; // 4 per face, -1 for none
  readonly faceTwins: Int32Array; // Face index of the twin, or -1
  readonly faceMaterials: Int32Array; // Index in materials, or -1
  readonly materials: SharedMaterialData[];
  // Geometries of the cluster hierarchy, in post-order (children first)
  readonly nodeClasses: Int32Array; // GeometryClassId: COMPOUND or PATCH_SET
  readonly nodeIds: Int32Array;
  readonly nodeFlags: Uint8Array; // NODE_BOUNDED, NODE_SHAFT_CULL_GEOMETRY, NODE_DUPLICATE
  readonly nodeItemCounts: Int32Array;
  readonly nodeBoxes: Float64Array; // 6 per node: minimum x, y, z, maximum x, y, z
  readonly nodeFirstMembers: Int32Array; // Into members
  readonly nodeMemberCounts: Int32Array; // -1 for a null list
  readonly members: Int32Array; // Child nodes of a compound, faces of a patch set
  readonly rootNode: number;
  readonly clusteredNodes: Int32Array; // Scene.clusteredGeometryList
  readonly epsilon: number; // The main thread's tolerance, for the constructors of restore
}

/**
Builds the shared scene input of a scene (main thread, capture) and the scene
of a worker from it (restore). TypeScript adaptation, without C++
counterpart (C++ threads share one heap).

The restored scene holds the cluster hierarchy, the faces, their vertices and
twins, the face table and the face bounds that Scene.buildFaceTable builds
from them, and the scene query: what the
refinement of parallel Jacobi reads (form factors, visibility rays through
the scene query, cluster bounds, Z-visibility rendering of faces) and the
Random Walk final tracing reads (also the materials, the vertex normals and
texture coordinates of the shading frames). The faces
and geometries are made by their constructors from the same values, so their
derived data (planes, areas, tolerances, bounds) are the main thread's, bit for
bit; the boxes of the geometries are then set to the main thread's values,
and the face table is checked against the main thread's. The scene query
attaches the main thread's WALD2007 index (Scene.attachSceneQuery, over the
arrays of SceneQuery.describeIndex, in shared memory when the main thread
built it with a SharedArrayAllocator): the very nodes, so the same traversal
order. With another method (no index arrays), the index is built again by
the same deterministic build over the same face boxes.

Left out, as neither reads them: the scene's geometry list (an empty list:
the parallel refinement only names it), and the vertex colours and radiance
data. Light sources, background and camera are the caller's (see
RandomWalkFinalTracingInput).
*/
export class SharedSceneInput {
  public static readonly VERTEX_HAS_NORMAL = 1;
  public static readonly VERTEX_HAS_TEXTURE_COORDINATES = 2;
  public static readonly NODE_BOUNDED = 1;
  public static readonly NODE_SHAFT_CULL_GEOMETRY = 2;
  public static readonly NODE_DUPLICATE = 4;

  private constructor() {
  }

  /**
  The shared scene input of a scene whose face table and scene query exist
  @param nodeNumbers out: the node number of every geometry of the cluster
  hierarchy (for the caller's references to geometries)
  */
  public static capture(scene: Scene, allocator: ArrayAllocator, nodeNumbers: Map<Geometry, number>, epsilon: number): SharedSceneInputData {
    const numberOfFaces = scene.getNumberOfFaces();

    // Vertices
    const vertexNumbers = new Map<Vertex, number>();
    const vertices: Vertex[] = [];
    for (let f = 0; f < numberOfFaces; f++) {
      const patch = scene.getFace(f);
      for (let k = 0; k < patch.numberOfVertices; k++) {
        const vertex = patch.vertex[k]!;
        if (!vertexNumbers.has(vertex)) {
          vertexNumbers.set(vertex, vertices.length);
          vertices.push(vertex);
        }
      }
    }
    const numberOfVertices = vertices.length;
    const vertexPoints = allocator.allocateFloat64(3 * numberOfVertices);
    const vertexNormals = allocator.allocateFloat64(3 * numberOfVertices);
    const vertexTextureCoordinates = allocator.allocateFloat64(3 * numberOfVertices);
    const vertexFlags = allocator.allocateUint8(numberOfVertices);
    const vertexIds = allocator.allocateInt32(numberOfVertices);
    for (let v = 0; v < numberOfVertices; v++) {
      const vertex = vertices[v]!;
      vertexPoints[3 * v] = vertex.point.x();
      vertexPoints[3 * v + 1] = vertex.point.y();
      vertexPoints[3 * v + 2] = vertex.point.z();
      if (vertex.normal !== null) {
        vertexNormals[3 * v] = vertex.normal.x();
        vertexNormals[3 * v + 1] = vertex.normal.y();
        vertexNormals[3 * v + 2] = vertex.normal.z();
        vertexFlags[v] = SharedSceneInput.VERTEX_HAS_NORMAL;
      }
      if (vertex.textureCoordinates !== null) {
        vertexTextureCoordinates[3 * v] = vertex.textureCoordinates.x();
        vertexTextureCoordinates[3 * v + 1] = vertex.textureCoordinates.y();
        vertexTextureCoordinates[3 * v + 2] = vertex.textureCoordinates.z();
        vertexFlags[v] = vertexFlags[v]! | SharedSceneInput.VERTEX_HAS_TEXTURE_COORDINATES;
      }
      vertexIds[v] = vertex.id;
    }

    // Faces
    const faceIds = allocator.allocateInt32(numberOfFaces);
    const faceVertexCounts = allocator.allocateUint8(numberOfFaces);
    const faceVertices = allocator.allocateInt32(4 * numberOfFaces);
    const faceTwins = allocator.allocateInt32(numberOfFaces);
    const faceMaterials = allocator.allocateInt32(numberOfFaces);
    const materialNumbers = new Map<Material, number>();
    const materials: SharedMaterialData[] = [];
    for (let f = 0; f < numberOfFaces; f++) {
      const patch = scene.getFace(f);
      faceIds[f] = patch.id;
      faceVertexCounts[f] = patch.numberOfVertices;
      for (let k = 0; k < 4; k++) {
        faceVertices[4 * f + k] = k < patch.numberOfVertices ? vertexNumbers.get(patch.vertex[k]!)! : -1;
      }
      faceTwins[f] = patch.twin === null ? -1 : patch.twin.getFaceIndex();
      const material = patch.material;
      if (material === null) {
        faceMaterials[f] = -1;
        continue;
      }
      let number = materialNumbers.get(material);
      if (number === undefined) {
        number = materials.length;
        materialNumbers.set(material, number);
        materials.push(SharedSceneInput.describeMaterial(material, allocator));
      }
      faceMaterials[f] = number;
    }

    // Geometries, in post-order
    const nodes: Geometry[] = [];
    const memberLists: number[][] = [];
    const visit = (geometry: Geometry): number => {
      const memberList: number[] = [];
      if (geometry.className === GeometryClassId.COMPOUND) {
        const children = (geometry as Compound).children;
        for (let i = 0; children !== null && i < children.length; i++) {
          memberList.push(visit(children[i]!));
        }
        if (children === null) {
          memberList.push(-1);
        }
      }
      else if (geometry.className === GeometryClassId.PATCH_SET) {
        const patches = Geometry.patchListReference(geometry);
        for (let i = 0; patches !== null && i < patches.length; i++) {
          memberList.push(patches[i]!.getFaceIndex());
        }
        if (patches === null) {
          memberList.push(-1);
        }
      }
      else {
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "SharedSceneInput::capture",
          "The cluster hierarchy holds only compounds and patch sets");
      }
      if (nodeNumbers.has(geometry)) {
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "SharedSceneInput::capture", "A geometry reached twice in the cluster hierarchy");
      }
      const node = nodes.length;
      nodeNumbers.set(geometry, node);
      nodes.push(geometry);
      memberLists.push(memberList);
      return node;
    };
    const rootNode = scene.clusteredRootGeometry === null ? -1 : visit(scene.clusteredRootGeometry);

    const numberOfNodes = nodes.length;
    let numberOfMembers = 0;
    for (let n = 0; n < numberOfNodes; n++) {
      numberOfMembers += memberLists[n]!.length;
    }
    const nodeClasses = allocator.allocateInt32(numberOfNodes);
    const nodeIds = allocator.allocateInt32(numberOfNodes);
    const nodeFlags = allocator.allocateUint8(numberOfNodes);
    const nodeItemCounts = allocator.allocateInt32(numberOfNodes);
    const nodeBoxes = allocator.allocateFloat64(6 * numberOfNodes);
    const nodeFirstMembers = allocator.allocateInt32(numberOfNodes);
    const nodeMemberCounts = allocator.allocateInt32(numberOfNodes);
    const members = allocator.allocateInt32(numberOfMembers);
    let m = 0;
    for (let n = 0; n < numberOfNodes; n++) {
      const geometry = nodes[n]!;
      nodeClasses[n] = geometry.className;
      nodeIds[n] = geometry.id;
      nodeFlags[n] = (geometry.bounded ? SharedSceneInput.NODE_BOUNDED : 0)
        | (geometry.shaftCullGeometry ? SharedSceneInput.NODE_SHAFT_CULL_GEOMETRY : 0)
        | (geometry.isDuplicate ? SharedSceneInput.NODE_DUPLICATE : 0);
      nodeItemCounts[n] = geometry.itemCount;
      const box = geometry.boundingBox;
      nodeBoxes[6 * n] = box.getMin().x();
      nodeBoxes[6 * n + 1] = box.getMin().y();
      nodeBoxes[6 * n + 2] = box.getMin().z();
      nodeBoxes[6 * n + 3] = box.getMax().x();
      nodeBoxes[6 * n + 4] = box.getMax().y();
      nodeBoxes[6 * n + 5] = box.getMax().z();
      const memberList = memberLists[n]!;
      nodeFirstMembers[n] = m;
      if (memberList.length === 1 && memberList[0] === -1) {
        nodeMemberCounts[n] = -1;
        continue;
      }
      nodeMemberCounts[n] = memberList.length;
      for (let i = 0; i < memberList.length; i++) {
        members[m++] = memberList[i]!;
      }
    }

    const clusteredList = scene.clusteredGeometryList ?? [];
    const clusteredNodes = allocator.allocateInt32(clusteredList.length);
    for (let i = 0; i < clusteredList.length; i++) {
      const node = nodeNumbers.get(clusteredList[i]!);
      if (node === undefined) {
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "SharedSceneInput::capture", "A top-level cluster outside the cluster hierarchy");
      }
      clusteredNodes[i] = node!;
    }

    return {
      accelerationMethod: scene.getAccelerationMethod(),
      sceneIndex: scene.getSceneQuery() === null ? null : scene.getSceneQuery()!.describeIndex(allocator),
      vertexPoints,
      vertexNormals,
      vertexTextureCoordinates,
      vertexFlags,
      vertexIds,
      faceIds,
      faceVertexCounts,
      faceVertices,
      faceTwins,
      faceMaterials,
      materials,
      nodeClasses,
      nodeIds,
      nodeFlags,
      nodeItemCounts,
      nodeBoxes,
      nodeFirstMembers,
      nodeMemberCounts,
      members,
      rootNode,
      clusteredNodes,
      epsilon,
    };
  }

  private static colorValues(color: ColorRgbMutable, values: number[]): void {
    values.push(color.r, color.g, color.b);
  }

  private static describeMaterial(material: Material, allocator: ArrayAllocator): SharedMaterialData {
    const edf = material.getEdf() as PhongEmittanceDistributionFunction | null;
    let edfValues: number[] | null = null;
    if (edf !== null) {
      edfValues = [];
      SharedSceneInput.colorValues(edf.getKd(), edfValues);
      SharedSceneInput.colorValues(edf.getKs(), edfValues);
      edfValues.push(edf.getNs());
    }
    const bsdf = material.getBsdf() as PhongBidirectionalScatteringDistributionFunction | null;
    let brdfValues: number[] | null = null;
    let btdfValues: number[] | null = null;
    let texture: SharedMaterialData["texture"] = null;
    if (bsdf !== null) {
      const brdf = bsdf.getBrdf();
      if (brdf !== null) {
        brdfValues = [];
        SharedSceneInput.colorValues(brdf.getKd(), brdfValues);
        SharedSceneInput.colorValues(brdf.getKs(), brdfValues);
        brdfValues.push(brdf.getNs());
      }
      const btdf = bsdf.getBtdf();
      if (btdf !== null) {
        btdfValues = [];
        SharedSceneInput.colorValues(btdf.getKd(), btdfValues);
        SharedSceneInput.colorValues(btdf.getKs(), btdfValues);
        btdfValues.push(btdf.getNs(), btdf.getRefractionIndex().getNr(), btdf.getRefractionIndex().getNi());
      }
      const source = bsdf.getTexture();
      if (source !== null) {
        const bytes = source.getData();
        let data: Uint8Array | null = null;
        if (bytes !== null) {
          data = allocator.allocateUint8(bytes.length);
          data.set(bytes);
        }
        texture = { width: source.getWidth(), height: source.getHeight(), channels: source.getChannels(), data };
      }
    }
    return {
      name: material.getName(),
      sided: material.isSided(),
      edf: edfValues,
      hasBsdf: bsdf !== null,
      brdf: brdfValues,
      btdf: btdfValues,
      texture,
    };
  }

  /** As the binary model reader makes a material */
  private static restoreMaterial(data: SharedMaterialData): Material {
    const color = (values: number[], first: number): ColorRgbMutable =>
      new ColorRgbMutable(values[first]!, values[first + 1]!, values[first + 2]!);
    let edf: PhongEmittanceDistributionFunction | null = null;
    if (data.edf !== null) {
      edf = new PhongEmittanceDistributionFunction(color(data.edf, 0), color(data.edf, 3), data.edf[6]!);
    }
    let bsdf: PhongBidirectionalScatteringDistributionFunction | null = null;
    if (data.hasBsdf) {
      const brdf = data.brdf === null ? null
        : new PhongBidirectionalReflectanceDistributionFunction(color(data.brdf, 0), color(data.brdf, 3), data.brdf[6]!);
      const btdf = data.btdf === null ? null
        : new PhongBidirectionalTransmittanceDistributionFunction(
          color(data.btdf, 0), color(data.btdf, 3), data.btdf[6]!, data.btdf[7]!, data.btdf[8]!);
      const texture = data.texture === null ? null
        : new Texture(data.texture.width, data.texture.height, data.texture.channels, data.texture.data);
      bsdf = new PhongBidirectionalScatteringDistributionFunction(brdf, btdf, texture);
    }
    return new Material(
      data.name,
      edf as unknown as PhongEmittanceDistributionFunction,
      bsdf as unknown as PhongBidirectionalScatteringDistributionFunction,
      data.sided,
    );
  }

  /**
  The scene of a worker, from the shared scene input
  @param nodes out: the geometry of every node number
  */
  public static restore(data: SharedSceneInputData, nodes: Geometry[]): Scene {
    const epsilon = data.epsilon;
    // Vertices
    const numberOfVertices = data.vertexIds.length;
    const vertices: Vertex[] = [];
    for (let v = 0; v < numberOfVertices; v++) {
      const point = new Vector3Dd(data.vertexPoints[3 * v]!, data.vertexPoints[3 * v + 1]!, data.vertexPoints[3 * v + 2]!);
      const normal = (data.vertexFlags[v]! & SharedSceneInput.VERTEX_HAS_NORMAL) !== 0
        ? new Vector3Dd(data.vertexNormals[3 * v]!, data.vertexNormals[3 * v + 1]!, data.vertexNormals[3 * v + 2]!)
        : null;
      const textureCoordinates = (data.vertexFlags[v]! & SharedSceneInput.VERTEX_HAS_TEXTURE_COORDINATES) !== 0
        ? new Vector3Dd(data.vertexTextureCoordinates[3 * v]!, data.vertexTextureCoordinates[3 * v + 1]!, data.vertexTextureCoordinates[3 * v + 2]!)
        : null;
      const vertex = new Vertex(point, normal, textureCoordinates, []);
      vertex.id = data.vertexIds[v]!;
      vertices.push(vertex);
    }

    // Faces, made by the Patch constructor from the same points
    const numberOfFaces = data.faceIds.length;
    const faces: Patch[] = [];
    const vertexOf = (f: number, k: number): Vertex | null => {
      const v = data.faceVertices[4 * f + k]!;
      return v < 0 ? null : vertices[v]!;
    };
    for (let f = 0; f < numberOfFaces; f++) {
      const patch = new Patch(data.faceVertexCounts[f]!, vertexOf(f, 0), vertexOf(f, 1), vertexOf(f, 2), vertexOf(f, 3), epsilon);
      patch.id = data.faceIds[f]!;
      faces.push(patch);
    }
    const materials: Material[] = [];
    for (let i = 0; i < data.materials.length; i++) {
      materials.push(SharedSceneInput.restoreMaterial(data.materials[i]!));
    }
    for (let f = 0; f < numberOfFaces; f++) {
      const twin = data.faceTwins[f]!;
      faces[f]!.twin = twin < 0 ? null : faces[twin]!;
      const material = data.faceMaterials[f]!;
      faces[f]!.material = material < 0 ? null : materials[material]!;
    }

    // Geometries, children first
    const numberOfNodes = data.nodeIds.length;
    nodes.length = 0;
    for (let n = 0; n < numberOfNodes; n++) {
      const first = data.nodeFirstMembers[n]!;
      const count = data.nodeMemberCounts[n]!;
      let geometry: Geometry;
      if (data.nodeClasses[n] === GeometryClassId.COMPOUND) {
        let children: Geometry[] | null = null;
        if (count >= 0) {
          children = [];
          for (let i = 0; i < count; i++) {
            children.push(nodes[data.members[first + i]!]!);
          }
        }
        geometry = new Compound(children, epsilon);
      }
      else {
        let patches: Patch[] | null = null;
        if (count >= 0) {
          patches = [];
          for (let i = 0; i < count; i++) {
            patches.push(faces[data.members[first + i]!]!);
          }
        }
        geometry = new PatchSet(patches, epsilon);
      }
      const flags = data.nodeFlags[n]!;
      geometry.id = data.nodeIds[n]!;
      geometry.bounded = (flags & SharedSceneInput.NODE_BOUNDED) !== 0;
      geometry.shaftCullGeometry = (flags & SharedSceneInput.NODE_SHAFT_CULL_GEOMETRY) !== 0;
      geometry.isDuplicate = (flags & SharedSceneInput.NODE_DUPLICATE) !== 0;
      geometry.itemCount = data.nodeItemCounts[n]!;
      const b = 6 * n;
      geometry.boundingBox = new AxisAlignedBoundingBox(
        new Vector3Dd(data.nodeBoxes[b]!, data.nodeBoxes[b + 1]!, data.nodeBoxes[b + 2]!),
        new Vector3Dd(data.nodeBoxes[b + 3]!, data.nodeBoxes[b + 4]!, data.nodeBoxes[b + 5]!));
      nodes.push(geometry);
    }

    const scene = new Scene();
    scene.geometryList = [];
    scene.patchList = faces;
    scene.clusteredRootGeometry = data.rootNode < 0 ? null : nodes[data.rootNode]!;
    scene.clusteredGeometryList = [];
    for (let i = 0; i < data.clusteredNodes.length; i++) {
      scene.clusteredGeometryList.push(nodes[data.clusteredNodes[i]!]!);
    }
    scene.setAccelerationMethod(data.accelerationMethod as SceneAccelerationMethod);
    // The face indices of the main thread: the same depth-first numbering
    // over the same hierarchy
    scene.buildFaceTable();
    if (scene.getNumberOfFaces() !== numberOfFaces) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "SharedSceneInput::restore", "Face table out of step with the main thread");
    }
    for (let f = 0; f < numberOfFaces; f++) {
      if (faces[f]!.getFaceIndex() !== f) {
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "SharedSceneInput::restore", "Face table out of step with the main thread");
      }
    }
    if (data.sceneIndex !== null
      && data.accelerationMethod === SceneAccelerationMethod.WALD2007_ACCELERATION) {
      scene.attachSceneQuery(data.sceneIndex);
    }
    else {
      scene.buildSceneQuery();
    }
    return scene;
  }
}

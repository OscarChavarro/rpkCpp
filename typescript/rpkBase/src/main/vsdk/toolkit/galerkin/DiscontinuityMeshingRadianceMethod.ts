import { System } from "@vitral/base/java/lang/System";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import type { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import type { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import type { PhongMaterial } from "@vitral/base/vsdk/toolkit/environment/material/PhongMaterial";
import { DiscontinuityTable } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuityTable";
import { DiscontinuityMeshingConfiguration } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/DiscontinuityMeshingConfiguration";
import { PatchMesh } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh";
import type { TriangleElement } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement";
import { ParallelJacobiSolver } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/ParallelJacobiSolver";
import { GalerkinFaceTable } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable";
import { GalerkinGeometryTable } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable";
import { FileOutputStream } from "../../../java/io/FileOutputStream";
import type { Patch } from "../environment/geometry/elements/Patch";
import type { RpkElement } from "../environment/geometry/elements/RpkElement";
import { RadianceMethod } from "../scene/RadianceMethod";
import { RadianceMethodAlgorithm } from "../scene/RadianceMethodAlgorithm";
import type { Scene } from "../scene/Scene";
import { GalerkinSceneTables } from "./GalerkinSceneTables";
import { GalerkinSceneVisibility } from "./GalerkinSceneVisibility";

/**
Hierarchical radiosity with discontinuity meshing over triangle elements
[LISC1993], solved with parallel Jacobi iterations
(doc/discontinuityMeshing.md). Independent of the Galerkin engine next to
it: it keeps its own element trees (PatchMesh, one per patch) and gives no
element to the scene's RadianceElementTable. The adapter between the
RenderPark scene and the solver of Vitral: it gives the solver the face
table, the geometry table, the radiometry and the visibility query of the
scene (GalerkinSceneTables, GalerkinSceneVisibility), and a material
identifier per face.

TypeScript: one thread, so the local pass needs no lock (the C++ guards it
with a lock and an atomic iteration number). The output files are written
with C's "%.9g", emulated by formatC.
*/
export class DiscontinuityMeshingRadianceMethod extends RadianceMethod {
  private configuration: DiscontinuityMeshingConfiguration;
  private readonly meshes: PatchMesh[]; // In patch order
  private readonly meshByFaceIndex: (PatchMesh | null)[]; // Null where no patch has the face index
  private readonly faces: GalerkinFaceTable; // The faces of the scene as the solver sees them
  private readonly geometries: GalerkinGeometryTable; // The cluster hierarchy of the scene
  private visibility: GalerkinSceneVisibility | null; // The solver's visibility query over the scene
  private solver: ParallelJacobiSolver | null;
  private numberOfElements: number;
  private seconds: number;
  private segmentsWritten: boolean;
  // The local pass is built on the first smooth radiance query after an iteration
  private localPassIteration: number; // Iteration of the local meshes; -1 for none
  private stats: string;

  public constructor() {
    super();
    this.configuration = new DiscontinuityMeshingConfiguration();
    this.meshes = [];
    this.meshByFaceIndex = [];
    this.faces = new GalerkinFaceTable();
    this.geometries = new GalerkinGeometryTable();
    this.visibility = null;
    this.solver = null;
    this.numberOfElements = 0;
    this.seconds = 0.0;
    this.segmentsWritten = false;
    this.localPassIteration = -1;
    this.stats = "";
    this.className = RadianceMethodAlgorithm.DISCONTINUITY_MESHING;
  }

  private freeMeshes(): void {
    this.solver = null;
    this.visibility = null;
    this.meshes.length = 0;
    this.meshByFaceIndex.length = 0;
    this.faces.clear();
    this.geometries.clear();
    this.numberOfElements = 0;
  }

  /**
  The identifier of the material: its position in the list of the materials
  seen so far (added when new), -1 for no material. Two faces have the same
  identifier exactly when they have the same material
  */
  private static materialIdOf(materials: PhongMaterial[], material: PhongMaterial | null): number {
    if (material === null) {
      return -1;
    }
    for (let i = 0; i < materials.length; i++) {
      if (materials[i] === material) {
        return i;
      }
    }
    materials.push(material);
    return materials.length - 1;
  }

  /** The option values of the next solve; to be called before initialize */
  public setConfiguration(newConfiguration: DiscontinuityMeshingConfiguration): void {
    this.configuration = newConfiguration;
  }

  public getConfiguration(): DiscontinuityMeshingConfiguration {
    return this.configuration;
  }

  /** The visibility query the solver uses, null before initialize */
  public getVisibility(): GalerkinSceneVisibility | null {
    return this.visibility;
  }

  public override getRadianceMethodName(): string {
    return "Discontinuity meshing";
  }

  public override initialize(scene: Scene, _toneMapOptions: ToneMappingContext): void {
    this.freeMeshes();
    this.seconds = 0.0;
    this.segmentsWritten = false;
    const nextElementId = [0];
    let maximumFaceIndex = -1;
    const patches = scene.patchList;
    for (let i = 0; patches !== null && i < patches.length; i++) {
      GalerkinSceneTables.addFace(this.faces, patches[i]!);
    }
    const clusterRoot = scene.clusteredRootGeometry !== null
      ? GalerkinSceneTables.addGeometryNode(this.geometries, scene.clusteredRootGeometry)
      : -1;
    const visibility = new GalerkinSceneVisibility(scene);
    this.visibility = visibility;
    const materials: PhongMaterial[] = [];
    for (let i = 0; patches !== null && i < patches.length; i++) {
      const patch = patches[i]!;
      this.meshes.push(new PatchMesh(
        this.faces,
        patch.getFaceIndex(),
        DiscontinuityMeshingRadianceMethod.materialIdOf(materials, patch.material),
        i,
        nextElementId,
      ));
      if (patch.getFaceIndex() > maximumFaceIndex) {
        maximumFaceIndex = patch.getFaceIndex();
      }
    }
    this.numberOfElements = nextElementId[0]!;
    for (let i = 0; i <= maximumFaceIndex; i++) {
      this.meshByFaceIndex.push(null);
    }
    for (let i = 0; i < this.meshes.length; i++) {
      this.meshByFaceIndex[this.meshes[i]!.getFaceIndex()] = this.meshes[i]!;
    }
    this.solver = new ParallelJacobiSolver(
      this.configuration,
      this.meshes,
      this.geometries,
      clusterRoot,
      this.meshByFaceIndex,
      visibility,
      GalerkinSceneTables.radiometry(scene),
      nextElementId[0]!,
    );
    this.localPassIteration = -1;
    this.updateStats();
  }

  public override doStep(_scene: Scene, _backfaceCulling: boolean, epsilon: number): boolean {
    if (this.solver === null) {
      return true;
    }
    const start = System.nanoTime();
    this.solver.iterate(epsilon);
    this.seconds += (System.nanoTime() - start) * 1.0e-9;
    if (!this.segmentsWritten && this.configuration.getSegmentsOutput().length > 0) {
      this.writeSegments();
      this.segmentsWritten = true;
    }
    if (this.configuration.getElementsOutput().length > 0) {
      this.writeElements();
    }
    this.updateStats();
    return false;
  }

  public override terminate(_scenePatches: Patch[]): void {
    this.freeMeshes();
  }

  public override getRadiance(
    _camera: CameraRaySampler,
    patch: Patch,
    u: number,
    v: number,
    _dir: Vector3Dd,
    smoothShading: boolean,
    _epsilon: number,
  ): ColorRgbMutable {
    const faceIndex = patch.getFaceIndex();
    if (faceIndex < 0 || faceIndex >= this.meshByFaceIndex.length || this.meshByFaceIndex[faceIndex] === null) {
      return new ColorRgbMutable(0.0, 0.0, 0.0);
    }
    const mesh = this.meshByFaceIndex[faceIndex]!;
    // C++: a patch without vertices leaves the point at the origin
    const point = patch.pointBarycentricMapping(u, v) ?? new Vector3Dd();
    const planePoint = mesh.getFrame().toPlane(point);
    if (smoothShading) {
      this.ensureLocalPass();
    }
    const localMesh = mesh.getLocalMesh();
    if (smoothShading && localMesh !== null) {
      return new ColorRgbMutable(localMesh.radianceAt(planePoint));
    }
    return new ColorRgbMutable(mesh.leafAt(planePoint).getRadiance());
  }

  /**
  Builds the local meshes of the last iteration, once: the first query that
  finds them stale builds them
  */
  private ensureLocalPass(): void {
    if (this.solver === null
      || this.configuration.getLocalPass() === DiscontinuityMeshingConfiguration.LocalPass.NO_LOCAL_PASS) {
      return;
    }
    const iteration = this.solver.getIterationNumber();
    if (this.localPassIteration === iteration) {
      return;
    }
    this.solver.buildLocalPass();
    this.localPassIteration = iteration;
    this.updateStats();
  }

  public override createPatchData(_patch: Patch): RpkElement | null {
    // The element trees are the method's own (PatchMesh), built in initialize
    return null;
  }

  public override destroyPatchData(_patch: Patch): void {
  }

  /**
  C's printf "%.<precision>g" of a double (glibc): the significant digits
  of the exact binary value, rounded (toExponential and toFixed round the
  exact value too; they differ from glibc only on an exact decimal tie,
  which glibc rounds to even), trailing zeros removed, exponent of at least
  two digits
  */
  private static formatC(value: number, precision: number): string {
    if (Number.isNaN(value)) {
      return "nan";
    }
    if (!Number.isFinite(value)) {
      return value < 0 ? "-inf" : "inf";
    }
    const sign = value < 0 || Object.is(value, -0) ? "-" : "";
    const magnitude = Math.abs(value);
    if (magnitude === 0) {
      return sign + "0";
    }
    const exponential = magnitude.toExponential(precision - 1);
    const exponent = Number(exponential.substring(exponential.indexOf("e") + 1));
    if (precision > exponent && exponent >= -4) {
      return sign + DiscontinuityMeshingRadianceMethod.stripZeros(magnitude.toFixed(precision - 1 - exponent));
    }
    const mantissa = DiscontinuityMeshingRadianceMethod.stripZeros(exponential.substring(0, exponential.indexOf("e")));
    const exponentDigits = String(Math.abs(exponent));
    return sign + mantissa + "e" + (exponent < 0 ? "-" : "+") + (exponentDigits.length < 2 ? "0" : "")
      + exponentDigits;
  }

  /** The text without the trailing zeros of its fraction, nor a trailing point */
  private static stripZeros(text: string): string {
    if (text.indexOf(".") < 0) {
      return text;
    }
    let end = text.length;
    while (text.charAt(end - 1) === "0") {
      end--;
    }
    if (text.charAt(end - 1) === ".") {
      end--;
    }
    return text.substring(0, end);
  }

  private static g9(value: number): string {
    return DiscontinuityMeshingRadianceMethod.formatC(value, 9);
  }

  /** Writes the text (ASCII) to the file; false when it can not be opened */
  private static writeText(fileName: string, text: string): boolean {
    const file = new FileOutputStream(fileName);
    if (!file.getFD().valid()) {
      return false;
    }
    const bytes = new Uint8Array(text.length);
    for (let i = 0; i < text.length; i++) {
      bytes[i] = text.charCodeAt(i) & 0xFF;
    }
    file.write(bytes, 0, bytes.length);
    file.close();
    return true;
  }

  /**
  The segments of every patch, one per line, in patch order and canonical
  order: face index, type (0 D0, 1 VE, 2 EV), source level, source polygon,
  generator, and the two ends in space
  */
  private writeSegments(): void {
    const g9 = DiscontinuityMeshingRadianceMethod.g9;
    const lines: string[] = ["# face type level source generator x0 y0 z0 x1 y1 z1\n"];
    for (let m = 0; m < this.meshes.length; m++) {
      const mesh = this.meshes[m]!;
      const table = mesh.getDiscontinuities();
      for (let i = 0; i < table.getNumberOfSegments(); i++) {
        const segment = table.getSegment(i);
        const a = mesh.getFrame().toSpace(segment.getStart());
        const b = mesh.getFrame().toSpace(segment.getEnd());
        lines.push(mesh.getFaceIndex() + " " + segment.getType() + " " + segment.getLevel() + " "
          + segment.getSource() + " " + segment.getGenerator() + " " + g9(a.x()) + " " + g9(a.y()) + " "
          + g9(a.z()) + " " + g9(b.x()) + " " + g9(b.y()) + " " + g9(b.z()) + "\n");
      }
    }
    if (!DiscontinuityMeshingRadianceMethod.writeText(this.configuration.getSegmentsOutput(), lines.join(""))) {
      System.err.print("Can not write the discontinuity segments to '" + this.configuration.getSegmentsOutput() + "'\n");
    }
  }

  /**
  The leaf elements of every patch after the last iteration, one per line, in
  patch order and tree order: face index, radiance (r g b), and the three
  vertices in space
  */
  private writeElements(): void {
    const lines: string[] = ["# face r g b x0 y0 z0 x1 y1 z1 x2 y2 z2\n"];
    for (let m = 0; m < this.meshes.length; m++) {
      for (let i = 0; i < this.meshes[m]!.getNumberOfRoots(); i++) {
        DiscontinuityMeshingRadianceMethod.writeLeaves(lines, this.meshes[m]!, this.meshes[m]!.getRoot(i));
      }
    }
    if (!DiscontinuityMeshingRadianceMethod.writeText(this.configuration.getElementsOutput(), lines.join(""))) {
      System.err.print("Can not write the elements to '" + this.configuration.getElementsOutput() + "'\n");
    }
  }

  private static writeLeaves(lines: string[], mesh: PatchMesh, element: TriangleElement): void {
    if (!element.isLeaf()) {
      for (let i = 0; i < element.getNumberOfChildren(); i++) {
        DiscontinuityMeshingRadianceMethod.writeLeaves(lines, mesh, element.getChild(i));
      }
      return;
    }
    const g9 = DiscontinuityMeshingRadianceMethod.g9;
    const radiance = element.getRadiance();
    let line = mesh.getFaceIndex() + " " + g9(radiance.getR()) + " " + g9(radiance.getG()) + " " + g9(radiance.getB());
    for (let k = 0; k < 3; k++) {
      const p = element.getSpaceVertex(k);
      line += " " + g9(p.x()) + " " + g9(p.y()) + " " + g9(p.z());
    }
    lines.push(line + "\n");
  }

  private updateStats(): void {
    const solver = this.solver;
    const g = (value: number): string => DiscontinuityMeshingRadianceMethod.formatC(value, 6);
    this.stats = "Discontinuity meshing statistics:\n\n"
      + "Iteration: " + (solver !== null ? solver.getIterationNumber() : 0) + "\n"
      + "Threads: " + this.configuration.resolveNumberOfThreads() + "\n"
      + "Patches: " + this.meshes.length + "\n"
      + "Clusters: " + (solver !== null ? solver.getNumberOfClusters() : 0) + "\n"
      + "Elements: " + (solver !== null ? solver.getNumberOfElements() : this.numberOfElements) + "\n"
      + "Links: " + (solver !== null ? solver.getNumberOfLinks() : 0) + "\n"
      + "Cluster links: " + (solver !== null ? solver.getNumberOfClusterLinks() : 0) + "\n"
      + "Refinement rounds: " + (solver !== null ? solver.getRefinementRounds() : 0) + "\n"
      + "Source polygons: " + (solver !== null ? solver.getSources().length : 0) + "\n"
      + "Discontinuity segments: " + this.countSegments() + "\n"
      + "Unclassified pairs: " + this.countUnclassifiedPairs() + "\n"
      + "Unclassified pairs by cause: clip abandoned "
      + this.countUnclassifiedPairs(DiscontinuityTable.UnclassifiedCause.CLIP_ABANDONED)
      + ", too many occluders " + this.countUnclassifiedPairs(DiscontinuityTable.UnclassifiedCause.TOO_MANY_OCCLUDERS)
      + ", too many segments " + this.countUnclassifiedPairs(DiscontinuityTable.UnclassifiedCause.TOO_MANY_SEGMENTS)
      + "\n"
      + "Shadow rays: " + (solver !== null ? solver.getShadowRays() : 0) + "\n"
      + "Local triangles: " + (solver !== null ? solver.getLocalTriangles() : 0) + "\n"
      + "Location time: " + g(solver !== null ? solver.getLocationSeconds() : 0.0) + " s\n"
      + "Global pass time: " + g(solver !== null ? solver.getGlobalSeconds() : 0.0) + " s\n"
      + "Local pass time: " + g(solver !== null ? solver.getLocalSeconds() : 0.0) + " s\n"
      + "Time: " + g(this.seconds) + " s\n\n";
  }

  private countSegments(): number {
    let count = 0;
    for (let m = 0; m < this.meshes.length; m++) {
      count += this.meshes[m]!.getDiscontinuities().getNumberOfSegments();
    }
    return count;
  }

  /** The unclassified pairs of every patch, of the cause or of any cause */
  private countUnclassifiedPairs(cause?: DiscontinuityTable.UnclassifiedCause): number {
    let count = 0;
    for (let m = 0; m < this.meshes.length; m++) {
      count += this.meshes[m]!.getDiscontinuities().getUnclassifiedPairs(cause);
    }
    return count;
  }

  public override getStats(): string {
    return this.stats;
  }
}

import { String as JavaString } from "@vitral/base/java/lang/String";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { ToneMap } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMap";
import type { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import type { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import type { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { GalerkinErrorNorm } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinErrorNorm";
import { GalerkinSolver } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver";
import { GalerkinDirectPotentials } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinDirectPotentials";
import { GalerkinElement } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement";
import { GalerkinFaceTable } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable";
import { GalerkinGeometryTable } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable";
import { Interaction } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction";
import type { Patch } from "../environment/geometry/elements/Patch";
import type { RpkElement } from "../environment/geometry/elements/RpkElement";
import { Potential } from "../render/Potential";
import { RadianceMethod } from "../scene/RadianceMethod";
import { RadianceMethodAlgorithm } from "../scene/RadianceMethodAlgorithm";
import type { Scene } from "../scene/Scene";
import { GalerkinSceneTables } from "./GalerkinSceneTables";
import { GalerkinSceneVisibility } from "./GalerkinSceneVisibility";

/**
RenderPark's Galerkin radiance method: the adapter between the scene and
VITRAL's GalerkinSolver. It fills the face table of the solver from the
patches of the scene (createPatchData), its geometry table from the
geometries of the scene, gives it the radiometry and the direct potentials
of the scene and the scene's visibility (GalerkinSceneVisibility), and turns
the radiance of the solution into the display colors of the patches.

TypeScript has no RadianceHierarchyView: the hierarchy is not displayed.
*/
export class GalerkinRadianceMethod extends RadianceMethod {
  private readonly faces: GalerkinFaceTable;
  private readonly geometries: GalerkinGeometryTable;
  private readonly directPotentials: GalerkinDirectPotentials;
  private visibility: GalerkinSceneVisibility | null;
  private toneMapOptions: ToneMappingContext | null; // Not owned
  private readonly solver: GalerkinSolver;

  public constructor() {
    super();
    this.faces = new GalerkinFaceTable();
    this.geometries = new GalerkinGeometryTable();
    this.directPotentials = new GalerkinDirectPotentials();
    this.visibility = null;
    this.toneMapOptions = null;
    this.solver = new GalerkinSolver();
    this.className = RadianceMethodAlgorithm.GALERKIN;
    this.solver.setFaces(this.faces);
  }

  public getSolver(): GalerkinSolver {
    return this.solver;
  }

  /**
  Copies the inputs of the solve that the scene keeps up to date: its radiometry
  and the direct potentials of its faces
  */
  private copyInputs(scene: Scene): void {
    this.solver.setRadiometry(GalerkinSceneTables.radiometry(scene));
    const sceneDirectPotentials = scene.getDirectPotentials();
    const numberOfFaces = sceneDirectPotentials !== null ? sceneDirectPotentials.getNumberOfFaces() : 0;
    this.directPotentials.setNumberOfFaces(numberOfFaces);
    for (let i = 0; i < numberOfFaces; i++) {
      this.directPotentials.set(i, sceneDirectPotentials!.get(i));
    }
    if (sceneDirectPotentials !== null) {
      this.directPotentials.setMaximums(
        sceneDirectPotentials.getMaximumPotential(),
        sceneDirectPotentials.getMaximumImportance(),
      );
    }
    else {
      this.directPotentials.setMaximums(0.0, 0.0);
    }
    this.solver.setDirectPotentials(this.directPotentials);
  }

  private deleteVisibility(): void {
    this.solver.setVisibility(null, null);
    this.visibility = null;
  }

  /**
  Recomputes the color of a patch from its radiance (with the ambient radiance
  when the option is on)
  */
  private recomputePatchColor(scene: Scene, patch: number): void {
    const faceColors = scene.getFaceColors()!;
    faceColors.set(
      patch,
      new ColorRgbMutable(ToneMap.radianceToRgb(this.solver.getDisplayRadiance(patch), this.toneMapOptions!)),
    );
    scene.getFace(patch).computeVertexColors(faceColors);
  }

  public override getRadianceMethodName(): string {
    return "Galerkin";
  }

  /**
  Fills the geometry table of the solve from the cluster hierarchy and the
  geometries of the scene
  */
  private buildGeometryTable(scene: Scene): void {
    this.geometries.clear();
    this.geometries.setClusterRoot(
      scene.clusteredRootGeometry !== null
        ? GalerkinSceneTables.addGeometryNode(this.geometries, scene.clusteredRootGeometry)
        : -1,
    );
    for (let i = 0; scene.geometryList !== null && i < scene.geometryList.length; i++) {
      this.geometries.addToSceneWorld(GalerkinSceneTables.addGeometryNode(this.geometries, scene.geometryList[i]!));
    }
    this.solver.setGeometries(this.geometries);
  }

  public override initialize(scene: Scene, toneMapOptions: ToneMappingContext): void {
    this.toneMapOptions = toneMapOptions;
    this.deleteVisibility();
    this.visibility = new GalerkinSceneVisibility(scene);
    this.solver.setVisibility(this.visibility, GalerkinSceneVisibility.newSceneWorkspace());
    this.copyInputs(scene);
    if (this.toneMapOptions === null) {
      VsdkLogger.reportMessage("GalerkinRadianceMethod", VsdkLogger.FATAL_ERROR, "GalerkinRadianceMethod::initialize", "Tone mapping context not provided");
    }

    this.buildGeometryTable(scene);
    this.solver.initialize();

    for (let i = 0; i < this.faces.getNumberOfOrderedFaces(); i++) {
      this.recomputePatchColor(scene, this.faces.getFaceInOrder(i));
    }
  }

  public override doStep(scene: Scene, backfaceCulling: boolean, epsilon: number): boolean {
    if (this.solver.getIterationNumber() < 0) {
      return this.solver.doStep(false, epsilon); // Reports the solver is not initialized
    }

    // Input: the direct potentials of the faces, recomputed for the first
    // iteration and after each change of the camera of an importance-driven
    // solve, and the radiometry of the scene
    const directPotentialsUpdated = this.solver.getState().getImportanceDriven() !== 0
      && (this.solver.getIterationNumber() < 1 || scene.isCameraChanged());
    if (directPotentialsUpdated) {
      Potential.updateDirectPotential(scene, backfaceCulling, epsilon);
      scene.acceptCameraChange();
    }
    this.copyInputs(scene);

    const done = this.solver.doStep(directPotentialsUpdated, epsilon);

    // Output: the colors of the faces, from the radiance of the solution
    if (this.solver.isRadianceChanged()) {
      for (let i = 0; i < this.faces.getNumberOfOrderedFaces(); i++) {
        this.recomputePatchColor(scene, this.faces.getFaceInOrder(i));
      }
      this.solver.acknowledgeRadianceChange();
    }
    return done;
  }

  public override terminate(_scenePatches: Patch[]): void {
    this.solver.terminate();
    this.faces.clear();
    this.geometries.clear();
    this.deleteVisibility();
  }

  public override getRadiance(
    _camera: CameraRaySampler,
    patch: Patch,
    u: number,
    v: number,
    _dir: Vector3Dd,
    _smoothShading: boolean,
    _epsilon: number,
  ): ColorRgbMutable {
    return new ColorRgbMutable(this.solver.radianceAt(patch.getFaceIndex(), u, v));
  }

  /**
  Adds the face of the patch to the face table of the solve (its geometry, its
  diffuse reflectance and emittance, whether it is a light source and its
  twin) and creates its top-level element. The elements are the solver's own:
  nothing is bound in the scene's RadianceElementTable
  */
  public override createPatchData(patch: Patch): RpkElement | null {
    GalerkinSceneTables.addFace(this.faces, patch);
    this.solver.setFaces(this.faces);
    this.solver.createTopLevelElement(patch.getFaceIndex());
    return null;
  }

  public override destroyPatchData(patch: Patch): void {
    if (patch !== null) {
      this.solver.destroyTopLevelElement(patch.getFaceIndex());
    }
  }

  public override getStats(): string {
    const galerkinState = this.solver.getState();
    const radiometry = galerkinState.getRadiometry();
    const colorSpace = this.toneMapOptions!.getColorSpace();
    const maxRadiance = radiometry.getMaxSelfEmittedRadiance();
    const maxPower = radiometry.getMaxSelfEmittedPower();
    const radianceNorm = galerkinState.getErrorNorm() === GalerkinErrorNorm.RADIANCE_ERROR;
    const linkErrorThreshold = radianceNorm
      ? Math.PI * (galerkinState.getRelLinkErrorThreshold()
        * colorSpace.spectrumLuminance(maxRadiance.getR(), maxRadiance.getG(), maxRadiance.getB()))
      : galerkinState.getRelLinkErrorThreshold()
        * colorSpace.spectrumLuminance(maxPower.getR(), maxPower.getG(), maxPower.getB());
    let stats = "";
    stats += "Galerkin Radiosity Statistics:\n\n";
    stats += JavaString.format("Iteration: %d\n\n", galerkinState.getIterationNumber()).toString();
    stats += JavaString.format("Nr. elements: %d\n", GalerkinElement.getNumberOfElements()).toString();
    stats += JavaString.format("clusters: %d\n", GalerkinElement.getNumberOfClusters()).toString();
    stats += JavaString.format("surface elements: %d\n\n", GalerkinElement.getNumberOfSurfaceElements()).toString();
    stats += JavaString.format("Nr. interactions: %d\n", Interaction.getNumberOfInteractions()).toString();
    stats += JavaString.format("cluster to cluster: %d\n", Interaction.getNumberOfClusterToClusterInteractions()).toString();
    stats += JavaString.format("cluster to surface: %d\n", Interaction.getNumberOfClusterToSurfaceInteractions()).toString();
    stats += JavaString.format("surface to cluster: %d\n", Interaction.getNumberOfSurfaceToClusterInteractions()).toString();
    stats += JavaString.format("surface to surface: %d\n", Interaction.getNumberOfSurfaceToSurfaceInteractions()).toString();
    stats += JavaString.format("shadow hits: %d\n", galerkinState.getShadowStatistics().getShadowRays()).toString();
    stats += JavaString.format("shadow hits cached: %d\n", galerkinState.getShadowStatistics().getShadowCacheHits()).toString();
    stats += JavaString.format("CPU time: %g secs.\n", galerkinState.getCpuSeconds()).toString();
    stats += JavaString.format("Minimum element area: %g m^2\n", radiometry.getTotalArea() * galerkinState.getRelMinElemArea()).toString();
    stats += JavaString.format("Link error threshold: %g %s\n\n", linkErrorThreshold, radianceNorm ? "lux" : "lumen").toString();
    return stats;
  }
}

import { String as JavaString } from "@vitral/base/java/lang/String";
import { File } from "rpk-base/dist/java/io/File";
import { FileInputStream } from "rpk-base/dist/java/io/FileInputStream";
import { System } from "rpk-base/dist/java/lang/System";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { MgfReader } from "@vitral/base/vsdk/toolkit/io/geometry/mgf/MgfReader";
import { MgfReaderConfiguration } from "@vitral/base/vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration";
import { MgfFileIncludeResolver } from "@vitral/fs/vsdk/toolkit/io/geometry/mgf/MgfFileIncludeResolver";
import { MgfRpkSceneBuilder } from "rpk-base/dist/vsdk/toolkit/scene/builder/MgfRpkSceneBuilder";
import { MeshSurfaceInitializer } from "rpk-base/dist/vsdk/toolkit/scene/builder/MeshSurfaceInitializer";
import { PatchRadiometry } from "rpk-base/dist/vsdk/toolkit/environment/geometry/elements/PatchRadiometry";
import { RenderHookList } from "rpk-base/dist/vsdk/toolkit/render/RenderHookList";
import { RpkBackground } from "rpk-base/dist/vsdk/toolkit/scene/RpkBackground";
import { PatchClusterOctreeNode } from "rpk-base/dist/vsdk/toolkit/scene/builder/PatchClusterOctreeNode";
import { RadianceMethod } from "rpk-base/dist/vsdk/toolkit/scene/RadianceMethod";
import { Scene } from "rpk-base/dist/vsdk/toolkit/scene/Scene";
import { SceneQuery } from "rpk-base/dist/vsdk/toolkit/scene/SceneQuery";
import { SceneRadiometry } from "rpk-base/dist/vsdk/toolkit/scene/SceneRadiometry";
import { Compound } from "rpk-base/dist/vsdk/toolkit/environment/geometry/patchHierarchy/Compound";
import { RpkGeometry } from "rpk-base/dist/vsdk/toolkit/environment/geometry/patchHierarchy/RpkGeometry";
import { GeometryClassId } from "rpk-base/dist/vsdk/toolkit/environment/geometry/patchHierarchy/GeometryClassId";
import { MeshSurface } from "rpk-base/dist/vsdk/toolkit/environment/geometry/patchHierarchy/MeshSurface";
import { Patch } from "rpk-base/dist/vsdk/toolkit/environment/geometry/elements/Patch";
import { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { Adaptation } from "./Adaptation";
import { Radiance } from "./Radiance";
import { ScatteringComponent } from "@vitral/base/vsdk/toolkit/environment/material/ScatteringComponent";

export class SceneBuilder {


  private constructor() {
  }

  private static sceneBuilderPatchAccumulateStats(
    patch: Patch,
    powerSum: number[],
    reflectivitySum: number[],
    totalArea: number[],
    maxSelfEmittedRadiance: ColorRgbMutable,
    maxSelfEmittedPower: ColorRgbMutable
  ): void {
    const E = PatchRadiometry.averageEmittance(patch, ScatteringComponent.ALL);
    const R = PatchRadiometry.averageNormalAlbedo(patch, ScatteringComponent.SCATTERING_ALL);
    const area = patch.getArea();
    const power = new ColorRgbMutable(area * E.getRed(), area * E.getGreen(), area * E.getBlue());

    totalArea[0]! += patch.getArea();
    powerSum[0]! += power.getRed();
    powerSum[1]! += power.getGreen();
    powerSum[2]! += power.getBlue();
    reflectivitySum[0]! += area * R.getRed();
    reflectivitySum[1]! += area * R.getGreen();
    reflectivitySum[2]! += area * R.getBlue();
    E.scale(1.0 / globalThis.Math.PI);
    maxSelfEmittedRadiance.maximum(E, maxSelfEmittedRadiance);
    maxSelfEmittedPower.maximum(power, maxSelfEmittedPower);
  }

  private static sceneBuilderComputeStats(scene: Scene): void {
    const zero = new Vector3Dd(0, 0, 0);
    const powerSum = [0.0, 0.0, 0.0];
    const reflectivitySum = [0.0, 0.0, 0.0];

    const totalArea = [0.0];
    const maxSelfEmittedRadiance = new ColorRgbMutable(0.0, 0.0, 0.0);
    const maxSelfEmittedPower = new ColorRgbMutable(0.0, 0.0, 0.0);

    // Accumulate
    for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
      SceneBuilder.sceneBuilderPatchAccumulateStats(
        scene.patchList[i]!,
        powerSum,
        reflectivitySum,
        totalArea,
        maxSelfEmittedRadiance,
        maxSelfEmittedPower
      );
    }

    // Averages
    const totalEmittedPower = new ColorRgbMutable(powerSum[0]!, powerSum[1]!, powerSum[2]!);
    const reflectivity = new ColorRgbMutable();
    reflectivity.scaleInverse(totalArea[0]!, new ColorRgbMutable(reflectivitySum[0]!, reflectivitySum[1]!, reflectivitySum[2]!));
    const averageAbsorption = new ColorRgbMutable(1.0 - reflectivity.getRed(), 1.0 - reflectivity.getGreen(), 1.0 - reflectivity.getBlue());
    const estimatedAverageRadiance = new ColorRgbMutable();
    estimatedAverageRadiance.scaleInverse(globalThis.Math.PI * totalArea[0]!, totalEmittedPower);

    // Include background radiation
    const BP = RpkBackground.backgroundPower(scene.background, zero);
    BP.scale(1.0 / (4.0 * globalThis.Math.PI));
    totalEmittedPower.add(totalEmittedPower, BP);
    estimatedAverageRadiance.add(estimatedAverageRadiance, BP);
    estimatedAverageRadiance.divide(estimatedAverageRadiance, averageAbsorption);

    scene.setRadiometry(new SceneRadiometry(
      totalArea[0]!,
      maxSelfEmittedRadiance,
      maxSelfEmittedPower,
      totalEmittedPower,
      estimatedAverageRadiance,
      reflectivity
    ));
  }

  /**
  Adds the background to the global light source patch list
  */
  private static sceneBuilderAddBackgroundToLightSourceList(scene: Scene): void {
    if (scene.background !== null && scene.background.bkgPatch !== null && scene.lightSourcePatchList !== null) {
      scene.lightSourcePatchList.push(scene.background.bkgPatch);
    }
  }

  /**
  Adds the patch to the global light source patch list if the patch is on
  a light source (i.e. when the patch has a material and it emits)
  */
  private static sceneBuilderAddPatchToLightSourceListIfLightSource(lights: Patch[], patch: Patch): void {
    if (
      patch !== null
      && patch.material !== null
      && patch.material.hasEmission()
    ) {
      lights.push(patch);
    }
  }

  /**
  Build the global light source patch list
  */
  private static sceneBuilderFillLightSourcePatchList(scene: Scene): void {
    const lights: Patch[] = [];

    for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
      SceneBuilder.sceneBuilderAddPatchToLightSourceListIfLightSource(lights, scene.patchList[i]!);
    }

    scene.lightSourcePatchList = lights;
    SceneBuilder.sceneBuilderAddBackgroundToLightSourceList(scene);
  }

  /**
  Creates a hierarchical model of the discrete scene (the patches in the scene) using the simple
  algorithm described in
  - Per Christensen, "Hierarchical Techniques for Glossy Global Illumination",
    PhD Thesis, University of Washington, 1995, p 116
  This hierarchy is often much more efficient for tracing rays and clustering radiosity algorithms
  than the given hierarchy of bounding boxes. A pointer to the toplevel "cluster" is returned
  */
  private static sceneBuilderCreateClusterHierarchy(patches: Patch[], epsilon: number): RpkGeometry {
    // Create a toplevel cluster containing (references to) all the patches in the scene
    const rootCluster = new PatchClusterOctreeNode(patches);

    // Split the toplevel cluster recursively into sub-clusters
    rootCluster.splitCluster(epsilon);

    // Convert to a geometry hierarchy, disposing of clusters
    const rootGeometry = rootCluster.convertClusterToGeometry(epsilon);
    rootCluster.destroy();
    return rootGeometry;
  }

  /**
  Builds a linear list of patches making up all the geometries in the list, whether
  they are primitive or not
  */
  private static sceneBuilderPatchList(geometryList: RpkGeometry[] | null, patchList: Patch[]): void {
    for (let i = 0; geometryList !== null && i < geometryList.length; i++) {
      const geometry = geometryList[i]!;
      if (geometry.isCompound()) {
        // Recursive case
        const compound = geometry as Compound;
        SceneBuilder.sceneBuilderPatchList(compound.children, patchList);
      }
      else {
        // Trivial case
        const patchesFromNonCompounds = RpkGeometry.patchListReference(geometry!);

        for (let j = 0; patchesFromNonCompounds !== null && j < patchesFromNonCompounds.length; j++) {
          const patch = patchesFromNonCompounds[j]!;
          if (patch !== null) {
            patchList.push(patch);
          }
        }
      }
    }
  }

  private static sceneBuilderFillFacesBackPointers(geometryList: RpkGeometry[] | null): void {
    if (geometryList === null) {
      return;
    }
    for (let i = 0; i < geometryList.length; i++) {
      const geometry = geometryList[i]!;
      if (geometry === null) {
        continue;
      }
      if (geometry.isCompound()) {
        const compound = geometry as Compound;
        SceneBuilder.sceneBuilderFillFacesBackPointers(compound.children);
        continue;
      }
      if (geometry.className === GeometryClassId.SURFACE_MESH) {
        MeshSurfaceInitializer.fillFacesBackPointers(geometry as MeshSurface);
      }
    }
  }

  private static sceneBuilderValidateReadableFile(
    fileName: string,
    fileRole: string
  ): boolean {
    const file = new File(fileName);
    if (!file.exists()) {
      VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "SceneBuilder::sceneBuilderReadFile", JavaString.format("Requested %s file '%s' does not exist", fileRole, fileName).toString());
      file.dispose();
      return false;
    }
    if (!file.isFile()) {
      VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "SceneBuilder::sceneBuilderReadFile", JavaString.format("Requested %s file '%s' is not a regular file", fileRole, fileName).toString());
      file.dispose();
      return false;
    }
    if (!file.canRead()) {
      VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "SceneBuilder::sceneBuilderReadFile", JavaString.format("Requested %s file '%s' is not readable", fileRole, fileName).toString());
      file.dispose();
      return false;
    }
    file.dispose();

    const input = new FileInputStream(fileName);
    try {
      const firstByte = input.read();
      if (firstByte < 0) {
        VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "SceneBuilder::sceneBuilderReadFile", JavaString.format("Requested %s file '%s' is empty", fileRole, fileName).toString());
        return false;
      }
    }
    catch (_ignored) {
      VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "SceneBuilder::sceneBuilderReadFile", JavaString.format("Requested %s file '%s' is not readable", fileRole, fileName).toString());
      return false;
    }
    finally {
      input.close();
    }

    return true;
  }

  /**
  Tries to read the scene in the given file. Returns false if not successful.
  Returns true if successful
  */
  private static sceneBuilderReadFile(
    fileName: string,
    background: RpkBackground | null,
    mgfConfiguration: MgfReaderConfiguration,
    mgfSceneBuilder: MgfRpkSceneBuilder,
    radianceMethod: RadianceMethod | null,
    scene: Scene,
    toneMapOptions: ToneMappingContext,
    epsilon: number
  ): boolean {
    // Check whether the file can be opened/read
    if (!SceneBuilder.sceneBuilderValidateReadableFile(fileName, "scene")) {
      return false;
    }

    // Prepare if errors occur when reading the new scene will abort
    scene.geometryList = null;

    Patch.setNextId(1);
    scene.background = background;

    // Read the MGF scene through the RenderPark scene builder
    process.stderr.write(`Reading the scene from file '${fileName}' ... \n`);
    let last = process.hrtime.bigint();
    const files = new MgfFileIncludeResolver();
    const sceneFile = files.open(fileName);
    MgfReader.read(sceneFile, fileName, files, mgfConfiguration, mgfSceneBuilder);
    if (sceneFile !== null) {
      try {
        sceneFile.close();
      } catch (e) {
        VsdkLogger.reportMessage("SceneBuilder", VsdkLogger.WARNING, "sceneBuilderReadFile", "Can not close the scene file");
      }
    }
    scene.geometryList = mgfSceneBuilder.getGeometries();
    SceneBuilder.sceneBuilderFillFacesBackPointers(scene.geometryList);

    let t = process.hrtime.bigint();
    System.err.printf("Reading took %g secs.\n", Number(t - last) / 1_000_000_000.0);
    last = t;

    // Check for errors
    if (scene.geometryList === null || scene.geometryList.length === 0) {
      return false; // Not successful
    }

    // Build the new patch list, this is duplicating already available
    // information and as such potentially dangerous, but we need it
    // so many times
    process.stderr.write("Building patch list ... ");

    scene.patchList = [];
    SceneBuilder.sceneBuilderPatchList(scene.geometryList, scene.patchList);

    t = process.hrtime.bigint();
    System.err.printf("%g secs.\n", Number(t - last) / 1_000_000_000.0);
    last = t;

    // Build the list of patches on light sources from the patch list
    process.stderr.write("Building light source patch list ... ");

    SceneBuilder.sceneBuilderFillLightSourcePatchList(scene);

    t = process.hrtime.bigint();
    System.err.printf("%g secs.\n", Number(t - last) / 1_000_000_000.0);
    last = t;

    // Build a cluster hierarchy for the new scene
    process.stderr.write("Building cluster hierarchy ... ");

    scene.clusteredRootGeometry = SceneBuilder.sceneBuilderCreateClusterHierarchy(scene.patchList, epsilon);

    // The top-level clusters, as RenderPark's ClusteredWorld: the children of
    // the root cluster, or the root itself when it is not a compound
    if (scene.clusteredRootGeometry.className === GeometryClassId.COMPOUND) {
      const children = (scene.clusteredRootGeometry as Compound).children;
      for (let i = 0; children !== null && i < children.length; i++) {
        scene.clusteredGeometryList!.push(children[i]!);
      }
    }
    else {
      scene.clusteredGeometryList!.push(scene.clusteredRootGeometry);
      VsdkLogger.reportMessage(null, VsdkLogger.WARNING, "", "Strange clusters for this world ...");
    }

    // Dense face indices in depth-first order of the cluster hierarchy
    scene.buildFaceTable();

    t = process.hrtime.bigint();
    System.err.printf("%g secs.\n", Number(t - last) / 1_000_000_000.0);
    last = t;

    // Create the scene query, over the index the -scene-acceleration option chose
    scene.buildSceneQuery();

    t = process.hrtime.bigint();
    System.err.printf(
      "Scene index (%s) creation took %g secs.\n",
      SceneQuery.methodName(scene.getAccelerationMethod()),
      Number(t - last) / 1_000_000_000.0);
    last = t;

    // Estimate average radiance, for radiance to display RGB conversion
    process.stderr.write("Computing some scene statistics ... ");

    SceneBuilder.sceneBuilderComputeStats(scene);
    const radiometry = scene.getRadiometry();
    const colorSpace = toneMapOptions.getColorSpace();
    toneMapOptions.setReferenceLuminance(5.42
      * (
        (1.0 - colorSpace.spectrumGray(
          radiometry.getAverageReflectivity().getRed(),
          radiometry.getAverageReflectivity().getGreen(),
          radiometry.getAverageReflectivity().getBlue()
        ))
        * colorSpace.spectrumLuminance(
          radiometry.getEstimatedAverageRadiance().getRed(),
          radiometry.getEstimatedAverageRadiance().getGreen(),
          radiometry.getEstimatedAverageRadiance().getBlue()
        )
      ));

    t = process.hrtime.bigint();
    System.err.printf("%g secs.\n", Number(t - last) / 1_000_000_000.0);
    last = t;

    // Initialize tone mapping
    process.stderr.write("Initializing tone mapping ... ");

    Adaptation.initSceneAdaptation(scene.patchList, radiometry, toneMapOptions, epsilon);

    t = process.hrtime.bigint();
    System.err.printf("%g secs.\n", Number(t - last) / 1_000_000_000.0);
    last = t;

    // Print statistics report
    System.out.printf(
      "\nStats: radiance.totalEmittedPower ................: %f W\n"
      + "         radiance.estimatedAverageRadiance .........: %f W / sr\n"
      + "         averageReflectivity ..............: %f\n"
      + "         radiance.maxSelfEmittedRadiance ...........: %f W / sr\n"
      + "         radiance.maxSelfEmittedPower ..............: %f W\n"
      + "         toneMapOptions.realWorldAdaptionLuminance .........: %f cd / m2\n"
      + "         totalArea ........................: %f m2\n",
      colorSpace.spectrumGray(radiometry.getTotalEmittedPower().getRed(), radiometry.getTotalEmittedPower().getGreen(), radiometry.getTotalEmittedPower().getBlue()),
      colorSpace.spectrumGray(radiometry.getEstimatedAverageRadiance().getRed(), radiometry.getEstimatedAverageRadiance().getGreen(), radiometry.getEstimatedAverageRadiance().getBlue()),
      colorSpace.spectrumGray(radiometry.getAverageReflectivity().getRed(), radiometry.getAverageReflectivity().getGreen(), radiometry.getAverageReflectivity().getBlue()),
      colorSpace.spectrumGray(radiometry.getMaxSelfEmittedRadiance().getRed(), radiometry.getMaxSelfEmittedRadiance().getGreen(), radiometry.getMaxSelfEmittedRadiance().getBlue()),
      colorSpace.spectrumGray(radiometry.getMaxSelfEmittedPower().getRed(), radiometry.getMaxSelfEmittedPower().getGreen(), radiometry.getMaxSelfEmittedPower().getBlue()),
      toneMapOptions.getRealWorldAdaptionLuminance(),
      radiometry.getTotalArea()
    );

    // Initialize radiance for the freshly loaded scene
    process.stderr.write("Initializing radiance method ... ");

    Radiance.setRadianceMethod(radianceMethod, scene, toneMapOptions);

    t = process.hrtime.bigint();
    System.err.printf("%g secs.\n", Number(t - last) / 1_000_000_000.0);

    // Remove possible render hooks
    RenderHookList.removeAllRenderHooks();

    mgfSceneBuilder.removeEmptyMeshSurfaces(scene.geometryList);

    process.stderr.write("Initialisations done.\n");

    return true;
  }

  public static sceneBuilderCreateModel(
    sceneFile: string,
    background: RpkBackground | null,
    mgfConfiguration: MgfReaderConfiguration,
    mgfSceneBuilder: MgfRpkSceneBuilder,
    radianceMethod: RadianceMethod | null,
    scene: Scene,
    toneMapOptions: ToneMappingContext,
    epsilon: number
  ): void {
    if (!SceneBuilder.sceneBuilderReadFile(sceneFile, background, mgfConfiguration, mgfSceneBuilder, radianceMethod, scene, toneMapOptions, epsilon)) {
      process.exit(1);
    }
  }
}

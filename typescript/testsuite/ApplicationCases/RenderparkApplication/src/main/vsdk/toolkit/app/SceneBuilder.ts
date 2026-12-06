import { String as JavaString } from "vitral/dist/java/lang/String";
import { File } from "rpk-base/dist/java/io/File";
import { FileInputStream } from "rpk-base/dist/java/io/FileInputStream";
import { System } from "rpk-base/dist/java/lang/System";
import { BatchOptions } from "./options/BatchOptions";
import { OptionsGroupCore } from "./options/OptionsGroupCore";
import { ColorRgbMutable } from "rpk-base/dist/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { Statistics } from "rpk-base/dist/vsdk/toolkit/common/statistics/Statistics";
import { MgfSceneBuildReader } from "rpk-base/dist/vsdk/toolkit/io/bin/MgfSceneBuildReader";
import { MgfSceneBuildWriter } from "rpk-base/dist/vsdk/toolkit/io/bin/MgfSceneBuildWriter";
import { ParseRuntimeContext } from "rpk-base/dist/vsdk/toolkit/io/context/ParseRuntimeContext";
import { MgfRpkSceneBuilder } from "rpk-base/dist/vsdk/toolkit/io/mgfRpk/MgfRpkSceneBuilder";
import { MgfParserLoader } from "rpk-base/dist/vsdk/toolkit/io/mgf/MgfParserLoader";
import { MgfSceneBuilderPair } from "rpk-base/dist/vsdk/toolkit/io/mgfBuilder/MgfSceneBuilderPair";
import { BsdfComponent } from "rpk-base/dist/vsdk/toolkit/material/BsdfComponent";
import { Material } from "rpk-base/dist/vsdk/toolkit/material/Material";
import { XxdfComponentFlag } from "rpk-base/dist/vsdk/toolkit/material/XxdfComponentFlag";
import { MeshSurfaceVisitor } from "rpk-base/dist/vsdk/toolkit/numericalAnalysis/MeshSurfaceVisitor";
import { PatchVisitor } from "rpk-base/dist/vsdk/toolkit/numericalAnalysis/PatchVisitor";
import { RenderHookList } from "rpk-base/dist/vsdk/toolkit/render/RenderHookList";
import { Background } from "rpk-base/dist/vsdk/toolkit/scene/Background";
import { PatchClusterOctreeNode } from "rpk-base/dist/vsdk/toolkit/scene/PatchClusterOctreeNode";
import { RadianceMethod } from "rpk-base/dist/vsdk/toolkit/scene/RadianceMethod";
import { Scene } from "rpk-base/dist/vsdk/toolkit/scene/Scene";
import { SceneQuery } from "rpk-base/dist/vsdk/toolkit/scene/SceneQuery";
import { Compound } from "rpk-base/dist/vsdk/toolkit/skin/Compound";
import { Geometry } from "rpk-base/dist/vsdk/toolkit/skin/Geometry";
import { GeometryClassId } from "rpk-base/dist/vsdk/toolkit/skin/GeometryClassId";
import { MeshSurface } from "rpk-base/dist/vsdk/toolkit/skin/MeshSurface";
import { Patch } from "rpk-base/dist/vsdk/toolkit/environment/geometry/elements/Patch";
import { ToneMappingContext } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { Adaptation } from "./Adaptation";
import { Batch } from "./Batch";
import { Radiance } from "./Radiance";

export class SceneBuilder {
  private static readonly ALL_XXDF_COMPONENTS =
    XxdfComponentFlag.DIFFUSE_COMPONENT
    | XxdfComponentFlag.GLOSSY_COMPONENT
    | XxdfComponentFlag.SPECULAR_COMPONENT;

  private static readonly ALL_BSDF_COMPONENTS =
    BsdfComponent.BRDF_DIFFUSE_COMPONENT
    | BsdfComponent.BRDF_GLOSSY_COMPONENT
    | BsdfComponent.BRDF_SPECULAR_COMPONENT
    | BsdfComponent.BTDF_DIFFUSE_COMPONENT
    | BsdfComponent.BTDF_GLOSSY_COMPONENT
    | BsdfComponent.BTDF_SPECULAR_COMPONENT;

  private constructor() {
  }

  private static sceneBuilderPatchAccumulateStats(patch: Patch): void {
    const E = PatchVisitor.averageEmittance(patch, SceneBuilder.ALL_XXDF_COMPONENTS);
    const R = PatchVisitor.averageNormalAlbedo(patch, SceneBuilder.ALL_BSDF_COMPONENTS);
    const power = new ColorRgbMutable();

    Statistics.instance().radiance.totalArea += patch.getArea();
    power.scaledCopy(patch.getArea(), E);
    Statistics.instance().radiance.totalEmittedPower.add(Statistics.instance().radiance.totalEmittedPower, power);
    Statistics.instance().radiance.averageReflectivity.addScaled(Statistics.instance().radiance.averageReflectivity, patch.getArea(), R);
    E.scale(1.0 / globalThis.Math.PI);
    Statistics.instance().radiance.maxSelfEmittedRadiance.maximum(E, Statistics.instance().radiance.maxSelfEmittedRadiance);
    Statistics.instance().radiance.maxSelfEmittedPower.maximum(power, Statistics.instance().radiance.maxSelfEmittedPower);
  }

  private static sceneBuilderComputeStats(scene: Scene): void {
    let zero = new Vector3Dd();
    const one = new ColorRgbMutable();
    const averageAbsorption = new ColorRgbMutable();

    one.setMonochrome(1.0);
    zero = new Vector3Dd(0, 0, 0);

    // Initialize
    Statistics.instance().radiance.totalEmittedPower.clear();
    Statistics.instance().radiance.averageReflectivity.clear();
    Statistics.instance().radiance.maxSelfEmittedRadiance.clear();
    Statistics.instance().radiance.maxSelfEmittedPower.clear();
    Statistics.instance().radiance.totalArea = 0.0;

    // Accumulate
    for (let i = 0; scene.patchList !== null && i < scene.patchList.length; i++) {
      SceneBuilder.sceneBuilderPatchAccumulateStats(scene.patchList[i]!);
    }

    // Averages
    Statistics.instance().radiance.averageReflectivity.scaleInverse(
      Statistics.instance().radiance.totalArea,
      Statistics.instance().radiance.averageReflectivity
    );
    averageAbsorption.subtract(one, Statistics.instance().radiance.averageReflectivity);
    Statistics.instance().radiance.estimatedAverageRadiance.scaleInverse(
      globalThis.Math.PI * Statistics.instance().radiance.totalArea,
      Statistics.instance().radiance.totalEmittedPower
    );

    // Include background radiation
    const BP = Background.backgroundPower(scene.background, zero);
    BP.scale(1.0 / (4.0 * globalThis.Math.PI));
    Statistics.instance().radiance.totalEmittedPower.add(Statistics.instance().radiance.totalEmittedPower, BP);
    Statistics.instance().radiance.estimatedAverageRadiance.add(Statistics.instance().radiance.estimatedAverageRadiance, BP);
    Statistics.instance().radiance.estimatedAverageRadiance.divide(Statistics.instance().radiance.estimatedAverageRadiance, averageAbsorption);

    Statistics.instance().potential.totalDirectPotential = 0.0;
    Statistics.instance().potential.maxDirectPotential = 0.0;
    Statistics.instance().potential.averageDirectPotential = 0.0;
    Statistics.instance().potential.maxDirectImportance = 0.0;
  }

  /**
  Adds the background to the global light source patch list
  */
  private static sceneBuilderAddBackgroundToLightSourceList(scene: Scene): void {
    if (scene.background !== null && scene.background.bkgPatch !== null && scene.lightSourcePatchList !== null) {
      scene.lightSourcePatchList.push(scene.background.bkgPatch);
      Statistics.instance().reader.numberOfLightSources++;
    }
  }

  /**
  Adds the patch to the global light source patch list if the patch is on
  a light source (i.e. when the surfaces material has a non-null edf)
  */
  private static sceneBuilderAddPatchToLightSourceListIfLightSource(lights: Patch[], patch: Patch): void {
    if (
      patch !== null
      && patch.material !== null
      && patch.material.getEdf() !== null
    ) {
      lights.push(patch);
      Statistics.instance().reader.numberOfLightSources++;
    }
  }

  /**
  Build the global light source patch list
  */
  private static sceneBuilderFillLightSourcePatchList(scene: Scene): void {
    const lights: Patch[] = [];
    Statistics.instance().reader.numberOfLightSources = 0;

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
  private static sceneBuilderCreateClusterHierarchy(patches: Patch[], epsilon: number): Geometry {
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
  private static sceneBuilderPatchList(geometryList: Geometry[] | null, patchList: Patch[]): void {
    for (let i = 0; geometryList !== null && i < geometryList.length; i++) {
      const geometry = geometryList[i]!;
      if (geometry.isCompound()) {
        // Recursive case
        const compound = geometry as Compound;
        SceneBuilder.sceneBuilderPatchList(compound.children, patchList);
      }
      else {
        // Trivial case
        const patchesFromNonCompounds = Geometry.patchListReference(geometry!);

        for (let j = 0; patchesFromNonCompounds !== null && j < patchesFromNonCompounds.length; j++) {
          const patch = patchesFromNonCompounds[j]!;
          if (patch !== null) {
            patchList.push(patch);
          }
        }
      }
    }
  }

  private static sceneBuilderFillFacesBackPointers(geometryList: Geometry[] | null): void {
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
        MeshSurfaceVisitor.fillFacesBackPointers(geometry as MeshSurface);
      }
    }
  }

  private static sceneBuilderHasExtension(fileName: string | null, extension: string | null): boolean {
    if (fileName === null || extension === null) {
      return false;
    }

    const fileNameLength = fileName.length;
    const extensionLength = extension.length;
    if (fileNameLength < extensionLength) {
      return false;
    }

    return fileName.substring(fileNameLength - extensionLength).toLowerCase() === extension.toLowerCase();
  }

  private static sceneBuilderBuildBinaryFallbackPath(mgfFileName: string): string | null {
    if (!SceneBuilder.sceneBuilderHasExtension(mgfFileName, ".mgf")) {
      return null;
    }

    return mgfFileName.substring(0, mgfFileName.length - 4) + ".bin";
  }

  private static sceneBuilderIsReadableRegularFile(fileName: string | null): boolean {
    if (fileName === null || fileName.length === 0) {
      return false;
    }

    const file = new File(fileName);
    if (!file.exists() || !file.isFile() || !file.canRead()) {
      file.dispose();
      return false;
    }
    file.dispose();

    const input = new FileInputStream(fileName);
    try {
      const firstByte = input.read();
      return firstByte >= 0;
    }
    catch (_ignored) {
      return false;
    }
    finally {
      input.close();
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
    mgfContext: ParseRuntimeContext,
    mgfSceneBuilder: MgfRpkSceneBuilder,
    radianceMethod: RadianceMethod | null,
    scene: Scene,
    toneMapOptions: ToneMappingContext,
    epsilon: number
  ): boolean {
    const batchOptions = Batch.batchGetOptions();
    const importBinaryOption =
      batchOptions !== null
      && batchOptions.importBinary
      && batchOptions.binaryInputFilename !== null
      && batchOptions.binaryInputFilename.length > 0;
    const requestedInputName = importBinaryOption ? batchOptions.binaryInputFilename : fileName;

    let readBinaryModel =
      importBinaryOption
      || SceneBuilder.sceneBuilderHasExtension(requestedInputName, ".bin");

    let fallbackBinaryInputName: string | null = null;
    let inputName = requestedInputName;

    if (
      !readBinaryModel
      && SceneBuilder.sceneBuilderHasExtension(requestedInputName, ".mgf")
      && !SceneBuilder.sceneBuilderIsReadableRegularFile(requestedInputName)
    ) {
      fallbackBinaryInputName = SceneBuilder.sceneBuilderBuildBinaryFallbackPath(requestedInputName);
      if (
        fallbackBinaryInputName !== null
        && SceneBuilder.sceneBuilderIsReadableRegularFile(fallbackBinaryInputName)
      ) {
        readBinaryModel = true;
        inputName = fallbackBinaryInputName;
      }
    }

    // Check whether the file can be opened/read
    if (readBinaryModel && !SceneBuilder.sceneBuilderValidateReadableFile(inputName, "binary model")) {
      return false;
    }

    if (!readBinaryModel && fileName !== null && fileName.length > 0 && fileName.charAt(0) !== "#") {
      if (!SceneBuilder.sceneBuilderValidateReadableFile(fileName, "scene")) {
        return false;
      }
    }

    // Get current directory from the filename
    let currentDirectory = "";
    if (inputName !== null) {
      const slash = inputName.lastIndexOf("/");
      if (slash >= 0) {
        currentDirectory = inputName.substring(0, slash);
      }
    }
    if (currentDirectory.length > 0) {
      // Kept for parity with C++ flow; currently unused.
    }

    // Prepare if errors occur when reading the new scene will abort
    scene.geometryList = null;

    Patch.setNextId(1);
    scene.background = OptionsGroupCore.createBackground();

    // Read the scene: the MGF reader, or a scene build file, gives its calls
    // to the RenderPark scene builder
    process.stderr.write(`Reading the scene from file '${inputName}' ... \n`);
    let last = process.hrtime.bigint();
    let sceneRead = false;

    if (readBinaryModel) {
      sceneRead = MgfSceneBuildReader.read(inputName, mgfSceneBuilder);
    }
    else {
      const exportBuild =
        batchOptions !== null
        && batchOptions.exportBinary
        && batchOptions.binaryOutputFilename !== null
        && batchOptions.binaryOutputFilename.length > 0;
      if (exportBuild) {
        const buildWriter = new MgfSceneBuildWriter();
        const builders = new MgfSceneBuilderPair(mgfSceneBuilder, buildWriter);
        MgfParserLoader.readMgf(fileName, mgfContext, builders);
        process.stderr.write(
          `Exporting the scene build file '${batchOptions.binaryOutputFilename}' ... `
        );
        process.stderr.write(buildWriter.save(batchOptions.binaryOutputFilename) ? "done.\n" : "failed.\n");
      }
      else {
        MgfParserLoader.readMgf(fileName, mgfContext, mgfSceneBuilder);
      }
      sceneRead = true;
    }

    scene.geometryList = sceneRead ? mgfSceneBuilder.getGeometries() : null;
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

    Statistics.instance().reader.numberOfPatches = Statistics.instance().reader.numberOfElements;
    SceneBuilder.sceneBuilderComputeStats(scene);
    const colorSpace = toneMapOptions.getColorSpace();
    toneMapOptions.referenceLuminance =
      5.42
      * (
        (1.0 - colorSpace.spectrumGray(
          Statistics.instance().radiance.averageReflectivity.r,
          Statistics.instance().radiance.averageReflectivity.g,
          Statistics.instance().radiance.averageReflectivity.b
        ))
        * colorSpace.spectrumLuminance(
          Statistics.instance().radiance.estimatedAverageRadiance.r,
          Statistics.instance().radiance.estimatedAverageRadiance.g,
          Statistics.instance().radiance.estimatedAverageRadiance.b
        )
      );

    t = process.hrtime.bigint();
    System.err.printf("%g secs.\n", Number(t - last) / 1_000_000_000.0);
    last = t;

    // Initialize tone mapping
    process.stderr.write("Initializing tone mapping ... ");

    Adaptation.initSceneAdaptation(scene.patchList, toneMapOptions, epsilon);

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
      colorSpace.spectrumGray(Statistics.instance().radiance.totalEmittedPower.r, Statistics.instance().radiance.totalEmittedPower.g, Statistics.instance().radiance.totalEmittedPower.b),
      colorSpace.spectrumGray(Statistics.instance().radiance.estimatedAverageRadiance.r, Statistics.instance().radiance.estimatedAverageRadiance.g, Statistics.instance().radiance.estimatedAverageRadiance.b),
      colorSpace.spectrumGray(Statistics.instance().radiance.averageReflectivity.r, Statistics.instance().radiance.averageReflectivity.g, Statistics.instance().radiance.averageReflectivity.b),
      colorSpace.spectrumGray(Statistics.instance().radiance.maxSelfEmittedRadiance.r, Statistics.instance().radiance.maxSelfEmittedRadiance.g, Statistics.instance().radiance.maxSelfEmittedRadiance.b),
      colorSpace.spectrumGray(Statistics.instance().radiance.maxSelfEmittedPower.r, Statistics.instance().radiance.maxSelfEmittedPower.g, Statistics.instance().radiance.maxSelfEmittedPower.b),
      toneMapOptions.realWorldAdaptionLuminance,
      Statistics.instance().radiance.totalArea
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
    argc: number[],
    argv: string[],
    mgfContext: ParseRuntimeContext,
    mgfSceneBuilder: MgfRpkSceneBuilder,
    radianceMethod: RadianceMethod | null,
    scene: Scene,
    toneMapOptions: ToneMappingContext,
    epsilon: number
  ): void {
    const batchOptions = Batch.batchGetOptions();
    if (
      batchOptions !== null
      && batchOptions.importBinary
      && batchOptions.binaryInputFilename !== null
      && batchOptions.binaryInputFilename.length > 0
    ) {
      if (!SceneBuilder.sceneBuilderReadFile(batchOptions.binaryInputFilename, mgfContext, mgfSceneBuilder, radianceMethod, scene, toneMapOptions, epsilon)) {
        process.exit(1);
      }
      return;
    }

    // All options should have disappeared from argv now
    if (argc !== null && argc.length > 0 && argc[0]! > 1) {
      if (argv[1] !== null && argv[1]!.startsWith("-")) {
        VsdkLogger.reportMessage(null, VsdkLogger.ERROR, "", JavaString.format("Unrecognized option '%s'", argv[1]).toString());
      }
      else if (!SceneBuilder.sceneBuilderReadFile(argv[1]!, mgfContext, mgfSceneBuilder, radianceMethod, scene, toneMapOptions, epsilon)) {
        process.exit(1);
      }
    }
  }
}

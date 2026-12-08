import { OutputStream } from "vitral/dist/java/io/OutputStream";
import { BatchOptions } from "./options/BatchOptions";
import { OptionsGroupBatch } from "./options/OptionsGroupBatch";
import { RpkConfiguration } from "rpk-base/dist/vsdk/toolkit/options/RpkConfiguration";
import { ImageOutputTarget } from "rpk-base/dist/vsdk/toolkit/render/ImageOutputTarget";
import { FileUncompressWrapper } from "rpk-base/dist/vsdk/toolkit/io/wrapper/FileUncompressWrapper";
import { RayTracer } from "rpk-base/dist/vsdk/toolkit/raycasting/common/RayTracer";
import { Canvas } from "rpk-base/dist/vsdk/toolkit/render/Canvas";
import { RadianceImageExporter } from "rpk-base/dist/vsdk/toolkit/render/RadianceImageExporter";
import { RadianceMethod } from "rpk-base/dist/vsdk/toolkit/scene/RadianceMethod";
import { Scene } from "rpk-base/dist/vsdk/toolkit/scene/Scene";
import { ToneMappingContext } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { Raytrace } from "./Raytrace";
import { ColorRgbMutable } from "rpk-base/dist/vsdk/toolkit/common/color/ColorRgbMutable";
import { Element } from "rpk-base/dist/vsdk/toolkit/environment/geometry/elements/Element";
import { GalerkinElement } from "rpk-base/dist/vsdk/toolkit/galerkin/GalerkinElement";
import { GalerkinRadianceMethod } from "rpk-base/dist/vsdk/toolkit/galerkin/GalerkinRadianceMethod";
import { ByteArrayOutputStream } from "vitral/dist/java/io/ByteArrayOutputStream";
import { ColorRgb } from "vitral/dist/vsdk/toolkit/common/color/ColorRgb";
import { Logger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { FilePersistenceElement } from "vitral/dist/vsdk/toolkit/io/FilePersistenceElement";
import { WriterWrl } from "vitral/dist/vsdk/toolkit/io/geometry/vrml/WriterWrl";
import { RadianceModelWrl } from "./RadianceModelWrl";
import { RadianceMethodAlgorithm } from "rpk-base/dist/vsdk/toolkit/scene/RadianceMethodAlgorithm";
import { ToneMap } from "vitral/dist/vsdk/toolkit/common/color/toneMapping/ToneMap";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { VSDK } from "vitral/dist/vsdk/toolkit/common/VSDK";

type ProcessFileCallback = (
  fileName: string,
  outputStream: OutputStream | null,
  isPipe: number,
  scene: Scene,
  radianceMethod: RadianceMethod | null,
  rayTracer: RayTracer | null,
  toneMapOptions: ToneMappingContext,
  renderOptions: RpkConfiguration
) => void;

export class Batch {
  /// The significant digits of the numbers of a saved model, as C's %g
  private static readonly MODEL_SIGNIFICANT_DIGITS = 6;

  private static readonly batchOptions = new BatchOptions();
  private static currentRayTracer: RayTracer | null = null;

  private constructor() {
  }

  public static batchGetOptions(): BatchOptions {
    return Batch.batchOptions;
  }

  public static generalParseOptions(argc: number[], argv: string[]): void {
    OptionsGroupBatch.parse(argc, argv, Batch.batchOptions);
  }

  private static batchRayTraceSaveImage(
    fileName: string,
    outputStream: OutputStream | null,
    isPipe: number,
    scene: Scene,
    radianceMethod: RadianceMethod | null,
    rayTracer: RayTracer | null,
    toneMapOptions: ToneMappingContext,
    renderOptions: RpkConfiguration
  ): void {
    if (radianceMethod !== null || toneMapOptions !== null || renderOptions !== null) {
      // Parameters intentionally unused in C++ implementation.
    }
    Raytrace.rayTraceSaveImage(fileName, outputStream, isPipe, scene, rayTracer);
  }

  /**
  This routine was copied from uit.c, leaving out all interface related things
  */
  private static batchProcessFile(
    fileName: string,
    processFileCallback: ProcessFileCallback,
    scene: Scene,
    radianceMethod: RadianceMethod | null,
    rayTracer: RayTracer | null,
    toneMapOptions: ToneMappingContext,
    renderOptions: RpkConfiguration
  ): void {
    const isPipe = [0];
    const outputStream = FileUncompressWrapper.openOutputStreamCompressWrapper(fileName, isPipe);

    // Call the user supplied procedure to process the file
    processFileCallback(
      fileName,
      outputStream,
      isPipe[0]!,
      scene,
      radianceMethod,
      rayTracer,
      toneMapOptions,
      renderOptions
    );

    FileUncompressWrapper.closeOutputStream(outputStream);
  }

  private static batchSaveRadianceImage(
    fileName: string,
    outputStream: OutputStream | null,
    isPipe: number,
    scene: Scene,
    radianceMethod: RadianceMethod | null,
    rayTracer: RayTracer | null,
    toneMapOptions: ToneMappingContext,
    renderOptions: RpkConfiguration
  ): void {
    if (rayTracer !== null) {
      // Parameter intentionally unused in C++ implementation.
    }

    if (outputStream === null) {
      return;
    }

    Canvas.canvasPushMode();

    const extension = ImageOutputTarget.imageFileExtension(fileName);
    if (extension !== null && extension.substring(0, 6).toLowerCase() === "logluv") {
      process.stdout.write(`Saving LOGLUV image to file '${fileName}' ....... `);
    }
    else {
      process.stdout.write(`Saving RGB image to file '${fileName}' .......... `);
    }

    const t = process.hrtime.bigint();

    RadianceImageExporter.exportImage(
      fileName,
      outputStream,
      isPipe,
      scene,
      radianceMethod as RadianceMethod,
      toneMapOptions,
      renderOptions.isSmoothShading(),
      renderOptions.isBackfaceCulling(),
      VSDK.EPSILON
    );

    process.stdout.write(`${Number(process.hrtime.bigint() - t) / 1_000_000_000.0} secs.\n`);
    Canvas.canvasPullMode();
  }

  /**
  Adds the leaf elements of a Galerkin element hierarchy to the model, in the
  order of Element.traverseAllLeafElements: each leaf is one face, with the
  radiance at its vertices mapped to display colors
  */
  private static addGalerkinLeafFaces(element: Element, toneMapOptions: ToneMappingContext, model: RadianceModelWrl): void {
    const irregularSubElements = element.getIrregularSubElements();
    const regularSubElements = element.getRegularSubElements();

    for (let i = 0; irregularSubElements !== null && i < irregularSubElements.length; i++) {
      Batch.addGalerkinLeafFaces(irregularSubElements[i]!, toneMapOptions, model);
    }

    if (regularSubElements !== null) {
      for (let i = 0; i < 4; i++) {
        Batch.addGalerkinLeafFaces(regularSubElements[i]!, toneMapOptions, model);
      }
    }

    if (irregularSubElements === null && regularSubElements === null) {
      const leaf = element as GalerkinElement;
      const points: Vector3Dd[] = [];
      const radiances: ColorRgbMutable[] = [];
      const colors: ColorRgb[] = [];
      for (let i = 0; i < 8; i++) {
        points.push(new Vector3Dd());
      }
      for (let i = 0; i < 4; i++) {
        radiances.push(new ColorRgbMutable());
        colors.push(new ColorRgb());
      }
      const numberOfVertices = leaf.vertices(points);
      leaf.vertexRadiances(radiances);
      for (let i = 0; i < numberOfVertices; i++) {
        colors[i] = ToneMap.radianceToRgb(radiances[i]!.toImmutable(), toneMapOptions);
      }
      model.addFace(numberOfVertices, points, colors);
    }
  }

  /**
  Saves the model of the radiance method as VRML: only the Galerkin method has
  one, its element hierarchy, which is turned here into a VRML 97 document
  that VITRAL's WriterWrl writes
  */
  private static batchSaveRadianceModel(
    fileName: string,
    outputStream: OutputStream | null,
    isPipe: number,
    scene: Scene,
    radianceMethod: RadianceMethod | null,
    rayTracer: RayTracer | null,
    toneMapOptions: ToneMappingContext,
    renderOptions: RpkConfiguration
  ): void {
    if (isPipe !== 0 || rayTracer !== null) {
      // Parameters intentionally unused in C++ implementation.
    }

    if (outputStream === null) {
      return;
    }

    Canvas.canvasPushMode();
    process.stdout.write(`Saving VRML model to file '${fileName}' ... `);
    const t = process.hrtime.bigint();

    if (radianceMethod !== null
      && radianceMethod.className === RadianceMethodAlgorithm.GALERKIN
      && GalerkinRadianceMethod.galerkinState.topCluster !== null) {
      if (!renderOptions.isSmoothShading()) {
        Logger.reportMessage("Batch", Logger.WARNING, "", "I assume you want a smooth shaded model ...");
      }
      const model = new RadianceModelWrl();
      Batch.addGalerkinLeafFaces(GalerkinRadianceMethod.galerkinState.topCluster, toneMapOptions, model);
      const document = model.toDocument(scene.camera!, renderOptions.isBackfaceCulling(), VSDK.EPSILON);
      // The element closes its stream: the caller's stream gets the bytes
      const text = new ByteArrayOutputStream();
      let written: boolean;
      try {
        const target = new FilePersistenceElement(text);
        try {
          written = WriterWrl.writeDocument(document, target, Batch.MODEL_SIGNIFICANT_DIGITS);
        } finally {
          target.close();
        }
      } catch (_e) {
        written = false;
      }
      try {
        if (written) {
          FilePersistenceElement.writeBytes(outputStream, text.toByteArray(), text.size());
        } else {
          Logger.reportMessage("Batch", Logger.ERROR, "batchSaveRadianceModel", "The VRML model can not be written");
        }
      } catch (e) {
        Logger.reportMessage("Batch", Logger.ERROR, "batchSaveRadianceModel",
          "The VRML model can not be written: " + (e instanceof Error ? e.message : String(e)));
      }
    }

    process.stdout.write(`${Number(process.hrtime.bigint() - t) / 1_000_000_000.0} secs.\n`);
    Canvas.canvasPullMode();
  }

  private static formatFileName(format: string, iterationNumber: number): string {
    if (format === null || format.length === 0) {
      return "";
    }
    try {
      const paddedPattern = /%0(\d+)d/;
      if (paddedPattern.test(format)) {
        return format.replace(paddedPattern, (_m, w) => `${iterationNumber}`.padStart(Number(w), "0"));
      }
      return format.replace(/%d/g, `${iterationNumber}`);
    }
    catch (_e) {
      return format;
    }
  }

  public static batchExecuteRadianceSimulation(
    scene: Scene,
    radianceMethod: RadianceMethod | null,
    rayTracer: RayTracer | null,
    toneMapOptions: ToneMappingContext,
    renderOptions: RpkConfiguration,
    epsilon: number
  ): void {
    if (scene === null || scene.geometryList === null || scene.geometryList.length === 0) {
      process.stdout.write("Empty world? Missing argument to some command line parameter option?\n");
      return;
    }

    Batch.currentRayTracer = rayTracer;

    let startTime = process.hrtime.bigint();
    let wastedSecs = 0.0;

    if (radianceMethod !== null) {
      process.stdout.write(`Doing ${radianceMethod.getRadianceMethodName()} ...\n`);

      // The importance computations render patch IDs during the first step
      Scene.fitCameraClippingPlanes(scene.camera!, scene.geometryList, epsilon);

      let done = false;
      for (
        let iterationNumber = 0;
        iterationNumber < Batch.batchOptions.iterations && !done;
        iterationNumber++
      ) {
        process.stdout.write(
          "-----------------------------------\n"
          + `radiance iteration ${`${iterationNumber}`.padStart(4, "0")}\n`
          + "-----------------------------------\n\n"
        );

        Canvas.canvasPushMode();
        done = radianceMethod.doStep(scene, renderOptions.isBackfaceCulling(), epsilon);
        Canvas.canvasPullMode();

        process.stdout.write(`${radianceMethod.getStats()}`);

        Scene.fitCameraClippingPlanes(scene.camera!, scene.geometryList, epsilon);

        const wastedStart = process.hrtime.bigint();

        // With -save-last-only, the image and the model are saved only
        // after the last iteration (the last one asked for, or the one
        // after which the method is done)
        const lastIteration = done || iterationNumber === Batch.batchOptions.iterations - 1;

        const saveImage = Batch.batchOptions.saveLastOnly !== 0
          ? lastIteration
          : Batch.batchOptions.saveModulo !== 0 && (iterationNumber % Batch.batchOptions.saveModulo) === 0;
        const saveModel = Batch.batchOptions.saveLastOnly === 0 || lastIteration;

        if (
          saveImage
          && Batch.batchOptions.radianceImageFileNameFormat !== null
          && Batch.batchOptions.radianceImageFileNameFormat.length > 0
        ) {
          const fileName = Batch.formatFileName(Batch.batchOptions.radianceImageFileNameFormat, iterationNumber);
          Batch.batchProcessFile(
            fileName,
            Batch.batchSaveRadianceImage,
            scene,
            radianceMethod,
            rayTracer,
            toneMapOptions,
            renderOptions
          );
        }

        if (
          saveModel
          && Batch.batchOptions.radianceModelFileNameFormat !== null
          && Batch.batchOptions.radianceModelFileNameFormat.length > 0
        ) {
          const fileName = Batch.formatFileName(Batch.batchOptions.radianceModelFileNameFormat, iterationNumber);
          Batch.batchProcessFile(
            fileName,
            Batch.batchSaveRadianceModel,
            scene,
            radianceMethod,
            rayTracer,
            toneMapOptions,
            renderOptions
          );
        }

        wastedSecs += Number(wastedStart - process.hrtime.bigint()) / 1_000_000_000.0;
      }
    }
    else {
      process.stdout.write("(No world-space radiance computations are being done)\n");
    }

    if (Batch.batchOptions.timings !== 0) {
      process.stdout.write(
        `Radiance total time ${Number(process.hrtime.bigint() - startTime) / 1_000_000_000.0 - wastedSecs} secs.\n`
      );
    }

    if (Batch.currentRayTracer !== null) {
      process.stdout.write(`Doing ${Batch.currentRayTracer.getName()} ...\n`);

      startTime = process.hrtime.bigint();
      Raytrace.rayTraceExecute(
        null,
        null,
        0,
        scene,
        radianceMethod as RadianceMethod,
        Batch.currentRayTracer,
        toneMapOptions,
        renderOptions, epsilon
      );

      if (Batch.batchOptions.timings !== 0) {
        process.stdout.write(
          `Raytracing total time ${Number(process.hrtime.bigint() - startTime) / 1_000_000_000.0} secs.\n`
        );
      }

      Batch.batchProcessFile(
        Batch.batchOptions.raytracingImageFileName,
        Batch.batchRayTraceSaveImage,
        scene,
        radianceMethod,
        Batch.currentRayTracer,
        toneMapOptions,
        renderOptions
      );
    }
    else {
      process.stdout.write("(No pixel-based radiance computations are being done)\n");
    }

    process.stdout.write("Computations finished.\n");
    Batch.currentRayTracer = null;
  }
}

import { CommandLineParseResult } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParseResult";
import { CommandLineParser } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParser";
import { BatchOutputOptions } from "./BatchOutputOptions";
import { BidirectionalPathTracingOptions } from "./BidirectionalPathTracingOptions";
import { CameraOptions } from "./CameraOptions";
import { GalerkinOptions } from "./GalerkinOptions";
import { GeneralOptions } from "./GeneralOptions";
import { PhotonMapOptions } from "./PhotonMapOptions";
import { RandomWalkOptions } from "./RandomWalkOptions";
import { RayMattingOptions } from "./RayMattingOptions";
import { RenderOptions } from "./RenderOptions";
import { StochasticJacobiOptions } from "./StochasticJacobiOptions";
import { StochasticRaytracingOptions } from "./StochasticRaytracingOptions";
import { ToneMapOptions } from "./ToneMapOptions";

/**
The command line of rpk: its parser and option groups, and the result of
the parse.

The TypeScript build is the C++ build with raytracing and without OpenGL:
it has no window options.
*/
export class RpkCommandLine {
  private static readonly DESCRIPTION =
    "Computes the global illumination of an MGF scene with a radiance (world space) method, optionally followed "
    + "by a pixel-based raytracing method, and writes the images and models that the batch options ask for.";

  private readonly parser: CommandLineParser;
  private readonly general: GeneralOptions;
  private readonly camera: CameraOptions;
  private readonly render: RenderOptions;
  private readonly toneMap: ToneMapOptions;
  private readonly batch: BatchOutputOptions;
  private readonly galerkin: GalerkinOptions;
  private readonly stochasticJacobi: StochasticJacobiOptions;
  private readonly randomWalk: RandomWalkOptions;
  private readonly photonMap: PhotonMapOptions;
  private readonly rayMatting: RayMattingOptions;
  private readonly stochasticRaytracing: StochasticRaytracingOptions;
  private readonly bidirectionalPathTracing: BidirectionalPathTracingOptions;
  private result: CommandLineParseResult;

  public constructor() {
    this.parser = new CommandLineParser("rpk", "[options] SCENE.mgf");
    this.general = new GeneralOptions();
    this.camera = new CameraOptions();
    this.render = new RenderOptions();
    this.toneMap = new ToneMapOptions();
    this.batch = new BatchOutputOptions();
    this.galerkin = new GalerkinOptions(this.general.getRadianceMethodOption(), GeneralOptions.GALERKIN);
    this.stochasticJacobi = new StochasticJacobiOptions(
      this.general.getRadianceMethodOption(),
      GeneralOptions.STOCHASTIC_JACOBI);
    this.randomWalk = new RandomWalkOptions(this.general.getRadianceMethodOption(), GeneralOptions.RANDOM_WALK);
    this.photonMap = new PhotonMapOptions(this.general.getRadianceMethodOption(), GeneralOptions.PHOTON_MAP);
    this.rayMatting = new RayMattingOptions(this.general.getRaytracingMethodOption(), GeneralOptions.RAY_MATTING);
    this.stochasticRaytracing = new StochasticRaytracingOptions(
      this.general.getRaytracingMethodOption(),
      GeneralOptions.STOCHASTIC_RAYTRACING);
    this.bidirectionalPathTracing = new BidirectionalPathTracingOptions(
      this.general.getRaytracingMethodOption(),
      GeneralOptions.BIDIRECTIONAL_PATH_TRACING);
    this.result = new CommandLineParseResult();

    this.parser.setDescription(RpkCommandLine.DESCRIPTION);
    this.parser.setOperandCount(1, 1);
    this.parser.enablePrintConfiguration();
    this.parser.addGroup(this.general);
    this.parser.addGroup(this.camera);
    this.parser.addGroup(this.render);
    this.parser.addGroup(this.toneMap);
    this.parser.addGroup(this.batch);
    this.parser.addGroup(this.galerkin);
    this.parser.addGroup(this.stochasticJacobi);
    this.parser.addGroup(this.randomWalk);
    this.parser.addGroup(this.photonMap);
    this.parser.addGroup(this.rayMatting);
    this.parser.addGroup(this.stochasticRaytracing);
    this.parser.addGroup(this.bidirectionalPathTracing);
  }

  /**
  The checks that need more than one option
  */
  private checkValues(epsilon: number): void {
    const diagnostics = this.result.getDiagnostics();
    const cameraProblem = this.camera.checkView(epsilon);
    if (cameraProblem.length > 0) {
      diagnostics.addError(cameraProblem);
    }
    const expressionProblem = this.bidirectionalPathTracing.checkExpressions();
    if (expressionProblem.length > 0) {
      diagnostics.addError(expressionProblem);
    }
    if (diagnostics.hasErrors()) {
      this.result.setStatus(CommandLineParseResult.ERROR_FOUND);
    }
  }

  /**
  Parses `argv` (with the program name at 0), checks the values and
  reports the outcome (`CommandLineParser.reportOutcome`)
  @return the exit code of the program when it must end (help, printed
  configuration or error); null when it goes on
  */
  public parse(argv: readonly string[], epsilon: number): number | null {
    this.result = this.parser.parseArgv(argv);
    if (this.result.getStatus() !== CommandLineParseResult.HELP_REQUESTED) {
      this.checkValues(epsilon);
    }
    return CommandLineParser.reportOutcome(this.parser, this.result);
  }

  public getSceneFile(): string {
    return this.result.getOperand(0);
  }

  public getGeneralOptions(): GeneralOptions {
    return this.general;
  }

  public getCameraOptions(): CameraOptions {
    return this.camera;
  }

  public getRenderOptions(): RenderOptions {
    return this.render;
  }

  public getToneMapOptions(): ToneMapOptions {
    return this.toneMap;
  }

  public getBatchOptions(): BatchOutputOptions {
    return this.batch;
  }

  public getGalerkinOptions(): GalerkinOptions {
    return this.galerkin;
  }

  public getStochasticJacobiOptions(): StochasticJacobiOptions {
    return this.stochasticJacobi;
  }

  public getRandomWalkOptions(): RandomWalkOptions {
    return this.randomWalk;
  }

  public getPhotonMapOptions(): PhotonMapOptions {
    return this.photonMap;
  }

  public getRayMattingOptions(): RayMattingOptions {
    return this.rayMatting;
  }

  public getStochasticRaytracingOptions(): StochasticRaytracingOptions {
    return this.stochasticRaytracing;
  }

  public getBidirectionalPathTracingOptions(): BidirectionalPathTracingOptions {
    return this.bidirectionalPathTracing;
  }
}

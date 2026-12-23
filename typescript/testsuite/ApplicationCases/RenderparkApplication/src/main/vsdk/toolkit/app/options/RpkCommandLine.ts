import { CommandLineParseResult } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParseResult";
import { CommandLineParser } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParser";
import { BatchOutputOptions } from "./BatchOutputOptions";
import { BidirectionalPathTracingOptions } from "./BidirectionalPathTracingOptions";
import { CameraOptions } from "./CameraOptions";
import { DiscontinuityMeshingConfiguration } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/DiscontinuityMeshingConfiguration";
import { DiscontinuityMeshingOptions } from "./DiscontinuityMeshingOptions";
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
  private readonly generalOptions: GeneralOptions;
  private readonly cameraOptions: CameraOptions;
  private readonly renderOptions: RenderOptions;
  private readonly toneMapOptions: ToneMapOptions;
  private readonly batchOptions: BatchOutputOptions;
  private readonly galerkinOptions: GalerkinOptions;
  private readonly discontinuityMeshingOptions: DiscontinuityMeshingOptions;
  private readonly stochasticJacobiOptions: StochasticJacobiOptions;
  private readonly randomWalkOptions: RandomWalkOptions;
  private readonly photonMapOptions: PhotonMapOptions;
  private readonly rayMattingOptions: RayMattingOptions;
  private readonly stochasticRaytracingOptions: StochasticRaytracingOptions;
  private readonly bidirectionalPathTracingOptions: BidirectionalPathTracingOptions;
  private result: CommandLineParseResult;

  public constructor() {
    this.parser = new CommandLineParser("rpk", "[options] SCENE.mgf");
    this.generalOptions = new GeneralOptions();
    this.cameraOptions = new CameraOptions();
    this.renderOptions = new RenderOptions();
    this.toneMapOptions = new ToneMapOptions();
    this.batchOptions = new BatchOutputOptions();
    this.galerkinOptions = new GalerkinOptions(this.generalOptions.getRadianceMethodOption(), GeneralOptions.GALERKIN);
    this.discontinuityMeshingOptions = new DiscontinuityMeshingOptions(
      this.generalOptions.getRadianceMethodOption(),
      GeneralOptions.DISCONTINUITY_MESHING,
      new DiscontinuityMeshingConfiguration());
    this.stochasticJacobiOptions = new StochasticJacobiOptions(
      this.generalOptions.getRadianceMethodOption(),
      GeneralOptions.STOCHASTIC_JACOBI);
    this.randomWalkOptions = new RandomWalkOptions(this.generalOptions.getRadianceMethodOption(), GeneralOptions.RANDOM_WALK);
    this.photonMapOptions = new PhotonMapOptions(this.generalOptions.getRadianceMethodOption(), GeneralOptions.PHOTON_MAP);
    this.rayMattingOptions = new RayMattingOptions(this.generalOptions.getRaytracingMethodOption(), GeneralOptions.RAY_MATTING);
    this.stochasticRaytracingOptions = new StochasticRaytracingOptions(
      this.generalOptions.getRaytracingMethodOption(),
      GeneralOptions.STOCHASTIC_RAYTRACING);
    this.bidirectionalPathTracingOptions = new BidirectionalPathTracingOptions(
      this.generalOptions.getRaytracingMethodOption(),
      GeneralOptions.BIDIRECTIONAL_PATH_TRACING);
    this.result = new CommandLineParseResult();

    this.parser.setDescription(RpkCommandLine.DESCRIPTION);
    this.parser.setOperandCount(1, 1);
    this.parser.enablePrintConfiguration();
    this.parser.addGroup(this.generalOptions);
    this.parser.addGroup(this.cameraOptions);
    this.parser.addGroup(this.renderOptions);
    this.parser.addGroup(this.toneMapOptions);
    this.parser.addGroup(this.batchOptions);
    this.parser.addGroup(this.galerkinOptions);
    this.parser.addGroup(this.discontinuityMeshingOptions);
    this.parser.addGroup(this.stochasticJacobiOptions);
    this.parser.addGroup(this.randomWalkOptions);
    this.parser.addGroup(this.photonMapOptions);
    this.parser.addGroup(this.rayMattingOptions);
    this.parser.addGroup(this.stochasticRaytracingOptions);
    this.parser.addGroup(this.bidirectionalPathTracingOptions);
  }

  /**
  The checks that need more than one option
  */
  private checkValues(epsilon: number): void {
    const diagnostics = this.result.getDiagnostics();
    const cameraProblem = this.cameraOptions.checkView(epsilon);
    if (cameraProblem.length > 0) {
      diagnostics.addError(cameraProblem);
    }
    const expressionProblem = this.bidirectionalPathTracingOptions.checkExpressions();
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
    return this.generalOptions;
  }

  public getCameraOptions(): CameraOptions {
    return this.cameraOptions;
  }

  public getRenderOptions(): RenderOptions {
    return this.renderOptions;
  }

  public getToneMapOptions(): ToneMapOptions {
    return this.toneMapOptions;
  }

  public getBatchOptions(): BatchOutputOptions {
    return this.batchOptions;
  }

  public getGalerkinOptions(): GalerkinOptions {
    return this.galerkinOptions;
  }

  public getDiscontinuityMeshingOptions(): DiscontinuityMeshingOptions {
    return this.discontinuityMeshingOptions;
  }

  public getStochasticJacobiOptions(): StochasticJacobiOptions {
    return this.stochasticJacobiOptions;
  }

  public getRandomWalkOptions(): RandomWalkOptions {
    return this.randomWalkOptions;
  }

  public getPhotonMapOptions(): PhotonMapOptions {
    return this.photonMapOptions;
  }

  public getRayMattingOptions(): RayMattingOptions {
    return this.rayMattingOptions;
  }

  public getStochasticRaytracingOptions(): StochasticRaytracingOptions {
    return this.stochasticRaytracingOptions;
  }

  public getBidirectionalPathTracingOptions(): BidirectionalPathTracingOptions {
    return this.bidirectionalPathTracingOptions;
  }
}

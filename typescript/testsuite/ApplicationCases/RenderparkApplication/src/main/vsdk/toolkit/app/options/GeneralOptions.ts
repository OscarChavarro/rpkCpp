import { ChoiceOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ChoiceOption";
import { ColorRgbOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ColorRgbOption";
import { CommandLineChoice } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineChoice";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import { FlagOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FlagOption";
import { IntegerOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/IntegerOption";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { RpkBackground } from "rpk-base/dist/vsdk/toolkit/scene/RpkBackground";
import { ConstantColorBackground } from "rpk-base/dist/vsdk/toolkit/scene/builder/ConstantColorBackground";
import { SceneAccelerationMethod } from "rpk-base/dist/vsdk/toolkit/scene/SceneAccelerationMethod";

/**
The options that are not of one radiance or raytracing method: image size,
scene reading, the methods, threads and background.

The TypeScript build has raytracing and no OpenGL: it registers the options
of the C++ build with RAYTRACING_ENABLED and without OPEN_GL_ENABLED (no
--visual-debugger).
*/
export class GeneralOptions extends CommandLineOptionGroup {
  // Values of --radiance-method (C++ enumeration RadianceMethodChoice)
  public static readonly GALERKIN = 0;
  public static readonly STOCHASTIC_JACOBI = 1;
  public static readonly RANDOM_WALK = 2;
  public static readonly PHOTON_MAP = 3;
  public static readonly DISCONTINUITY_MESHING = 4;

  // Values of --raytracing-method (C++ enumeration RaytracingMethodChoice)
  public static readonly NO_RAYTRACING = 0;
  public static readonly RAY_CASTING = 1;
  public static readonly RAY_MATTING = 2;
  public static readonly STOCHASTIC_RAYTRACING = 3;
  public static readonly BIDIRECTIONAL_PATH_TRACING = 4;

  private static readonly RADIANCE_METHODS: readonly CommandLineChoice[] = [
    new CommandLineChoice("galerkin", GeneralOptions.GALERKIN, "Galerkin radiosity"),
    new CommandLineChoice(
      "discontinuity-meshing",
      GeneralOptions.DISCONTINUITY_MESHING,
      "Hierarchical radiosity with discontinuity meshing"),
    new CommandLineChoice("stochastic-jacobi", GeneralOptions.STOCHASTIC_JACOBI, "Stochastic Jacobi radiosity"),
    new CommandLineChoice("random-walk", GeneralOptions.RANDOM_WALK, "Random walk radiosity"),
    new CommandLineChoice("photon-map", GeneralOptions.PHOTON_MAP, "Photon map"),
  ];

  // The names in the second column of the comments are the ones of Raytrace.rayTraceCreate
  private static readonly RAYTRACING_METHODS: readonly CommandLineChoice[] = [
    new CommandLineChoice("none", GeneralOptions.NO_RAYTRACING, "No pixel-based radiance computation"),
    new CommandLineChoice("ray-casting", GeneralOptions.RAY_CASTING, "Ray casting of the radiance solution"),
    new CommandLineChoice("ray-matting", GeneralOptions.RAY_MATTING, "Ray matting"),
    new CommandLineChoice(
      "stochastic-raytracing",
      GeneralOptions.STOCHASTIC_RAYTRACING,
      "Stochastic raytracing and final gathers"),
    new CommandLineChoice(
      "bidirectional-path-tracing",
      GeneralOptions.BIDIRECTIONAL_PATH_TRACING,
      "Bidirectional path tracing"),
  ];

  private static readonly THREADS_DESCRIPTION = "Threads of --galerkin-iteration-method parallel-jacobi and "
    + "of --radiance-method discontinuity-meshing (0: one per processor) and of the final pass of --raytracing-method stochastic-raytracing over a random walk "
    + "solution (0 or 1: none).";

  private static readonly SCENE_ACCELERATIONS: readonly CommandLineChoice[] = [
    new CommandLineChoice(
      "wald2007",
      SceneAccelerationMethod.WALD2007_ACCELERATION,
      "Binned SAH bounding volume hierarchy"),
    new CommandLineChoice("voxel", SceneAccelerationMethod.VOXEL_ACCELERATION, "RenderPark's voxel grid"),
    new CommandLineChoice(
      "bruteforce",
      SceneAccelerationMethod.BRUTE_FORCE_ACCELERATION,
      "No spatial index: every patch is tested"),
  ];

  private readonly width: IntegerOption;
  private readonly height: IntegerOption;
  private readonly lightQuarterCircleDivs: IntegerOption;
  private readonly reflectorQuarterCircleDivs: IntegerOption;
  private readonly forceOneSided: FlagOption;
  private readonly monochrome: FlagOption;
  private readonly sceneAcceleration: ChoiceOption;
  private readonly backgroundColor: ColorRgbOption;
  private readonly threads: IntegerOption;
  private readonly radianceMethodOption: ChoiceOption;
  private readonly raytracingMethodOption: ChoiceOption;

  public constructor() {
    super("general", "General options");
    this.width = new IntegerOption("width", "N", "Width of the images, in pixels.", 1920);
    this.height = new IntegerOption("height", "N", "Height of the images, in pixels.", 1080);
    this.lightQuarterCircleDivs = new IntegerOption("quarter-circle-divisions-lights", "N",
      "Segments of a quarter circle when the MGF curved surfaces of emitting materials (lights) are " +
      "tessellated. With other divisions than the reflectors' ones, a light keeps the power it has with " +
      "those.", 4);
    this.reflectorQuarterCircleDivs = new IntegerOption("quarter-circle-divisions-reflectors", "N",
      "Segments of a quarter circle when the MGF curved surfaces of the other materials (reflectors) are " +
      "tessellated.", 4);
    this.forceOneSided = new FlagOption("force-one-sided", "Take every MGF surface as one-sided.", true, true);
    this.monochrome = new FlagOption("monochrome", "Convert the colors of the MGF materials to gray.", false, false);
    this.sceneAcceleration = new ChoiceOption("scene-acceleration", "METHOD",
      "Spatial index of the ray queries against the scene.", GeneralOptions.SCENE_ACCELERATIONS,
      SceneAccelerationMethod.WALD2007_ACCELERATION);
    this.backgroundColor = new ColorRgbOption("background-color", "R G B", "Color of a uniform background; "
      + "without it there is no background.");
    this.threads = new IntegerOption("threads", "N", GeneralOptions.THREADS_DESCRIPTION, 0);
    this.radianceMethodOption = new ChoiceOption("radiance-method", "METHOD",
      "Method of the radiance (world space) solution.", GeneralOptions.RADIANCE_METHODS, GeneralOptions.GALERKIN);
    this.raytracingMethodOption = new ChoiceOption("raytracing-method", "METHOD",
      "Method of the pixel-based radiance computation.", GeneralOptions.RAYTRACING_METHODS,
      GeneralOptions.NO_RAYTRACING);

    this.width.setMinimum(1);
    this.height.setMinimum(1);
    this.lightQuarterCircleDivs.setMinimum(1);
    this.reflectorQuarterCircleDivs.setMinimum(1);
    this.backgroundColor.setRange(0.0, 1.0);
    this.threads.setMinimum(0);
    this.radianceMethodOption.setRequired();
    this.addOption(this.width);
    this.addOption(this.height);
    this.addOption(this.lightQuarterCircleDivs);
    this.addOption(this.reflectorQuarterCircleDivs);
    this.addOption(this.forceOneSided);
    this.addOption(this.monochrome);
    this.addOption(this.sceneAcceleration);
    this.addOption(this.backgroundColor);
    this.addOption(this.threads);
    this.addOption(this.radianceMethodOption);
    this.addOption(this.raytracingMethodOption);
  }

  public getWidth(): number {
    return this.width.getValue();
  }

  public getHeight(): number {
    return this.height.getValue();
  }

  public getLightQuarterCircleDivs(): number {
    return this.lightQuarterCircleDivs.getValue();
  }

  public getReflectorQuarterCircleDivs(): number {
    return this.reflectorQuarterCircleDivs.getValue();
  }

  public isForceOneSided(): boolean {
    return this.forceOneSided.getValue();
  }

  public isMonochrome(): boolean {
    return this.monochrome.getValue();
  }

  public getSceneAcceleration(): SceneAccelerationMethod {
    return this.sceneAcceleration.getValue() as SceneAccelerationMethod;
  }

  /**
  The background of --background-color, or null without it
  */
  public createBackground(): RpkBackground | null {
    if (!this.backgroundColor.hasValue()) {
      return null;
    }
    return new ConstantColorBackground(new ColorRgbMutable(this.backgroundColor.getValue()));
  }

  public getThreads(): number {
    return this.threads.getValue();
  }

  public getRadianceMethod(): number {
    return this.radianceMethodOption.getValue();
  }

  public getRaytracingMethod(): number {
    return this.raytracingMethodOption.getValue();
  }

  /**
  The name of the raytracer for `Raytrace.rayTraceCreate`
  ("none", "RayCasting", "RayMatting", "StochasticRaytracing",
  "BidirectionalPathTracing")
  */
  public getRaytracerName(): string {
    switch (this.getRaytracingMethod()) {
      case GeneralOptions.RAY_CASTING:
        return "RayCasting";
      case GeneralOptions.RAY_MATTING:
        return "RayMatting";
      case GeneralOptions.STOCHASTIC_RAYTRACING:
        return "StochasticRaytracing";
      case GeneralOptions.BIDIRECTIONAL_PATH_TRACING:
        return "BidirectionalPathTracing";
      default:
        return "none";
    }
  }

  public getRadianceMethodOption(): ChoiceOption {
    return this.radianceMethodOption;
  }

  public getRaytracingMethodOption(): ChoiceOption {
    return this.raytracingMethodOption;
  }
}

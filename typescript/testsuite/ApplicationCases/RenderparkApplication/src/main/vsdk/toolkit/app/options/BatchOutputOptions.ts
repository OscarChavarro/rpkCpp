import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import { FileOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FileOption";
import { FlagOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FlagOption";
import { IntegerOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/IntegerOption";
import { StringOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/StringOption";

/**
Iterations of the radiance method and the files written in batch mode
*/
export class BatchOutputOptions extends CommandLineOptionGroup {
  private readonly iterations: IntegerOption;
  private readonly radianceImageOutput: StringOption;
  private readonly radianceModelOutput: StringOption;
  private readonly raytracingImageOutput: FileOption;
  private readonly saveEvery: IntegerOption;
  private readonly saveLastOnly: FlagOption;
  private readonly timings: FlagOption;

  public constructor() {
    super("batch", "Batch options");
    this.iterations = new IntegerOption("iterations", "N", "Iterations of the radiance method.", 1);
    this.radianceImageOutput = new StringOption("radiance-image-output", "FORMAT", "Image file of the radiance "
      + "solution, a printf format that may take the iteration number (%d).", null);
    this.radianceModelOutput = new StringOption("radiance-model-output", "FORMAT", "VRML model file of the "
      + "radiance solution, a printf format that may take the iteration number (%d).", null);
    this.raytracingImageOutput = new FileOption("raytracing-image-output", "Image file of the raytracing method, "
      + "written after the last iteration.", null);
    this.saveEvery = new IntegerOption("save-every", "N",
      "Write the radiance image every N iterations (the model at every one).", 10);
    this.saveLastOnly = new FlagOption("save-last-only",
      "Write the radiance image and model only after the last iteration.", false, false);
    this.timings = new FlagOption("timings", "Print the time of each iteration and of the raytracing.", false, false);
    this.iterations.setMinimum(0);
    this.saveEvery.setMinimum(1);
    this.addOption(this.iterations);
    this.addOption(this.radianceImageOutput);
    this.addOption(this.radianceModelOutput);
    this.addOption(this.raytracingImageOutput);
    this.addOption(this.saveEvery);
    this.addOption(this.saveLastOnly);
    this.addOption(this.timings);
  }

  public getIterations(): number {
    return this.iterations.getValue();
  }

  /**
  The printf format of the radiance image file; empty: no image
  */
  public getRadianceImageOutput(): string {
    return this.radianceImageOutput.getValue();
  }

  /**
  The printf format of the radiance model file; empty: no model
  */
  public getRadianceModelOutput(): string {
    return this.radianceModelOutput.getValue();
  }

  /**
  The raytracing image file; empty: no image
  */
  public getRaytracingImageOutput(): string {
    return this.raytracingImageOutput.getValue();
  }

  public getSaveEvery(): number {
    return this.saveEvery.getValue();
  }

  public isSaveLastOnly(): boolean {
    return this.saveLastOnly.getValue();
  }

  public isTimingsEnabled(): boolean {
    return this.timings.getValue();
  }
}

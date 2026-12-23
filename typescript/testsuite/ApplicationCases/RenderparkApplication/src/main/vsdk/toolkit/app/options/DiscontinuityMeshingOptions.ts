import { ChoiceOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ChoiceOption";
import { CommandLineChoice } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineChoice";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import { DoubleOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/DoubleOption";
import { FileOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FileOption";
import { IntegerOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/IntegerOption";
import { DiscontinuityMeshingConfiguration } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/DiscontinuityMeshingConfiguration";

/**
The options of --radiance-method discontinuity-meshing
*/
export class DiscontinuityMeshingOptions extends CommandLineOptionGroup {
  private static readonly DISCONTINUITY_MODES: readonly CommandLineChoice[] = [
    new CommandLineChoice(
      "none",
      DiscontinuityMeshingConfiguration.DiscontinuityMode.NO_DISCONTINUITIES,
      "Bisection only"),
    new CommandLineChoice(
      "d0",
      DiscontinuityMeshingConfiguration.DiscontinuityMode.CONTACT_DISCONTINUITIES,
      "Contact lines only"),
    new CommandLineChoice(
      "events",
      DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES,
      "Contact lines and the EV and VE events of the sources"),
  ];

  private static readonly LOCAL_PASSES: readonly CommandLineChoice[] = [
    new CommandLineChoice(
      "none",
      DiscontinuityMeshingConfiguration.LocalPass.NO_LOCAL_PASS,
      "No local pass: the radiance of the elements"),
    new CommandLineChoice(
      "delaunay",
      DiscontinuityMeshingConfiguration.LocalPass.DELAUNAY_LOCAL_PASS,
      "Constrained Delaunay triangulation"),
    new CommandLineChoice(
      "conforming",
      DiscontinuityMeshingConfiguration.LocalPass.CONFORMING_LOCAL_PASS,
      "Conforming Delaunay triangulation"),
    new CommandLineChoice(
      "refined",
      DiscontinuityMeshingConfiguration.LocalPass.REFINED_LOCAL_PASS,
      "Delaunay refinement"),
  ];

  private static readonly SHADINGS: readonly CommandLineChoice[] = [
    new CommandLineChoice(
      "a",
      DiscontinuityMeshingConfiguration.Shading.SHADING_A,
      "Radiance of the elements at the nodes"),
    new CommandLineChoice(
      "b",
      DiscontinuityMeshingConfiguration.Shading.SHADING_B,
      "Point form factors to the sources of the links, times their visible fractions"),
    new CommandLineChoice(
      "d",
      DiscontinuityMeshingConfiguration.Shading.SHADING_D,
      "As b, with the visibility of the discontinuity sources sampled at the nodes"),
  ];

  private readonly linkErrorThreshold: DoubleOption;
  private readonly minimumElementArea: DoubleOption;
  private readonly discontinuities: ChoiceOption;
  private readonly localPass: ChoiceOption;
  private readonly shading: ChoiceOption;
  private readonly sourceLevels: IntegerOption;
  private readonly segmentsOutput: FileOption;
  private readonly elementsOutput: FileOption;
  private readonly memoryLimit: DoubleOption;

  /**
  @param radianceMethod the option that selects the radiance method
  @param discontinuityMeshingValue its value for the discontinuity meshing method
  @param defaults the configuration whose values are the defaults of the options
  */
  public constructor(
    radianceMethod: ChoiceOption,
    discontinuityMeshingValue: number,
    defaults: DiscontinuityMeshingConfiguration,
  ) {
    super("discontinuity-meshing", "Discontinuity meshing radiosity options");
    this.linkErrorThreshold = new DoubleOption("discontinuity-meshing-link-error-threshold", "F",
      "Error threshold of the links, relative to the largest self-emitted power of a patch.",
      defaults.getLinkErrorThreshold());
    this.minimumElementArea = new DoubleOption("discontinuity-meshing-min-element-area", "F",
      "Area of the smallest element that may be split, relative to the total area.",
      defaults.getMinimumElementArea());
    this.discontinuities = new ChoiceOption("discontinuity-meshing-discontinuities", "MODE",
      "Discontinuities located and followed by the element splits.", DiscontinuityMeshingOptions.DISCONTINUITY_MODES,
      defaults.getDiscontinuities());
    this.localPass = new ChoiceOption("discontinuity-meshing-local-pass", "METHOD",
      "Triangulation of the local pass, that interpolates the radiance with smooth shading.",
      DiscontinuityMeshingOptions.LOCAL_PASSES, defaults.getLocalPass());
    this.shading = new ChoiceOption("discontinuity-meshing-shading", "METHOD",
      "Radiance at the nodes of the local pass.", DiscontinuityMeshingOptions.SHADINGS, defaults.getShading());
    this.sourceLevels = new IntegerOption("discontinuity-meshing-source-levels", "N",
      "The sources up to this level cast discontinuities: 1, the emitters; 2, also the patches they light "
      + "directly; and so on.", defaults.getSourceLevels());
    this.segmentsOutput = new FileOption("discontinuity-meshing-segments-output",
      "Text file of the discontinuity segments of every patch, written after the location.",
      defaults.getSegmentsOutput());
    this.elementsOutput = new FileOption("discontinuity-meshing-elements-output",
      "Text file of the leaf elements of every patch and their radiance, written after every iteration.",
      defaults.getElementsOutput());
    this.memoryLimit = new DoubleOption("discontinuity-meshing-memory-limit", "GIB",
      "Resident memory of the process, in GiB, beyond which the solve stops with an error (exit status 3); "
      + "0: half of the physical memory.", defaults.getMemoryLimit());

    this.linkErrorThreshold.setMinimum(0.0);
    this.minimumElementArea.setMinimum(0.0);
    this.sourceLevels.setMinimum(1);
    this.memoryLimit.setMinimum(0.0);
    this.addOption(this.linkErrorThreshold);
    this.addOption(this.minimumElementArea);
    this.addOption(this.discontinuities);
    this.addOption(this.sourceLevels);
    this.addOption(this.localPass);
    this.addOption(this.shading);
    this.addOption(this.segmentsOutput);
    this.addOption(this.elementsOutput);
    this.addOption(this.memoryLimit);
    this.setRequirement(radianceMethod, discontinuityMeshingValue);
  }

  /**
  The configuration of the options given
  @param numberOfThreads the value of --threads
  */
  public createConfiguration(numberOfThreads: number): DiscontinuityMeshingConfiguration {
    return new DiscontinuityMeshingConfiguration(
      numberOfThreads,
      this.linkErrorThreshold.getValue(),
      this.minimumElementArea.getValue(),
      this.discontinuities.getValue() as DiscontinuityMeshingConfiguration.DiscontinuityMode,
      this.sourceLevels.getValue(),
      this.localPass.getValue() as DiscontinuityMeshingConfiguration.LocalPass,
      this.shading.getValue() as DiscontinuityMeshingConfiguration.Shading,
      this.segmentsOutput.getValue(),
      this.elementsOutput.getValue(),
      this.memoryLimit.getValue());
  }
}

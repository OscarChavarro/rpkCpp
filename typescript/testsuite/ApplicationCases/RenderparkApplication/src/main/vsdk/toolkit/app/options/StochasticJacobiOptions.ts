import { ChoiceOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ChoiceOption";
import { CommandLineChoice } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineChoice";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import { DoubleOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/DoubleOption";
import { FlagOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FlagOption";
import { IntegerOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/IntegerOption";
import { ElementHierarchyState } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState";
import { HierarchyClusteringMode } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/HierarchyClusteringMode";
import { Sampler4DSequence } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/Sampler4DSequence";
import { StochasticRaytracingApproximation } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracingApproximation";
import { StochasticRelaxation } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation";
import { WhatToShow } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/WhatToShow";

/**
The options of --radiance-method stochastic-jacobi
*/
export class StochasticJacobiOptions extends CommandLineOptionGroup {
  private static readonly SEQUENCES: readonly CommandLineChoice[] = [
    new CommandLineChoice("pseudo-random", Sampler4DSequence.RANDOM, "drand48 pseudo-random numbers"),
    new CommandLineChoice("halton", Sampler4DSequence.HALTON, "Halton quasi-random sequence"),
    new CommandLineChoice("niederreiter", Sampler4DSequence.NIEDERREITER, "Niederreiter quasi-random sequence"),
  ];

  private static readonly APPROXIMATIONS: readonly CommandLineChoice[] = [
    new CommandLineChoice("constant", StochasticRaytracingApproximation.CONSTANT, "Constant radiance"),
    new CommandLineChoice("linear", StochasticRaytracingApproximation.LINEAR, "Linear radiance"),
    new CommandLineChoice("bilinear", StochasticRaytracingApproximation.BI_LINEAR, "Bilinear radiance"),
    new CommandLineChoice("quadratic", StochasticRaytracingApproximation.QUADRATIC, "Quadratic radiance"),
    new CommandLineChoice("cubic", StochasticRaytracingApproximation.CUBIC, "Cubic radiance"),
  ];

  private static readonly CLUSTERING_MODES: readonly CommandLineChoice[] = [
    new CommandLineChoice("none", HierarchyClusteringMode.NO_CLUSTERING, "No clusters"),
    new CommandLineChoice("isotropic", HierarchyClusteringMode.ISOTROPIC_CLUSTERING, "Isotropic clusters"),
    new CommandLineChoice("oriented", HierarchyClusteringMode.ORIENTED_CLUSTERING, "Oriented clusters"),
  ];

  private static readonly DISPLAYS: readonly CommandLineChoice[] = [
    new CommandLineChoice("total-radiance", WhatToShow.SHOW_TOTAL_RADIANCE, "Total radiance"),
    new CommandLineChoice("indirect-radiance", WhatToShow.SHOW_INDIRECT_RADIANCE, "Indirect radiance"),
    new CommandLineChoice("importance", WhatToShow.SHOW_IMPORTANCE, "View importance"),
  ];

  private readonly rayUnits: IntegerOption;
  private readonly bidirectional: FlagOption;
  private readonly controlVariate: FlagOption;
  private readonly indirectOnly: FlagOption;
  private readonly importanceDriven: FlagOption;
  private readonly samplingSequence: ChoiceOption;
  private readonly approximation: ChoiceOption;
  private readonly hierarchical: FlagOption;
  private readonly clustering: ChoiceOption;
  private readonly hierarchyEpsilon: DoubleOption;
  private readonly minimumElementArea: DoubleOption;
  private readonly display: ChoiceOption;
  private readonly discardIncremental: FlagOption;
  private readonly incrementalUsesImportance: FlagOption;
  private readonly naiveMerging: FlagOption;
  private readonly nonDiffuseFirstShot: FlagOption;
  private readonly initialLightSourceSamples: IntegerOption;

  public constructor(radianceMethod: ChoiceOption, stochasticJacobiValue: number) {
    super("stochastic-jacobi", "Stochastic Jacobi radiosity options");
    this.rayUnits = new IntegerOption("stochastic-jacobi-ray-units", "N",
      "Rays of each iteration, in units of the number of patches.", 10);
    this.bidirectional = new FlagOption("stochastic-jacobi-bidirectional", "Use each ray in both directions.",
      false, true);
    this.controlVariate = new FlagOption("stochastic-jacobi-control-variate", "Constant control variate.", false,
      true);
    this.indirectOnly = new FlagOption("stochastic-jacobi-indirect-only", "Compute only the indirect illumination.",
      false, true);
    this.importanceDriven = new FlagOption("stochastic-jacobi-importance-driven", "View-importance-driven sampling.",
      false, true);
    this.samplingSequence = new ChoiceOption("stochastic-jacobi-sampling-sequence", "SEQUENCE",
      "Sequence of the ray samples.", StochasticJacobiOptions.SEQUENCES, Sampler4DSequence.NIEDERREITER);
    this.approximation = new ChoiceOption("stochastic-jacobi-approximation", "ORDER",
      "Basis of the radiance on each element.", StochasticJacobiOptions.APPROXIMATIONS,
      StochasticRaytracingApproximation.CONSTANT);
    this.hierarchical = new FlagOption("stochastic-jacobi-hierarchical", "Hierarchical refinement of the elements.",
      true, true);
    this.clustering = new ChoiceOption("stochastic-jacobi-clustering", "MODE", "Clusters of the element hierarchy.",
      StochasticJacobiOptions.CLUSTERING_MODES, HierarchyClusteringMode.ORIENTED_CLUSTERING);
    this.hierarchyEpsilon = new DoubleOption("stochastic-jacobi-hierarchy-epsilon", "F",
      "Refinement threshold of the element hierarchy.", 5e-4);
    this.minimumElementArea = new DoubleOption("stochastic-jacobi-min-element-area", "F",
      "Relative area of the smallest element.", 1e-6);
    this.display = new ChoiceOption("stochastic-jacobi-display", "WHAT", "What the radiance image shows.",
      StochasticJacobiOptions.DISPLAYS, WhatToShow.SHOW_TOTAL_RADIANCE);
    this.discardIncremental = new FlagOption("stochastic-jacobi-discard-incremental",
      "Discard the result of the first, incremental, steps.", false, true);
    this.incrementalUsesImportance = new FlagOption("stochastic-jacobi-incremental-uses-importance",
      "Use the view importance in the incremental steps too.", false, true);
    this.naiveMerging = new FlagOption("stochastic-jacobi-naive-merging",
      "Merge the incremental and regular results naively.", false, true);
    this.nonDiffuseFirstShot = new FlagOption("stochastic-jacobi-non-diffuse-first-shot",
      "Shoot the non-diffuse light first.", false, true);
    this.initialLightSourceSamples = new IntegerOption("stochastic-jacobi-initial-light-source-samples", "N",
      "Samples of each light source in the first shot.", 1000);
    this.rayUnits.setMinimum(1);
    this.hierarchyEpsilon.setMinimum(0.0);
    this.minimumElementArea.setMinimum(0.0);
    this.initialLightSourceSamples.setMinimum(0);
    this.addOption(this.rayUnits);
    this.addOption(this.bidirectional);
    this.addOption(this.controlVariate);
    this.addOption(this.indirectOnly);
    this.addOption(this.importanceDriven);
    this.addOption(this.samplingSequence);
    this.addOption(this.approximation);
    this.addOption(this.hierarchical);
    this.addOption(this.clustering);
    this.addOption(this.hierarchyEpsilon);
    this.addOption(this.minimumElementArea);
    this.addOption(this.display);
    this.addOption(this.discardIncremental);
    this.addOption(this.incrementalUsesImportance);
    this.addOption(this.naiveMerging);
    this.addOption(this.nonDiffuseFirstShot);
    this.addOption(this.initialLightSourceSamples);
    this.setRequirement(radianceMethod, stochasticJacobiValue);
  }

  /**
  Writes the options given into the states of the method, after the
  method has set its defaults
  */
  public applyTo(relaxation: StochasticRelaxation, hierarchy: ElementHierarchyState): void {
    if (this.rayUnits.isGiven()) {
      relaxation.rayUnitsPerIt = this.rayUnits.getValue();
    }
    if (this.bidirectional.isGiven()) {
      relaxation.bidirectionalTransfers = this.bidirectional.getValue() ? 1 : 0;
    }
    if (this.controlVariate.isGiven()) {
      relaxation.constantControlVariate = this.controlVariate.getValue() ? 1 : 0;
    }
    if (this.indirectOnly.isGiven()) {
      relaxation.indirectOnly = this.indirectOnly.getValue() ? 1 : 0;
    }
    if (this.importanceDriven.isGiven()) {
      relaxation.importanceDriven = this.importanceDriven.getValue() ? 1 : 0;
    }
    if (this.samplingSequence.isGiven()) {
      relaxation.sequence = this.samplingSequence.getValue() as Sampler4DSequence;
    }
    if (this.approximation.isGiven()) {
      relaxation.approximationOrderType = this.approximation.getValue() as StochasticRaytracingApproximation;
    }
    if (this.hierarchical.isGiven()) {
      hierarchy.do_h_meshing = this.hierarchical.getValue() ? 1 : 0;
    }
    if (this.clustering.isGiven()) {
      hierarchy.clustering = this.clustering.getValue() as HierarchyClusteringMode;
    }
    if (this.hierarchyEpsilon.isGiven()) {
      hierarchy.epsilon = this.hierarchyEpsilon.getValue();
    }
    if (this.minimumElementArea.isGiven()) {
      hierarchy.minimumArea = this.minimumElementArea.getValue();
    }
    if (this.display.isGiven()) {
      relaxation.show = this.display.getValue() as WhatToShow;
    }
    if (this.discardIncremental.isGiven()) {
      relaxation.discardIncremental = this.discardIncremental.getValue() ? 1 : 0;
    }
    if (this.incrementalUsesImportance.isGiven()) {
      relaxation.incrementalUsesImportance = this.incrementalUsesImportance.getValue() ? 1 : 0;
    }
    if (this.naiveMerging.isGiven()) {
      relaxation.naiveMerging = this.naiveMerging.getValue() ? 1 : 0;
    }
    if (this.nonDiffuseFirstShot.isGiven()) {
      relaxation.doNonDiffuseFirstShot = this.nonDiffuseFirstShot.getValue() ? 1 : 0;
    }
    if (this.initialLightSourceSamples.isGiven()) {
      relaxation.initialLightSourceSamples = this.initialLightSourceSamples.getValue();
    }
  }

  /**
  The sampling sequences and the approximations, shared with the random
  walk options
  */
  public static getSequences(): readonly CommandLineChoice[] {
    return StochasticJacobiOptions.SEQUENCES;
  }

  public static getApproximations(): readonly CommandLineChoice[] {
    return StochasticJacobiOptions.APPROXIMATIONS;
  }
}

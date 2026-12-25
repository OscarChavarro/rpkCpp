import { ChoiceOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ChoiceOption";
import { CommandLineChoice } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineChoice";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import { DoubleOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/DoubleOption";
import { FlagOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FlagOption";
import { GalerkinClusteringStrategy } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinClusteringStrategy";
import { GalerkinIterationMethod } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/configuration/GalerkinIterationMethod";
import { GalerkinShaftCullMode } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinShaftCullMode";
import { GalerkinState } from "@vitral/base/vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState";

/**
The options of --radiance-method galerkin
*/
export class GalerkinOptions extends CommandLineOptionGroup {
  private static readonly ITERATION_METHODS: readonly CommandLineChoice[] = [
    new CommandLineChoice("jacobi", GalerkinIterationMethod.JACOBI, "Jacobi iterations (gathering)"),
    new CommandLineChoice("gauss-seidel", GalerkinIterationMethod.GAUSS_SEIDEL, "Gauss-Seidel iterations (gathering)"),
    new CommandLineChoice("southwell", GalerkinIterationMethod.SOUTH_WELL, "Southwell iterations (shooting)"),
    new CommandLineChoice(
      "parallel-jacobi",
      GalerkinIterationMethod.PARALLEL_JACOBI,
      "Jacobi iterations on --threads threads"),
  ];

  private static readonly SHAFT_CULLING_MODES: readonly CommandLineChoice[] = [
    new CommandLineChoice("never", GalerkinShaftCullMode.NEVER_DO_SHAFT_CULLING, "No shaft culling"),
    new CommandLineChoice(
      "refinement",
      GalerkinShaftCullMode.DO_SHAFT_CULLING_FOR_REFINEMENT,
      "Shaft culling for the refinement"),
    new CommandLineChoice(
      "always",
      GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING,
      "Shaft culling for every visibility test"),
  ];

  private static readonly CLUSTERING_STRATEGIES: readonly CommandLineChoice[] = [
    new CommandLineChoice("isotropic", GalerkinClusteringStrategy.ISOTROPIC, "Isotropic clusters"),
    new CommandLineChoice("oriented", GalerkinClusteringStrategy.ORIENTED, "Oriented clusters"),
    new CommandLineChoice(
      "z-visibility",
      GalerkinClusteringStrategy.Z_VISIBILITY,
      "Clusters with z-buffer visibility"),
  ];

  private readonly iterationMethod: ChoiceOption;
  private readonly shaftCulling: ChoiceOption;
  private readonly clusteringStrategy: ChoiceOption;
  private readonly hierarchical: FlagOption;
  private readonly lazyLinking: FlagOption;
  private readonly clustering: FlagOption;
  private readonly importance: FlagOption;
  private readonly ambient: FlagOption;
  private readonly linkErrorThreshold: DoubleOption;
  private readonly minimumElementArea: DoubleOption;

  /**
  @param radianceMethod the option that selects the radiance method
  @param galerkinValue its value for the Galerkin method
  */
  public constructor(radianceMethod: ChoiceOption, galerkinValue: number) {
    super("galerkin", "Galerkin radiosity options");
    this.iterationMethod = new ChoiceOption("galerkin-iteration-method", "METHOD", "Iterative solution method.",
      GalerkinOptions.ITERATION_METHODS, GalerkinIterationMethod.JACOBI);
    this.shaftCulling = new ChoiceOption("galerkin-shaft-culling", "MODE",
      "Use of shaft culling in the visibility tests.", GalerkinOptions.SHAFT_CULLING_MODES,
      GalerkinShaftCullMode.NEVER_DO_SHAFT_CULLING);
    this.clusteringStrategy = new ChoiceOption("galerkin-clustering-strategy", "STRATEGY",
      "Strategy of the clusters.", GalerkinOptions.CLUSTERING_STRATEGIES, GalerkinClusteringStrategy.ISOTROPIC);
    this.hierarchical = new FlagOption("galerkin-hierarchical", "Hierarchical refinement of the elements.",
      true, true);
    this.lazyLinking = new FlagOption("galerkin-lazy-linking", "Link the patches only when needed.", true, true);
    this.clustering = new FlagOption("galerkin-clustering", "Group the patches in clusters.", true, true);
    this.importance = new FlagOption("galerkin-importance", "View-importance-driven refinement.", false, true);
    this.ambient = new FlagOption("galerkin-ambient", "Add an ambient term to the radiance shown.", false, true);
    this.linkErrorThreshold = new DoubleOption("galerkin-link-error-threshold", "F",
      "Relative error threshold of the links.", 1e-5);
    this.minimumElementArea = new DoubleOption("galerkin-min-element-area", "F",
      "Relative area of the smallest element.", 1e-6);
    this.linkErrorThreshold.setMinimum(0.0);
    this.minimumElementArea.setMinimum(0.0);
    this.addOption(this.iterationMethod);
    this.addOption(this.shaftCulling);
    this.addOption(this.clusteringStrategy);
    this.addOption(this.hierarchical);
    this.addOption(this.lazyLinking);
    this.addOption(this.clustering);
    this.addOption(this.importance);
    this.addOption(this.ambient);
    this.addOption(this.linkErrorThreshold);
    this.addOption(this.minimumElementArea);
    this.setRequirement(radianceMethod, galerkinValue);
  }

  /**
  Writes the options given into the state
  */
  public applyTo(state: GalerkinState): void {
    if (this.iterationMethod.isGiven()) {
      state.setGalerkinIterationMethod(this.iterationMethod.getValue() as GalerkinIterationMethod);
    }
    if (this.shaftCulling.isGiven()) {
      state.setShaftCullMode(this.shaftCulling.getValue() as GalerkinShaftCullMode);
    }
    if (this.clusteringStrategy.isGiven()) {
      state.setClusteringStrategy(this.clusteringStrategy.getValue() as GalerkinClusteringStrategy);
    }
    if (this.hierarchical.isGiven()) {
      state.setHierarchical(this.hierarchical.getValue());
    }
    if (this.lazyLinking.isGiven()) {
      state.setLazyLinking(this.lazyLinking.getValue() ? 1 : 0);
    }
    if (this.clustering.isGiven()) {
      state.setClustered(this.clustering.getValue() ? 1 : 0);
    }
    if (this.importance.isGiven()) {
      state.setImportanceDriven(this.importance.getValue() ? 1 : 0);
    }
    if (this.ambient.isGiven()) {
      state.setUseAmbientRadiance(this.ambient.getValue() ? 1 : 0);
    }
    if (this.linkErrorThreshold.isGiven()) {
      state.setRelLinkErrorThreshold(this.linkErrorThreshold.getValue());
    }
    if (this.minimumElementArea.isGiven()) {
      state.setRelMinElemArea(this.minimumElementArea.getValue());
    }
  }
}

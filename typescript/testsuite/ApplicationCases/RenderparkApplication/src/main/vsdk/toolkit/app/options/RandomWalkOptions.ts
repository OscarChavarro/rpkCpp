import { ChoiceOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ChoiceOption";
import { CommandLineChoice } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineChoice";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import { FlagOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FlagOption";
import { IntegerOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/IntegerOption";
import { RandomWalkEstimatorKind } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/RandomWalkEstimatorKind";
import { RandomWalkEstimatorType } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/RandomWalkEstimatorType";
import { Sampler4DSequence } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/Sampler4DSequence";
import { StochasticRaytracingApproximation } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracingApproximation";
import { StochasticRelaxation } from "rpk-base/dist/vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation";
import { StochasticJacobiOptions } from "./StochasticJacobiOptions";

/**
The options of --radiance-method random-walk
*/
export class RandomWalkOptions extends CommandLineOptionGroup {
  private static readonly ESTIMATORS: readonly CommandLineChoice[] = [
    new CommandLineChoice("shooting", RandomWalkEstimatorType.RW_SHOOTING, "Shooting random walks"),
    new CommandLineChoice("gathering", RandomWalkEstimatorType.RW_GATHERING, "Gathering random walks"),
  ];

  private static readonly ESTIMATOR_KINDS: readonly CommandLineChoice[] = [
    new CommandLineChoice("collision", RandomWalkEstimatorKind.RW_COLLISION, "Collision estimator"),
    new CommandLineChoice("absorption", RandomWalkEstimatorKind.RW_ABSORPTION, "Absorption estimator"),
    new CommandLineChoice("survival", RandomWalkEstimatorKind.RW_SURVIVAL, "Survival estimator"),
    new CommandLineChoice("last-but-n", RandomWalkEstimatorKind.RW_LAST_BUT_NTH, "Scores all but the last N collisions"),
    new CommandLineChoice("last-n", RandomWalkEstimatorKind.RW_N_LAST, "Scores the last N collisions"),
  ];

  private readonly rayUnits: IntegerOption;
  private readonly continuous: FlagOption;
  private readonly controlVariate: FlagOption;
  private readonly indirectOnly: FlagOption;
  private readonly samplingSequence: ChoiceOption;
  private readonly approximation: ChoiceOption;
  private readonly estimator: ChoiceOption;
  private readonly estimatorKind: ChoiceOption;
  private readonly lastN: IntegerOption;

  public constructor(radianceMethod: ChoiceOption, randomWalkValue: number) {
    super("random-walk", "Random walk radiosity options");
    this.rayUnits = new IntegerOption("random-walk-ray-units", "N",
      "Rays of each iteration, in units of the number of patches.", 10);
    this.continuous = new FlagOption("random-walk-continuous", "Continuous random walks.", false, true);
    this.controlVariate = new FlagOption("random-walk-control-variate", "Constant control variate.", false, true);
    this.indirectOnly = new FlagOption("random-walk-indirect-only", "Compute only the indirect illumination.", false,
      true);
    this.samplingSequence = new ChoiceOption("random-walk-sampling-sequence", "SEQUENCE",
      "Sequence of the ray samples.", StochasticJacobiOptions.getSequences(), Sampler4DSequence.NIEDERREITER);
    this.approximation = new ChoiceOption("random-walk-approximation", "ORDER",
      "Basis of the radiance on each element.", StochasticJacobiOptions.getApproximations(),
      StochasticRaytracingApproximation.CONSTANT);
    this.estimator = new ChoiceOption("random-walk-estimator", "ESTIMATOR", "Direction of the random walks.",
      RandomWalkOptions.ESTIMATORS, RandomWalkEstimatorType.RW_SHOOTING);
    this.estimatorKind = new ChoiceOption("random-walk-estimator-kind", "KIND", "Collisions that score.",
      RandomWalkOptions.ESTIMATOR_KINDS, RandomWalkEstimatorKind.RW_COLLISION);
    this.lastN = new IntegerOption("random-walk-last-n", "N",
      "The N of --random-walk-estimator-kind last-but-n and last-n.", 1);
    this.rayUnits.setMinimum(1);
    this.lastN.setMinimum(1);
    this.addOption(this.rayUnits);
    this.addOption(this.continuous);
    this.addOption(this.controlVariate);
    this.addOption(this.indirectOnly);
    this.addOption(this.samplingSequence);
    this.addOption(this.approximation);
    this.addOption(this.estimator);
    this.addOption(this.estimatorKind);
    this.addOption(this.lastN);
    this.setRequirement(radianceMethod, randomWalkValue);
  }

  /**
  Writes the options given into the state of the method, after the method
  has set its defaults
  */
  public applyTo(relaxation: StochasticRelaxation): void {
    if (this.rayUnits.isGiven()) {
      relaxation.rayUnitsPerIt = this.rayUnits.getValue();
    }
    if (this.continuous.isGiven()) {
      relaxation.continuousRandomWalk = this.continuous.getValue() ? 1 : 0;
    }
    if (this.controlVariate.isGiven()) {
      relaxation.constantControlVariate = this.controlVariate.getValue() ? 1 : 0;
    }
    if (this.indirectOnly.isGiven()) {
      relaxation.indirectOnly = this.indirectOnly.getValue() ? 1 : 0;
    }
    if (this.samplingSequence.isGiven()) {
      relaxation.sequence = this.samplingSequence.getValue() as Sampler4DSequence;
    }
    if (this.approximation.isGiven()) {
      relaxation.approximationOrderType = this.approximation.getValue() as StochasticRaytracingApproximation;
    }
    if (this.estimator.isGiven()) {
      relaxation.randomWalkEstimatorType = this.estimator.getValue() as RandomWalkEstimatorType;
    }
    if (this.estimatorKind.isGiven()) {
      relaxation.randomWalkEstimatorKind = this.estimatorKind.getValue() as RandomWalkEstimatorKind;
    }
    if (this.lastN.isGiven()) {
      relaxation.randomWalkNumLast = this.lastN.getValue();
    }
  }
}

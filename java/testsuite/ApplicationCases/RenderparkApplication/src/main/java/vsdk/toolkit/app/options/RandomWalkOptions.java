package vsdk.toolkit.app.options;

import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;
import vsdk.toolkit.raycasting.stochasticRaytracing.RandomWalkEstimatorKind;
import vsdk.toolkit.raycasting.stochasticRaytracing.RandomWalkEstimatorType;
import vsdk.toolkit.raycasting.stochasticRaytracing.Sampler4DSequence;
import vsdk.toolkit.raycasting.stochasticRaytracing.StochasticRaytracingApproximation;
import vsdk.toolkit.raycasting.stochasticRaytracing.StochasticRelaxation;

/**
The options of the random walk radiosity method
*/
public class RandomWalkOptions extends CommandLineOptionGroup {
    private static final CommandLineChoice[] ESTIMATORS = {
        new CommandLineChoice("shooting", RandomWalkEstimatorType.RW_SHOOTING.ordinal(), "Shooting random walks"),
        new CommandLineChoice("gathering", RandomWalkEstimatorType.RW_GATHERING.ordinal(), "Gathering random walks")
    };

    private static final CommandLineChoice[] ESTIMATOR_KINDS = {
        new CommandLineChoice("collision", RandomWalkEstimatorKind.RW_COLLISION.ordinal(), "Collision estimator"),
        new CommandLineChoice("absorption", RandomWalkEstimatorKind.RW_ABSORPTION.ordinal(), "Absorption estimator"),
        new CommandLineChoice("survival", RandomWalkEstimatorKind.RW_SURVIVAL.ordinal(), "Survival estimator"),
        new CommandLineChoice("last-but-n", RandomWalkEstimatorKind.RW_LAST_BUT_NTH.ordinal(),
            "Scores all but the last N collisions"),
        new CommandLineChoice("last-n", RandomWalkEstimatorKind.RW_N_LAST.ordinal(), "Scores the last N collisions")
    };

    private final IntegerOption rayUnits;
    private final FlagOption continuous;
    private final FlagOption controlVariate;
    private final FlagOption indirectOnly;
    private final ChoiceOption samplingSequence;
    private final ChoiceOption approximation;
    private final ChoiceOption estimator;
    private final ChoiceOption estimatorKind;
    private final IntegerOption lastN;

    public RandomWalkOptions(ChoiceOption radianceMethod, int randomWalkValue) {
        super("random-walk", "Random walk radiosity options");
        rayUnits = new IntegerOption("random-walk-ray-units", "N",
            "Rays of each iteration, in units of the number of patches.", 10);
        continuous = new FlagOption("random-walk-continuous", "Continuous random walks.", false, true);
        controlVariate = new FlagOption("random-walk-control-variate", "Constant control variate.", false, true);
        indirectOnly = new FlagOption("random-walk-indirect-only", "Compute only the indirect illumination.", false,
            true);
        samplingSequence = new ChoiceOption("random-walk-sampling-sequence", "SEQUENCE",
            "Sequence of the ray samples.", StochasticJacobiOptions.getSequences(),
            Sampler4DSequence.NIEDERREITER.ordinal());
        approximation = new ChoiceOption("random-walk-approximation", "ORDER",
            "Basis of the radiance on each element.", StochasticJacobiOptions.getApproximations(),
            StochasticRaytracingApproximation.CONSTANT.ordinal());
        estimator = new ChoiceOption("random-walk-estimator", "ESTIMATOR", "Direction of the random walks.",
            ESTIMATORS, RandomWalkEstimatorType.RW_SHOOTING.ordinal());
        estimatorKind = new ChoiceOption("random-walk-estimator-kind", "KIND", "Collisions that score.",
            ESTIMATOR_KINDS, RandomWalkEstimatorKind.RW_COLLISION.ordinal());
        lastN = new IntegerOption("random-walk-last-n", "N",
            "The N of --random-walk-estimator-kind last-but-n and last-n.", 1);
        rayUnits.setMinimum(1);
        lastN.setMinimum(1);
        addOption(rayUnits);
        addOption(continuous);
        addOption(controlVariate);
        addOption(indirectOnly);
        addOption(samplingSequence);
        addOption(approximation);
        addOption(estimator);
        addOption(estimatorKind);
        addOption(lastN);
        setRequirement(radianceMethod, randomWalkValue);
    }

    private static int toInt(boolean value) {
        return value ? 1 : 0;
    }

    /**
    Writes the options given into the state of the method, after the method
    has set its defaults
    */
    public void applyTo(StochasticRelaxation relaxation) {
        if ( rayUnits.isGiven() ) {
            relaxation.rayUnitsPerIt = rayUnits.getValue();
        }
        if ( continuous.isGiven() ) {
            relaxation.continuousRandomWalk = toInt(continuous.getValue());
        }
        if ( controlVariate.isGiven() ) {
            relaxation.constantControlVariate = toInt(controlVariate.getValue());
        }
        if ( indirectOnly.isGiven() ) {
            relaxation.indirectOnly = toInt(indirectOnly.getValue());
        }
        if ( samplingSequence.isGiven() ) {
            relaxation.sequence = Sampler4DSequence.values()[samplingSequence.getValue()];
        }
        if ( approximation.isGiven() ) {
            relaxation.approximationOrderType = StochasticRaytracingApproximation.values()[approximation.getValue()];
        }
        if ( estimator.isGiven() ) {
            relaxation.randomWalkEstimatorType = RandomWalkEstimatorType.values()[estimator.getValue()];
        }
        if ( estimatorKind.isGiven() ) {
            relaxation.randomWalkEstimatorKind = RandomWalkEstimatorKind.values()[estimatorKind.getValue()];
        }
        if ( lastN.isGiven() ) {
            relaxation.randomWalkNumLast = lastN.getValue();
        }
    }
}

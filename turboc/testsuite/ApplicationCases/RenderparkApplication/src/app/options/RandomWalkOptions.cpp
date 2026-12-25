#ifdef RAYTRACING_ENABLED

#include "app/options/RandomWalkOptions.h"
#include "app/options/StochasticJacobiOptions.h"

const CommandLineChoice RandomWalkOptions::ESTIMATORS[] = {
    CommandLineChoice("shooting", RW_SHOOTING, "Shooting random walks"),
    CommandLineChoice("gathering", RW_GATHERING, "Gathering random walks")
};

const CommandLineChoice RandomWalkOptions::ESTIMATOR_KINDS[] = {
    CommandLineChoice("collision", RW_COLLISION, "Collision estimator"),
    CommandLineChoice("absorption", RW_ABSORPTION, "Absorption estimator"),
    CommandLineChoice("survival", RW_SURVIVAL, "Survival estimator"),
    CommandLineChoice("last-but-n", RW_LAST_BUT_NTH, "Scores all but the last N collisions"),
    CommandLineChoice("last-n", RW_N_LAST, "Scores the last N collisions")
};

RandomWalkOptions::RandomWalkOptions(const ChoiceOption &radianceMethod, int randomWalkValue):
    CommandLineOptionGroup("random-walk", "Random walk radiosity options"),
    rayUnits("random-walk-ray-units", "N", "Rays of each iteration, in units of the number of patches.", 10),
    continuous("random-walk-continuous", "Continuous random walks.", false, true),
    controlVariate("random-walk-control-variate", "Constant control variate.", false, true),
    indirectOnly("random-walk-indirect-only", "Compute only the indirect illumination.", false, true),
    samplingSequence("random-walk-sampling-sequence", "SEQUENCE", "Sequence of the ray samples.",
        StochasticJacobiOptions::getSequences(), StochasticJacobiOptions::getSequenceCount(),
        (int)(NIEDERREITER)),
    approximation("random-walk-approximation", "ORDER", "Basis of the radiance on each element.",
        StochasticJacobiOptions::getApproximations(), StochasticJacobiOptions::getApproximationCount(),
        (int)(CONSTANT)),
    estimator("random-walk-estimator", "ESTIMATOR", "Direction of the random walks.", ESTIMATORS,
        ESTIMATOR_COUNT, RW_SHOOTING),
    estimatorKind("random-walk-estimator-kind", "KIND", "Collisions that score.", ESTIMATOR_KINDS,
        ESTIMATOR_KIND_COUNT, RW_COLLISION),
    lastN("random-walk-last-n", "N", "The N of --random-walk-estimator-kind last-but-n and last-n.", 1)
{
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

void
RandomWalkOptions::applyTo(StochasticRelaxation &relaxation) const {
    if ( rayUnits.isGiven() ) {
        relaxation.rayUnitsPerIt = rayUnits.getValue();
    }
    if ( continuous.isGiven() ) {
        relaxation.continuousRandomWalk = continuous.getValue();
    }
    if ( controlVariate.isGiven() ) {
        relaxation.constantControlVariate = controlVariate.getValue();
    }
    if ( indirectOnly.isGiven() ) {
        relaxation.indirectOnly = indirectOnly.getValue();
    }
    if ( samplingSequence.isGiven() ) {
        relaxation.sequence = (Sampler4DSequence)(samplingSequence.getValue());
    }
    if ( approximation.isGiven() ) {
        relaxation.approximationOrderType = (StochRaytrApprx)(approximation.getValue());
    }
    if ( estimator.isGiven() ) {
        relaxation.randomWalkEstimatorType = (RandomWalkEstimatorType)(estimator.getValue());
    }
    if ( estimatorKind.isGiven() ) {
        relaxation.randomWalkEstimatorKind = (RandomWalkEstimatorKind)(estimatorKind.getValue());
    }
    if ( lastN.isGiven() ) {
        relaxation.randomWalkNumLast = lastN.getValue();
    }
}

#endif

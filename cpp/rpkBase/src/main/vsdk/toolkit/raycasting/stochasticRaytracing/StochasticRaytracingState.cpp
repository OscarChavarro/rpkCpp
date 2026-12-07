#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRayTracingState.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"

StochasticRelaxation::StochasticRelaxation():
    sceneRadiometry(),
    sampler4D(Sampler4DSequence::RANDOM),
    method(),
    show(),
    inited(),
    currentIteration(),
    unShotFlux(),
    totalFlux(),
    indirectImportanceWeightedUnShotFlux(),
    unShotYmp(),
    totalYmp(),
    sourceYmp(),
    rayUnitsPerIt(),
    bidirectionalTransfers(),
    constantControlVariate(),
    controlRadiance(),
    indirectOnly(),
    weightedSampling(),
    setSource(),
    sequence(),
    approximationOrderType(),
    importanceDriven(),
    radianceDriven(),
    importanceUpdated(),
    importanceUpdatedFromScratch(),
    continuousRandomWalk(),
    randomWalkEstimatorType(),
    randomWalkEstimatorKind(),
    randomWalkNumLast(),
    discardIncremental(),
    incrementalUsesImportance(),
    naiveMerging(),
    initialNumberOfRays(),
    raysPerIteration(),
    importanceRaysPerIteration(),
    tracedRays(),
    prevTracedRays(),
    importanceTracedRays(),
    prevImportanceTracedRays(),
    tracedPaths(),
    numberOfMisses(),
    doNonDiffuseFirstShot(),
    initialLightSourceSamples(),
    lastClock(),
    cpuSeconds(),
    toneMapOptions()
{
    toneMapOptions = nullptr;
}

void
StochasticRelaxation::setActiveState(StochasticRelaxation &state) {
    activeStatePtr() = &state;
}

StochasticRelaxation &
StochasticRelaxation::activeState() {
    StochasticRelaxation *state = activeStatePtr();
    if ( state == nullptr ) {
        Logger::reportMessage("StochasticRaytracingState", Logger::FATAL_ERROR, "StochasticRelaxation::activeState", "Stochastic relaxation state was not initialized");
    }
    return *state;
}

StochasticRelaxation *&
StochasticRelaxation::activeStatePtr() {
    static StochasticRelaxation *activeState = nullptr;
    return activeState;
}

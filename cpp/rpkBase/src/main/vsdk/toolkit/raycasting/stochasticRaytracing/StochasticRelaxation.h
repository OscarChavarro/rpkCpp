#ifndef __STOCHASTIC_RELAXATION__
#define __STOCHASTIC_RELAXATION__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/scene/SceneRadiometry.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/RandomWalkEstimatorKind.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/RandomWalkEstimatorType.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Sample4d.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracingApproximation.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRaytracingMethod.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/WhatToShow.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"

/**
Used for stochastic relaxation and for random walk radiosity
*/
class StochasticRelaxation {
  private:
    const SceneRadiometry *sceneRadiometry; // Not owned
    Sample4d sampler4D; // Samples of the sequence of the last initialization
    static StochasticRelaxation *&activeStatePtr();

  public:
    StochasticRaytracingMethod method; // Stochastic relaxation or random walks
    WhatToShow show; // What to show and how to display the result
    int inited; // Flag indicating whether initialised or not
    int currentIteration;
    ColorRgb unShotFlux;
    ColorRgb totalFlux;
    ColorRgb indirectImportanceWeightedUnShotFlux;
    double unShotYmp;
    double totalYmp; // Sum over all patches of area * importance
    double sourceYmp;
    int rayUnitsPerIt; // To increase or decrease initial nr of rays
    int bidirectionalTransfers; // For bidirectional energy transfers
    int constantControlVariate; // For constant control variate variance reduction
    ColorRgb controlRadiance; // Constant control radiance value
    int indirectOnly; // If to compute indirect illumination only
    int weightedSampling; // If to do weighted sampling ala Powell and Swann / Spanier
    int setSource; // For copying direct illumination to SOURCE_RAD(..) if computing only indirect illumination
    Sampler4DSequence sequence; // Random number sequence
    StochasticRaytracingApproximation approximationOrderType; // Radiosity approximation order
    int importanceDriven; // If to use view-importance
    int radianceDriven; // Radiance-driven importance propagation
    int importanceUpdated; // Direct importance got updated or not?
    int importanceUpdatedFromScratch; // Can either incremental or from scratch
    int continuousRandomWalk; // Continuous or discrete random walk
    RandomWalkEstimatorType randomWalkEstimatorType; // Shooting, gathering, gathering for free
    RandomWalkEstimatorKind randomWalkEstimatorKind; // Collision, absorption, ...
    int randomWalkNumLast; // For last-but-n and n-last RW estimators
    int discardIncremental; // First iteration (incremental steps) results are discarded in later computations
    int incrementalUsesImportance; // View-importance is used already for the first iteration (incremental steps). This may confuse the merging heuristic or other things
    int naiveMerging; // Results of different iterations are merged solely based on the number of rays shot
    long initialNumberOfRays; // For first iteration step
    long raysPerIteration; // For later iterations
    long importanceRaysPerIteration; // For later iterations for importance
    long tracedRays; // Total number of traced rays
    long prevTracedRays; // Previous total of traced rays
    long importanceTracedRays;
    long prevImportanceTracedRays;
    long tracedPaths; // Number of traced random walks in random walk rad.
    long numberOfMisses; // Rays disappearing to background
    int doNonDiffuseFirstShot; // Initial shooting pass handles non-diffuse lights
    int initialLightSourceSamples; // Initial shot samples per light source
    long long lastClock; // For computation timings (nanoseconds)
    double cpuSeconds; // CPU time spent in calculations
    ToneMappingContext *toneMapOptions;

    StochasticRelaxation();
    static void setActiveState(StochasticRelaxation &state);
    static StochasticRelaxation &activeState();

    /** The radiometric summary of the scene being solved, bound when the method initializes */
    const SceneRadiometry &getSceneRadiometry() const;
    void setSceneRadiometry(const SceneRadiometry *inSceneRadiometry);

    /** The 4D sampler of the sequence chosen at initialization ('random' before) */
    const Sample4d &getSampler4D() const;
    void setSampler4D(const Sample4d &inSampler4D);
};

inline const SceneRadiometry &
StochasticRelaxation::getSceneRadiometry() const {
    return *sceneRadiometry;
}

inline void
StochasticRelaxation::setSceneRadiometry(const SceneRadiometry *inSceneRadiometry) {
    sceneRadiometry = inSceneRadiometry;
}

inline const Sample4d &
StochasticRelaxation::getSampler4D() const {
    return sampler4D;
}

inline void
StochasticRelaxation::setSampler4D(const Sample4d &inSampler4D) {
    sampler4D = inSampler4D;
}

#endif

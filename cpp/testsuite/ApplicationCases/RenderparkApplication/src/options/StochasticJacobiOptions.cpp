#ifdef RAYTRACING_ENABLED

#include "options/StochasticJacobiOptions.h"

const CommandLineChoice StochasticJacobiOptions::SEQUENCES[] = {
    {"pseudo-random", static_cast<int>(Sampler4DSequence::RANDOM), "drand48 pseudo-random numbers"},
    {"halton", static_cast<int>(Sampler4DSequence::HALTON), "Halton quasi-random sequence"},
    {"niederreiter", static_cast<int>(Sampler4DSequence::NIEDERREITER), "Niederreiter quasi-random sequence"}
};

const CommandLineChoice StochasticJacobiOptions::APPROXIMATIONS[] = {
    {"constant", static_cast<int>(StochasticRaytracingApproximation::CONSTANT), "Constant radiance"},
    {"linear", static_cast<int>(StochasticRaytracingApproximation::LINEAR), "Linear radiance"},
    {"bilinear", static_cast<int>(StochasticRaytracingApproximation::BI_LINEAR), "Bilinear radiance"},
    {"quadratic", static_cast<int>(StochasticRaytracingApproximation::QUADRATIC), "Quadratic radiance"},
    {"cubic", static_cast<int>(StochasticRaytracingApproximation::CUBIC), "Cubic radiance"}
};

const CommandLineChoice StochasticJacobiOptions::CLUSTERING_MODES[] = {
    {"none", static_cast<int>(HierarchyClusteringMode::NO_CLUSTERING), "No clusters"},
    {"isotropic", static_cast<int>(HierarchyClusteringMode::ISOTROPIC_CLUSTERING), "Isotropic clusters"},
    {"oriented", static_cast<int>(HierarchyClusteringMode::ORIENTED_CLUSTERING), "Oriented clusters"}
};

const CommandLineChoice StochasticJacobiOptions::DISPLAYS[] = {
    {"total-radiance", static_cast<int>(WhatToShow::SHOW_TOTAL_RADIANCE), "Total radiance"},
    {"indirect-radiance", static_cast<int>(WhatToShow::SHOW_INDIRECT_RADIANCE), "Indirect radiance"},
    {"importance", static_cast<int>(WhatToShow::SHOW_IMPORTANCE), "View importance"}
};

StochasticJacobiOptions::StochasticJacobiOptions(const ChoiceOption &radianceMethod, int stochasticJacobiValue):
    CommandLineOptionGroup("stochastic-jacobi", "Stochastic Jacobi radiosity options"),
    rayUnits("stochastic-jacobi-ray-units", "N", "Rays of each iteration, in units of the number of patches.",
        10),
    bidirectional("stochastic-jacobi-bidirectional", "Use each ray in both directions.", false, true),
    controlVariate("stochastic-jacobi-control-variate", "Constant control variate.", false, true),
    indirectOnly("stochastic-jacobi-indirect-only", "Compute only the indirect illumination.", false, true),
    importanceDriven("stochastic-jacobi-importance-driven", "View-importance-driven sampling.", false, true),
    samplingSequence("stochastic-jacobi-sampling-sequence", "SEQUENCE", "Sequence of the ray samples.", SEQUENCES,
        3, static_cast<int>(Sampler4DSequence::NIEDERREITER)),
    approximation("stochastic-jacobi-approximation", "ORDER", "Basis of the radiance on each element.",
        APPROXIMATIONS, 5, static_cast<int>(StochasticRaytracingApproximation::CONSTANT)),
    hierarchical("stochastic-jacobi-hierarchical", "Hierarchical refinement of the elements.", true, true),
    clustering("stochastic-jacobi-clustering", "MODE", "Clusters of the element hierarchy.", CLUSTERING_MODES, 3,
        static_cast<int>(HierarchyClusteringMode::ORIENTED_CLUSTERING)),
    hierarchyEpsilon("stochastic-jacobi-hierarchy-epsilon", "F", "Refinement threshold of the element "
        "hierarchy.", 5e-4),
    minimumElementArea("stochastic-jacobi-min-element-area", "F", "Relative area of the smallest element.", 1e-6),
    display("stochastic-jacobi-display", "WHAT", "What the radiance image shows.", DISPLAYS, 3,
        static_cast<int>(WhatToShow::SHOW_TOTAL_RADIANCE)),
    discardIncremental("stochastic-jacobi-discard-incremental", "Discard the result of the first, incremental, "
        "steps.", false, true),
    incrementalUsesImportance("stochastic-jacobi-incremental-uses-importance", "Use the view importance in the "
        "incremental steps too.", false, true),
    naiveMerging("stochastic-jacobi-naive-merging", "Merge the incremental and regular results naively.", false,
        true),
    nonDiffuseFirstShot("stochastic-jacobi-non-diffuse-first-shot", "Shoot the non-diffuse light first.", false,
        true),
    initialLightSourceSamples("stochastic-jacobi-initial-light-source-samples", "N", "Samples of each light "
        "source in the first shot.", 1000)
{
    rayUnits.setMinimum(1);
    hierarchyEpsilon.setMinimum(0.0);
    minimumElementArea.setMinimum(0.0);
    initialLightSourceSamples.setMinimum(0);
    addOption(rayUnits);
    addOption(bidirectional);
    addOption(controlVariate);
    addOption(indirectOnly);
    addOption(importanceDriven);
    addOption(samplingSequence);
    addOption(approximation);
    addOption(hierarchical);
    addOption(clustering);
    addOption(hierarchyEpsilon);
    addOption(minimumElementArea);
    addOption(display);
    addOption(discardIncremental);
    addOption(incrementalUsesImportance);
    addOption(naiveMerging);
    addOption(nonDiffuseFirstShot);
    addOption(initialLightSourceSamples);
    setRequirement(radianceMethod, stochasticJacobiValue);
}

void
StochasticJacobiOptions::applyTo(StochasticRelaxation &relaxation, ElementHierarchyState &hierarchy) const {
    if ( rayUnits.isGiven() ) {
        relaxation.rayUnitsPerIt = rayUnits.getValue();
    }
    if ( bidirectional.isGiven() ) {
        relaxation.bidirectionalTransfers = bidirectional.getValue();
    }
    if ( controlVariate.isGiven() ) {
        relaxation.constantControlVariate = controlVariate.getValue();
    }
    if ( indirectOnly.isGiven() ) {
        relaxation.indirectOnly = indirectOnly.getValue();
    }
    if ( importanceDriven.isGiven() ) {
        relaxation.importanceDriven = importanceDriven.getValue();
    }
    if ( samplingSequence.isGiven() ) {
        relaxation.sequence = static_cast<Sampler4DSequence>(samplingSequence.getValue());
    }
    if ( approximation.isGiven() ) {
        relaxation.approximationOrderType = static_cast<StochasticRaytracingApproximation>(approximation.getValue());
    }
    if ( hierarchical.isGiven() ) {
        hierarchy.do_h_meshing = hierarchical.getValue();
    }
    if ( clustering.isGiven() ) {
        hierarchy.clustering = static_cast<HierarchyClusteringMode>(clustering.getValue());
    }
    if ( hierarchyEpsilon.isGiven() ) {
        hierarchy.epsilon = hierarchyEpsilon.getValue();
    }
    if ( minimumElementArea.isGiven() ) {
        hierarchy.minimumArea = minimumElementArea.getValue();
    }
    if ( display.isGiven() ) {
        relaxation.show = static_cast<WhatToShow>(display.getValue());
    }
    if ( discardIncremental.isGiven() ) {
        relaxation.discardIncremental = discardIncremental.getValue();
    }
    if ( incrementalUsesImportance.isGiven() ) {
        relaxation.incrementalUsesImportance = incrementalUsesImportance.getValue();
    }
    if ( naiveMerging.isGiven() ) {
        relaxation.naiveMerging = naiveMerging.getValue();
    }
    if ( nonDiffuseFirstShot.isGiven() ) {
        relaxation.doNonDiffuseFirstShot = nonDiffuseFirstShot.getValue();
    }
    if ( initialLightSourceSamples.isGiven() ) {
        relaxation.initialLightSourceSamples = initialLightSourceSamples.getValue();
    }
}

const CommandLineChoice *
StochasticJacobiOptions::getSequences() {
    return SEQUENCES;
}

int
StochasticJacobiOptions::getSequenceCount() {
    return 3;
}

const CommandLineChoice *
StochasticJacobiOptions::getApproximations() {
    return APPROXIMATIONS;
}

int
StochasticJacobiOptions::getApproximationCount() {
    return 5;
}

#endif

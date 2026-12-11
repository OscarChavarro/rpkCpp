#include "app/options/GalerkinOptions.h"

const CommandLineChoice GalerkinOptions::ITERATION_METHODS[] = {
    {"jacobi", JACOBI, "Jacobi iterations (gathering)"},
    {"gauss-seidel", GAUSS_SEIDEL, "Gauss-Seidel iterations (gathering)"},
    {"southwell", SOUTH_WELL, "Southwell iterations (shooting)"}
};

const CommandLineChoice GalerkinOptions::SHAFT_CULLING_MODES[] = {
    {"never", NEVER_DO_SHAFT_CULLING, "No shaft culling"},
    {"refinement", DO_SHAFT_CULLING_FOR_REFINEMENT, "Shaft culling for the refinement"},
    {"always", ALWAYS_DO_SHAFT_CULLING, "Shaft culling for every visibility test"}
};

const CommandLineChoice GalerkinOptions::CLUSTERING_STRATEGIES[] = {
    {"isotropic", ISOTROPIC, "Isotropic clusters"},
    {"oriented", ORIENTED, "Oriented clusters"},
    {"z-visibility", Z_VISIBILITY, "Clusters with z-buffer visibility"}
};

GalerkinOptions::GalerkinOptions(const ChoiceOption &radianceMethod, int galerkinValue):
    CommandLineOptionGroup("galerkin", "Galerkin radiosity options"),
    iterationMethod("galerkin-iteration-method", "METHOD", "Iterative solution method.", ITERATION_METHODS,
        ITERATION_METHOD_COUNT, JACOBI),
    shaftCulling("galerkin-shaft-culling", "MODE", "Use of shaft culling in the visibility tests.",
        SHAFT_CULLING_MODES, SHAFT_CULLING_MODE_COUNT, NEVER_DO_SHAFT_CULLING),
    clusteringStrategy("galerkin-clustering-strategy", "STRATEGY", "Strategy of the clusters.",
        CLUSTERING_STRATEGIES, CLUSTERING_STRATEGY_COUNT, ISOTROPIC),
    hierarchical("galerkin-hierarchical", "Hierarchical refinement of the elements.", true, true),
    lazyLinking("galerkin-lazy-linking", "Link the patches only when needed.", true, true),
    clustering("galerkin-clustering", "Group the patches in clusters.", true, true),
    importance("galerkin-importance", "View-importance-driven refinement.", false, true),
    ambient("galerkin-ambient", "Add an ambient term to the radiance shown.", false, true),
    linkErrorThreshold("galerkin-link-error-threshold", "F", "Relative error threshold of the links.", 1e-5),
    minimumElementArea("galerkin-min-element-area", "F", "Relative area of the smallest element.", 1e-6)
{
    linkErrorThreshold.setMinimum(0.0);
    minimumElementArea.setMinimum(0.0);
    addOption(iterationMethod);
    addOption(shaftCulling);
    addOption(clusteringStrategy);
    addOption(hierarchical);
    addOption(lazyLinking);
    addOption(clustering);
    addOption(importance);
    addOption(ambient);
    addOption(linkErrorThreshold);
    addOption(minimumElementArea);
    setRequirement(radianceMethod, galerkinValue);
}

void
GalerkinOptions::applyTo(GalerkinState &state) const {
    if ( iterationMethod.isGiven() ) {
        state.galerkinIterationMethod = (GalerkinIterationMethod)(iterationMethod.getValue());
    }
    if ( shaftCulling.isGiven() ) {
        state.shaftCullMode = (GalerkinShaftCullMode)(shaftCulling.getValue());
    }
    if ( clusteringStrategy.isGiven() ) {
        state.clusteringStrategy = (GalerkinClusteringStrategy)(clusteringStrategy.getValue());
    }
    if ( hierarchical.isGiven() ) {
        state.hierarchical = hierarchical.getValue();
    }
    if ( lazyLinking.isGiven() ) {
        state.lazyLinking = lazyLinking.getValue();
    }
    if ( clustering.isGiven() ) {
        state.clustered = clustering.getValue();
    }
    if ( importance.isGiven() ) {
        state.importanceDriven = importance.getValue();
    }
    if ( ambient.isGiven() ) {
        state.useAmbientRadiance = ambient.getValue();
    }
    if ( linkErrorThreshold.isGiven() ) {
        state.relLinkErrorThreshold = linkErrorThreshold.getValue();
    }
    if ( minimumElementArea.isGiven() ) {
        state.relMinElemArea = minimumElementArea.getValue();
    }
}

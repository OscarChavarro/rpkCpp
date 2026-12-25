#include "app/options/GalerkinOptions.h"

const CommandLineChoice GalerkinOptions::ITERATION_METHODS[] = {
    CommandLineChoice("jacobi", JACOBI, "Jacobi iterations (gathering)"),
    CommandLineChoice("gauss-seidel", GAUSS_SEIDEL, "Gauss-Seidel iterations (gathering)"),
    CommandLineChoice("southwell", SOUTH_WELL, "Southwell iterations (shooting)")
};

const CommandLineChoice GalerkinOptions::SHAFT_CULLING_MODES[] = {
    CommandLineChoice("never", NEVER_DO_SHAFT_CULLING, "No shaft culling"),
    CommandLineChoice("refinement", DO_SHAFT_CULLING_FOR_REFINEMENT, "Shaft culling for the refinement"),
    CommandLineChoice("always", ALWAYS_DO_SHAFT_CULLING, "Shaft culling for every visibility test")
};

const CommandLineChoice GalerkinOptions::CLUSTERING_STRATEGIES[] = {
    CommandLineChoice("isotropic", ISOTROPIC, "Isotropic clusters"),
    CommandLineChoice("oriented", ORIENTED, "Oriented clusters"),
    CommandLineChoice("z-visibility", Z_VISIBILITY, "Clusters with z-buffer visibility")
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
        state.setGalerkinIterationMethod((GalerkinIterationMethod)(iterationMethod.getValue()));
    }
    if ( shaftCulling.isGiven() ) {
        state.setShaftCullMode((GalerkinShaftCullMode)(shaftCulling.getValue()));
    }
    if ( clusteringStrategy.isGiven() ) {
        state.setClusteringStrategy((GalerkinClusteringStrategy)(clusteringStrategy.getValue()));
    }
    if ( hierarchical.isGiven() ) {
        state.setHierarchical(hierarchical.getValue());
    }
    if ( lazyLinking.isGiven() ) {
        state.setLazyLinking(lazyLinking.getValue());
    }
    if ( clustering.isGiven() ) {
        state.setClustered(clustering.getValue());
    }
    if ( importance.isGiven() ) {
        state.setImportanceDriven(importance.getValue());
    }
    if ( ambient.isGiven() ) {
        state.setUseAmbientRadiance(ambient.getValue());
    }
    if ( linkErrorThreshold.isGiven() ) {
        state.setRelLinkErrorThreshold(linkErrorThreshold.getValue());
    }
    if ( minimumElementArea.isGiven() ) {
        state.setRelMinElemArea(minimumElementArea.getValue());
    }
}

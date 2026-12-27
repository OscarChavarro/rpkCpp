#include "options/GalerkinOptions.h"

const CommandLineChoice GalerkinOptions::ITERATION_METHODS[] = {
    {"jacobi", GalerkinIterationMethod::JACOBI, "Jacobi iterations (gathering)"},
    {"gauss-seidel", GalerkinIterationMethod::GAUSS_SEIDEL, "Gauss-Seidel iterations (gathering)"},
    {"southwell", GalerkinIterationMethod::SOUTH_WELL, "Southwell iterations (shooting)"},
    {"parallel-jacobi", GalerkinIterationMethod::PARALLEL_JACOBI, "Jacobi iterations on --threads threads"}
};

const CommandLineChoice GalerkinOptions::SHAFT_CULLING_MODES[] = {
    {"never", GalerkinShaftCullMode::NEVER_DO_SHAFT_CULLING, "No shaft culling"},
    {"refinement", GalerkinShaftCullMode::DO_SHAFT_CULLING_FOR_REFINEMENT, "Shaft culling for the refinement"},
    {"always", GalerkinShaftCullMode::ALWAYS_DO_SHAFT_CULLING, "Shaft culling for every visibility test"}
};

const CommandLineChoice GalerkinOptions::CLUSTERING_STRATEGIES[] = {
    {"isotropic", GalerkinClusteringStrategy::ISOTROPIC, "Isotropic clusters"},
    {"oriented", GalerkinClusteringStrategy::ORIENTED, "Oriented clusters"},
    {"z-visibility", GalerkinClusteringStrategy::Z_VISIBILITY, "Clusters with z-buffer visibility"}
};

GalerkinOptions::GalerkinOptions(const ChoiceOption &radianceMethod, int galerkinValue):
    CommandLineOptionGroup("galerkin", "Galerkin radiosity options"),
    iterationMethod("galerkin-iteration-method", "METHOD", "Iterative solution method.", ITERATION_METHODS,
        ITERATION_METHOD_COUNT, GalerkinIterationMethod::JACOBI),
    shaftCulling("galerkin-shaft-culling", "MODE", "Use of shaft culling in the visibility tests.",
        SHAFT_CULLING_MODES, SHAFT_CULLING_MODE_COUNT, GalerkinShaftCullMode::NEVER_DO_SHAFT_CULLING),
    clusteringStrategy("galerkin-clustering-strategy", "STRATEGY", "Strategy of the clusters.",
        CLUSTERING_STRATEGIES, CLUSTERING_STRATEGY_COUNT, GalerkinClusteringStrategy::ISOTROPIC),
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

java::String
GalerkinOptions::checkGpu() const {
    if ( iterationMethod.getValue() != GalerkinIterationMethod::JACOBI
      && iterationMethod.getValue() != GalerkinIterationMethod::PARALLEL_JACOBI ) {
        for ( int i = 0; i < ITERATION_METHOD_COUNT; i++ ) {
            if ( ITERATION_METHODS[i].getValue() == iterationMethod.getValue() ) {
                return java::String("--galerkin-iteration-method ") + ITERATION_METHODS[i].getName();
            }
        }
    }
    if ( !clustering.getValue() ) {
        return "--no-galerkin-clustering";
    }
    if ( clusteringStrategy.getValue() != GalerkinClusteringStrategy::ISOTROPIC ) {
        return java::String("--galerkin-clustering-strategy ")
            + (clusteringStrategy.getValue() == GalerkinClusteringStrategy::ORIENTED ? "oriented" : "z-visibility");
    }
    if ( shaftCulling.getValue() != GalerkinShaftCullMode::NEVER_DO_SHAFT_CULLING ) {
        return java::String("--galerkin-shaft-culling ")
            + (shaftCulling.getValue() == GalerkinShaftCullMode::ALWAYS_DO_SHAFT_CULLING ? "always" : "refinement");
    }
    return importance.getValue() ? "--galerkin-importance" : "";
}

void
GalerkinOptions::applyTo(GalerkinState &state) const {
    if ( iterationMethod.isGiven() ) {
        state.setGalerkinIterationMethod(static_cast<GalerkinIterationMethod>(iterationMethod.getValue()));
    }
    if ( shaftCulling.isGiven() ) {
        state.setShaftCullMode(static_cast<GalerkinShaftCullMode>(shaftCulling.getValue()));
    }
    if ( clusteringStrategy.isGiven() ) {
        state.setClusteringStrategy(static_cast<GalerkinClusteringStrategy>(clusteringStrategy.getValue()));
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

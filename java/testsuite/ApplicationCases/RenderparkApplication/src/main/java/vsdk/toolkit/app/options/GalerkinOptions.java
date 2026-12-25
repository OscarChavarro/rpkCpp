package vsdk.toolkit.app.options;

import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.DoubleOption;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinClusteringStrategy;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinShaftCullMode;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;

/**
The options of the Galerkin radiosity method
*/
public class GalerkinOptions extends CommandLineOptionGroup {
    private static final CommandLineChoice[] ITERATION_METHODS = {
        new CommandLineChoice("jacobi", GalerkinIterationMethod.JACOBI.ordinal(), "Jacobi iterations (gathering)"),
        new CommandLineChoice("gauss-seidel", GalerkinIterationMethod.GAUSS_SEIDEL.ordinal(),
            "Gauss-Seidel iterations (gathering)"),
        new CommandLineChoice("southwell", GalerkinIterationMethod.SOUTH_WELL.ordinal(),
            "Southwell iterations (shooting)"),
        new CommandLineChoice("parallel-jacobi", GalerkinIterationMethod.PARALLEL_JACOBI.ordinal(),
            "Jacobi iterations on --threads threads")
    };

    private static final CommandLineChoice[] SHAFT_CULLING_MODES = {
        new CommandLineChoice("never", GalerkinShaftCullMode.NEVER_DO_SHAFT_CULLING.ordinal(), "No shaft culling"),
        new CommandLineChoice("refinement", GalerkinShaftCullMode.DO_SHAFT_CULLING_FOR_REFINEMENT.ordinal(),
            "Shaft culling for the refinement"),
        new CommandLineChoice("always", GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING.ordinal(),
            "Shaft culling for every visibility test")
    };

    private static final CommandLineChoice[] CLUSTERING_STRATEGIES = {
        new CommandLineChoice("isotropic", GalerkinClusteringStrategy.ISOTROPIC.ordinal(), "Isotropic clusters"),
        new CommandLineChoice("oriented", GalerkinClusteringStrategy.ORIENTED.ordinal(), "Oriented clusters"),
        new CommandLineChoice("z-visibility", GalerkinClusteringStrategy.Z_VISIBILITY.ordinal(),
            "Clusters with z-buffer visibility")
    };

    private final ChoiceOption iterationMethod;
    private final ChoiceOption shaftCulling;
    private final ChoiceOption clusteringStrategy;
    private final FlagOption hierarchical;
    private final FlagOption lazyLinking;
    private final FlagOption clustering;
    private final FlagOption importance;
    private final FlagOption ambient;
    private final DoubleOption linkErrorThreshold;
    private final DoubleOption minimumElementArea;

    /**
    @param radianceMethod the option that selects the radiance method
    @param galerkinValue its value for the Galerkin method
    */
    public GalerkinOptions(ChoiceOption radianceMethod, int galerkinValue) {
        super("galerkin", "Galerkin radiosity options");
        iterationMethod = new ChoiceOption("galerkin-iteration-method", "METHOD", "Iterative solution method.",
            ITERATION_METHODS, GalerkinIterationMethod.JACOBI.ordinal());
        shaftCulling = new ChoiceOption("galerkin-shaft-culling", "MODE",
            "Use of shaft culling in the visibility tests.", SHAFT_CULLING_MODES,
            GalerkinShaftCullMode.NEVER_DO_SHAFT_CULLING.ordinal());
        clusteringStrategy = new ChoiceOption("galerkin-clustering-strategy", "STRATEGY", "Strategy of the clusters.",
            CLUSTERING_STRATEGIES, GalerkinClusteringStrategy.ISOTROPIC.ordinal());
        hierarchical = new FlagOption("galerkin-hierarchical", "Hierarchical refinement of the elements.", true, true);
        lazyLinking = new FlagOption("galerkin-lazy-linking", "Link the patches only when needed.", true, true);
        clustering = new FlagOption("galerkin-clustering", "Group the patches in clusters.", true, true);
        importance = new FlagOption("galerkin-importance", "View-importance-driven refinement.", false, true);
        ambient = new FlagOption("galerkin-ambient", "Add an ambient term to the radiance shown.", false, true);
        linkErrorThreshold = new DoubleOption("galerkin-link-error-threshold", "F",
            "Relative error threshold of the links.", 1e-5);
        minimumElementArea = new DoubleOption("galerkin-min-element-area", "F",
            "Relative area of the smallest element.", 1e-6);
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

    private static int toInt(boolean value) {
        return value ? 1 : 0;
    }

    /**
    Writes the options given into the state
    */
    public void applyTo(GalerkinState state) {
        if ( iterationMethod.isGiven() ) {
            state.setGalerkinIterationMethod(GalerkinIterationMethod.values()[iterationMethod.getValue()]);
        }
        if ( shaftCulling.isGiven() ) {
            state.setShaftCullMode(GalerkinShaftCullMode.values()[shaftCulling.getValue()]);
        }
        if ( clusteringStrategy.isGiven() ) {
            state.setClusteringStrategy(GalerkinClusteringStrategy.values()[clusteringStrategy.getValue()]);
        }
        if ( hierarchical.isGiven() ) {
            state.setHierarchical(hierarchical.getValue());
        }
        if ( lazyLinking.isGiven() ) {
            state.setLazyLinking(toInt(lazyLinking.getValue()));
        }
        if ( clustering.isGiven() ) {
            state.setClustered(toInt(clustering.getValue()));
        }
        if ( importance.isGiven() ) {
            state.setImportanceDriven(toInt(importance.getValue()));
        }
        if ( ambient.isGiven() ) {
            state.setUseAmbientRadiance(toInt(ambient.getValue()));
        }
        if ( linkErrorThreshold.isGiven() ) {
            state.setRelLinkErrorThreshold(linkErrorThreshold.getValue());
        }
        if ( minimumElementArea.isGiven() ) {
            state.setRelMinElemArea(minimumElementArea.getValue());
        }
    }
}

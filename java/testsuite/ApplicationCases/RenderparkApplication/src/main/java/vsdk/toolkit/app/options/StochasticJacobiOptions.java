package vsdk.toolkit.app.options;

import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.DoubleOption;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;
import vsdk.toolkit.raycasting.stochasticRaytracing.ElementHierarchyState;
import vsdk.toolkit.raycasting.stochasticRaytracing.HierarchyClusteringMode;
import vsdk.toolkit.raycasting.stochasticRaytracing.Sampler4DSequence;
import vsdk.toolkit.raycasting.stochasticRaytracing.StochasticRaytracingApproximation;
import vsdk.toolkit.raycasting.stochasticRaytracing.StochasticRelaxation;
import vsdk.toolkit.raycasting.stochasticRaytracing.WhatToShow;

/**
The options of the stochastic Jacobi radiosity method
*/
public class StochasticJacobiOptions extends CommandLineOptionGroup {
    private static final CommandLineChoice[] SEQUENCES = {
        new CommandLineChoice("pseudo-random", Sampler4DSequence.RANDOM.ordinal(), "drand48 pseudo-random numbers"),
        new CommandLineChoice("halton", Sampler4DSequence.HALTON.ordinal(), "Halton quasi-random sequence"),
        new CommandLineChoice("niederreiter", Sampler4DSequence.NIEDERREITER.ordinal(),
            "Niederreiter quasi-random sequence")
    };

    private static final CommandLineChoice[] APPROXIMATIONS = {
        new CommandLineChoice("constant", StochasticRaytracingApproximation.CONSTANT.ordinal(), "Constant radiance"),
        new CommandLineChoice("linear", StochasticRaytracingApproximation.LINEAR.ordinal(), "Linear radiance"),
        new CommandLineChoice("bilinear", StochasticRaytracingApproximation.BI_LINEAR.ordinal(),
            "Bilinear radiance"),
        new CommandLineChoice("quadratic", StochasticRaytracingApproximation.QUADRATIC.ordinal(),
            "Quadratic radiance"),
        new CommandLineChoice("cubic", StochasticRaytracingApproximation.CUBIC.ordinal(), "Cubic radiance")
    };

    private static final CommandLineChoice[] CLUSTERING_MODES = {
        new CommandLineChoice("none", HierarchyClusteringMode.NO_CLUSTERING.ordinal(), "No clusters"),
        new CommandLineChoice("isotropic", HierarchyClusteringMode.ISOTROPIC_CLUSTERING.ordinal(),
            "Isotropic clusters"),
        new CommandLineChoice("oriented", HierarchyClusteringMode.ORIENTED_CLUSTERING.ordinal(), "Oriented clusters")
    };

    private static final CommandLineChoice[] DISPLAYS = {
        new CommandLineChoice("total-radiance", WhatToShow.SHOW_TOTAL_RADIANCE.ordinal(), "Total radiance"),
        new CommandLineChoice("indirect-radiance", WhatToShow.SHOW_INDIRECT_RADIANCE.ordinal(), "Indirect radiance"),
        new CommandLineChoice("importance", WhatToShow.SHOW_IMPORTANCE.ordinal(), "View importance")
    };

    private final IntegerOption rayUnits;
    private final FlagOption bidirectional;
    private final FlagOption controlVariate;
    private final FlagOption indirectOnly;
    private final FlagOption importanceDriven;
    private final ChoiceOption samplingSequence;
    private final ChoiceOption approximation;
    private final FlagOption hierarchical;
    private final ChoiceOption clustering;
    private final DoubleOption hierarchyEpsilon;
    private final DoubleOption minimumElementArea;
    private final ChoiceOption display;
    private final FlagOption discardIncremental;
    private final FlagOption incrementalUsesImportance;
    private final FlagOption naiveMerging;
    private final FlagOption nonDiffuseFirstShot;
    private final IntegerOption initialLightSourceSamples;

    public StochasticJacobiOptions(ChoiceOption radianceMethod, int stochasticJacobiValue) {
        super("stochastic-jacobi", "Stochastic Jacobi radiosity options");
        rayUnits = new IntegerOption("stochastic-jacobi-ray-units", "N",
            "Rays of each iteration, in units of the number of patches.", 10);
        bidirectional = new FlagOption("stochastic-jacobi-bidirectional", "Use each ray in both directions.", false,
            true);
        controlVariate = new FlagOption("stochastic-jacobi-control-variate", "Constant control variate.", false,
            true);
        indirectOnly = new FlagOption("stochastic-jacobi-indirect-only", "Compute only the indirect illumination.",
            false, true);
        importanceDriven = new FlagOption("stochastic-jacobi-importance-driven", "View-importance-driven sampling.",
            false, true);
        samplingSequence = new ChoiceOption("stochastic-jacobi-sampling-sequence", "SEQUENCE",
            "Sequence of the ray samples.", SEQUENCES, Sampler4DSequence.NIEDERREITER.ordinal());
        approximation = new ChoiceOption("stochastic-jacobi-approximation", "ORDER",
            "Basis of the radiance on each element.", APPROXIMATIONS,
            StochasticRaytracingApproximation.CONSTANT.ordinal());
        hierarchical = new FlagOption("stochastic-jacobi-hierarchical", "Hierarchical refinement of the elements.",
            true, true);
        clustering = new ChoiceOption("stochastic-jacobi-clustering", "MODE", "Clusters of the element hierarchy.",
            CLUSTERING_MODES, HierarchyClusteringMode.ORIENTED_CLUSTERING.ordinal());
        hierarchyEpsilon = new DoubleOption("stochastic-jacobi-hierarchy-epsilon", "F",
            "Refinement threshold of the element hierarchy.", 5e-4);
        minimumElementArea = new DoubleOption("stochastic-jacobi-min-element-area", "F",
            "Relative area of the smallest element.", 1e-6);
        display = new ChoiceOption("stochastic-jacobi-display", "WHAT", "What the radiance image shows.", DISPLAYS,
            WhatToShow.SHOW_TOTAL_RADIANCE.ordinal());
        discardIncremental = new FlagOption("stochastic-jacobi-discard-incremental",
            "Discard the result of the first, incremental, steps.", false, true);
        incrementalUsesImportance = new FlagOption("stochastic-jacobi-incremental-uses-importance",
            "Use the view importance in the incremental steps too.", false, true);
        naiveMerging = new FlagOption("stochastic-jacobi-naive-merging",
            "Merge the incremental and regular results naively.", false, true);
        nonDiffuseFirstShot = new FlagOption("stochastic-jacobi-non-diffuse-first-shot",
            "Shoot the non-diffuse light first.", false, true);
        initialLightSourceSamples = new IntegerOption("stochastic-jacobi-initial-light-source-samples", "N",
            "Samples of each light source in the first shot.", 1000);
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

    private static int toInt(boolean value) {
        return value ? 1 : 0;
    }

    /**
    Writes the options given into the states of the method, after the
    method has set its defaults
    */
    public void applyTo(StochasticRelaxation relaxation, ElementHierarchyState hierarchy) {
        if ( rayUnits.isGiven() ) {
            relaxation.rayUnitsPerIt = rayUnits.getValue();
        }
        if ( bidirectional.isGiven() ) {
            relaxation.bidirectionalTransfers = toInt(bidirectional.getValue());
        }
        if ( controlVariate.isGiven() ) {
            relaxation.constantControlVariate = toInt(controlVariate.getValue());
        }
        if ( indirectOnly.isGiven() ) {
            relaxation.indirectOnly = toInt(indirectOnly.getValue());
        }
        if ( importanceDriven.isGiven() ) {
            relaxation.importanceDriven = toInt(importanceDriven.getValue());
        }
        if ( samplingSequence.isGiven() ) {
            relaxation.sequence = Sampler4DSequence.values()[samplingSequence.getValue()];
        }
        if ( approximation.isGiven() ) {
            relaxation.approximationOrderType = StochasticRaytracingApproximation.values()[approximation.getValue()];
        }
        if ( hierarchical.isGiven() ) {
            hierarchy.do_h_meshing = toInt(hierarchical.getValue());
        }
        if ( clustering.isGiven() ) {
            hierarchy.clustering = HierarchyClusteringMode.values()[clustering.getValue()];
        }
        if ( hierarchyEpsilon.isGiven() ) {
            hierarchy.epsilon = hierarchyEpsilon.getValue();
        }
        if ( minimumElementArea.isGiven() ) {
            hierarchy.minimumArea = minimumElementArea.getValue();
        }
        if ( display.isGiven() ) {
            relaxation.show = WhatToShow.values()[display.getValue()];
        }
        if ( discardIncremental.isGiven() ) {
            relaxation.discardIncremental = toInt(discardIncremental.getValue());
        }
        if ( incrementalUsesImportance.isGiven() ) {
            relaxation.incrementalUsesImportance = toInt(incrementalUsesImportance.getValue());
        }
        if ( naiveMerging.isGiven() ) {
            relaxation.naiveMerging = toInt(naiveMerging.getValue());
        }
        if ( nonDiffuseFirstShot.isGiven() ) {
            relaxation.doNonDiffuseFirstShot = toInt(nonDiffuseFirstShot.getValue());
        }
        if ( initialLightSourceSamples.isGiven() ) {
            relaxation.initialLightSourceSamples = initialLightSourceSamples.getValue();
        }
    }

    /**
    The sampling sequences, shared with the random walk options
    */
    public static CommandLineChoice[] getSequences() {
        return SEQUENCES.clone();
    }

    /**
    The approximations, shared with the random walk options
    */
    public static CommandLineChoice[] getApproximations() {
        return APPROXIMATIONS.clone();
    }
}

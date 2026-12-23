package vsdk.toolkit.app.options;

import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.DoubleOption;
import vsdk.toolkit.common.commandLineOptions.FileOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.DiscontinuityMeshingConfiguration;

/**
The options of --radiance-method discontinuity-meshing
*/
public class DiscontinuityMeshingOptions extends CommandLineOptionGroup {
    private static final CommandLineChoice[] DISCONTINUITY_MODES = {
        new CommandLineChoice("none",
            DiscontinuityMeshingConfiguration.DiscontinuityMode.NO_DISCONTINUITIES.ordinal(), "Bisection only"),
        new CommandLineChoice("d0",
            DiscontinuityMeshingConfiguration.DiscontinuityMode.CONTACT_DISCONTINUITIES.ordinal(),
            "Contact lines only"),
        new CommandLineChoice("events",
            DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES.ordinal(),
            "Contact lines and the EV and VE events of the sources")
    };

    private static final CommandLineChoice[] LOCAL_PASSES = {
        new CommandLineChoice("none", DiscontinuityMeshingConfiguration.LocalPass.NO_LOCAL_PASS.ordinal(),
            "No local pass: the radiance of the elements"),
        new CommandLineChoice("delaunay", DiscontinuityMeshingConfiguration.LocalPass.DELAUNAY_LOCAL_PASS.ordinal(),
            "Constrained Delaunay triangulation"),
        new CommandLineChoice("conforming",
            DiscontinuityMeshingConfiguration.LocalPass.CONFORMING_LOCAL_PASS.ordinal(),
            "Conforming Delaunay triangulation"),
        new CommandLineChoice("refined", DiscontinuityMeshingConfiguration.LocalPass.REFINED_LOCAL_PASS.ordinal(),
            "Delaunay refinement")
    };

    private static final CommandLineChoice[] SHADINGS = {
        new CommandLineChoice("a", DiscontinuityMeshingConfiguration.Shading.SHADING_A.ordinal(),
            "Radiance of the elements at the nodes"),
        new CommandLineChoice("b", DiscontinuityMeshingConfiguration.Shading.SHADING_B.ordinal(),
            "Point form factors to the sources of the links, times their visible fractions"),
        new CommandLineChoice("d", DiscontinuityMeshingConfiguration.Shading.SHADING_D.ordinal(),
            "As b, with the visibility of the discontinuity sources sampled at the nodes")
    };

    private final DoubleOption linkErrorThreshold;
    private final DoubleOption minimumElementArea;
    private final ChoiceOption discontinuities;
    private final ChoiceOption localPass;
    private final ChoiceOption shading;
    private final IntegerOption sourceLevels;
    private final FileOption segmentsOutput;
    private final FileOption elementsOutput;
    private final DoubleOption memoryLimit;

    /**
    @param radianceMethod the option that selects the radiance method
    @param discontinuityMeshingValue its value for the discontinuity meshing method
    @param defaults the configuration whose values are the defaults of the options
    */
    public DiscontinuityMeshingOptions(
        ChoiceOption radianceMethod,
        int discontinuityMeshingValue,
        DiscontinuityMeshingConfiguration defaults) {
        super("discontinuity-meshing", "Discontinuity meshing radiosity options");
        linkErrorThreshold = new DoubleOption("discontinuity-meshing-link-error-threshold", "F",
            "Error threshold of the links, relative to the largest self-emitted power of a patch.",
            defaults.getLinkErrorThreshold());
        minimumElementArea = new DoubleOption("discontinuity-meshing-min-element-area", "F",
            "Area of the smallest element that may be split, relative to the total area.",
            defaults.getMinimumElementArea());
        discontinuities = new ChoiceOption("discontinuity-meshing-discontinuities", "MODE",
            "Discontinuities located and followed by the element splits.", DISCONTINUITY_MODES,
            defaults.getDiscontinuities().ordinal());
        localPass = new ChoiceOption("discontinuity-meshing-local-pass", "METHOD",
            "Triangulation of the local pass, that interpolates the radiance with smooth shading.", LOCAL_PASSES,
            defaults.getLocalPass().ordinal());
        shading = new ChoiceOption("discontinuity-meshing-shading", "METHOD",
            "Radiance at the nodes of the local pass.", SHADINGS, defaults.getShading().ordinal());
        sourceLevels = new IntegerOption("discontinuity-meshing-source-levels", "N",
            "The sources up to this level cast discontinuities: 1, the emitters; 2, also the patches they light "
            + "directly; and so on.", defaults.getSourceLevels());
        segmentsOutput = new FileOption("discontinuity-meshing-segments-output",
            "Text file of the discontinuity segments of every patch, written after the location.",
            defaults.getSegmentsOutput());
        elementsOutput = new FileOption("discontinuity-meshing-elements-output",
            "Text file of the leaf elements of every patch and their radiance, written after every iteration.",
            defaults.getElementsOutput());
        memoryLimit = new DoubleOption("discontinuity-meshing-memory-limit", "GIB",
            "Resident memory of the process, in GiB, beyond which the solve stops with an error (exit status 3); "
            + "0: half of the physical memory.", defaults.getMemoryLimit());
        linkErrorThreshold.setMinimum(0.0);
        minimumElementArea.setMinimum(0.0);
        sourceLevels.setMinimum(1);
        memoryLimit.setMinimum(0.0);
        addOption(linkErrorThreshold);
        addOption(minimumElementArea);
        addOption(discontinuities);
        addOption(sourceLevels);
        addOption(localPass);
        addOption(shading);
        addOption(segmentsOutput);
        addOption(elementsOutput);
        addOption(memoryLimit);
        setRequirement(radianceMethod, discontinuityMeshingValue);
    }

    /**
    The configuration of the options given
    @param numberOfThreads the value of --threads
    */
    public DiscontinuityMeshingConfiguration createConfiguration(int numberOfThreads) {
        return new DiscontinuityMeshingConfiguration(
            numberOfThreads,
            linkErrorThreshold.getValue(),
            minimumElementArea.getValue(),
            DiscontinuityMeshingConfiguration.DiscontinuityMode.values()[discontinuities.getValue()],
            sourceLevels.getValue(),
            DiscontinuityMeshingConfiguration.LocalPass.values()[localPass.getValue()],
            DiscontinuityMeshingConfiguration.Shading.values()[shading.getValue()],
            segmentsOutput.getValue(),
            elementsOutput.getValue(),
            memoryLimit.getValue());
    }
}

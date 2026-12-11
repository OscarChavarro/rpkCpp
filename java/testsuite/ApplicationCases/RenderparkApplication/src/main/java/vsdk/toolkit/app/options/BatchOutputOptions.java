package vsdk.toolkit.app.options;

import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.FileOption;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;
import vsdk.toolkit.common.commandLineOptions.StringOption;

/**
The iterations of the batch computation and the files it writes
*/
public class BatchOutputOptions extends CommandLineOptionGroup {
    private final IntegerOption iterations;
    private final StringOption radianceImageOutput;
    private final StringOption radianceModelOutput;
    private final FileOption raytracingImageOutput;
    private final IntegerOption saveEvery;
    private final FlagOption saveLastOnly;
    private final FlagOption timings;

    public BatchOutputOptions() {
        super("batch", "Batch options");
        iterations = new IntegerOption("iterations", "N", "Iterations of the radiance method.", 1);
        radianceImageOutput = new StringOption("radiance-image-output", "FORMAT",
            "Image file of the radiance solution, a printf format that may take the iteration number (%d).", null);
        radianceModelOutput = new StringOption("radiance-model-output", "FORMAT",
            "VRML model file of the radiance solution, a printf format that may take the iteration number (%d).",
            null);
        raytracingImageOutput = new FileOption("raytracing-image-output",
            "Image file of the raytracing method, written after the last iteration.", null);
        saveEvery = new IntegerOption("save-every", "N",
            "Write the radiance image every N iterations (the model at every one).", 10);
        saveLastOnly = new FlagOption("save-last-only",
            "Write the radiance image and model only after the last iteration.", false, false);
        timings = new FlagOption("timings", "Print the time of each iteration and of the raytracing.", false, false);
        iterations.setMinimum(0);
        saveEvery.setMinimum(1);
        addOption(iterations);
        addOption(radianceImageOutput);
        addOption(radianceModelOutput);
        addOption(raytracingImageOutput);
        addOption(saveEvery);
        addOption(saveLastOnly);
        addOption(timings);
    }

    public int getIterations() {
        return iterations.getValue();
    }

    /**
    The printf format of the radiance image file; empty: no image
    */
    public String getRadianceImageOutput() {
        return radianceImageOutput.getValue();
    }

    /**
    The printf format of the radiance model file; empty: no model
    */
    public String getRadianceModelOutput() {
        return radianceModelOutput.getValue();
    }

    /**
    The raytracing image file; empty: no image
    */
    public String getRaytracingImageOutput() {
        return raytracingImageOutput.getValue();
    }

    public int getSaveEvery() {
        return saveEvery.getValue();
    }

    public boolean isSaveLastOnly() {
        return saveLastOnly.getValue();
    }

    public boolean isTimingsEnabled() {
        return timings.getValue();
    }
}

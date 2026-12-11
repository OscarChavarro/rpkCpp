package vsdk.toolkit.app.options;

import vsdk.toolkit.common.commandLineOptions.CommandLineDiagnostics;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.gui.WindowSystemOptions;

/**
RenderPark's command line: the parser and the option groups, declared once
(VITRAL's doc/commandLineOptions.md)
*/
public class RpkCommandLine {
    private static final String DESCRIPTION =
        "Computes the global illumination of an MGF scene with a radiance (world space) method, optionally followed "
        + "by a pixel-based raytracing method, and writes the images and models that the batch options ask for.";
    private static final String WINDOW_TITLE = "RPK";
    private static final int WINDOW_WIDTH = 1920;
    private static final int WINDOW_HEIGHT = 1200;

    private final CommandLineParser parser;
    private final GeneralOptions general;
    private final CameraOptions camera;
    private final RenderOptions render;
    private final ToneMapOptions toneMap;
    private final BatchOutputOptions batch;
    private final GalerkinOptions galerkin;
    private final StochasticJacobiOptions stochasticJacobi;
    private final RandomWalkOptions randomWalk;
    private final PhotonMapOptions photonMap;
    private final RayMattingOptions rayMatting;
    private final StochasticRaytracingOptions stochasticRaytracing;
    private final BidirectionalPathTracingOptions bidirectionalPathTracing;
    private final WindowSystemOptions window;
    private CommandLineParseResult result;

    public RpkCommandLine() {
        parser = new CommandLineParser("rpk", "[options] SCENE.mgf");
        general = new GeneralOptions();
        camera = new CameraOptions();
        render = new RenderOptions();
        toneMap = new ToneMapOptions();
        batch = new BatchOutputOptions();
        galerkin = new GalerkinOptions(general.getRadianceMethodOption(),
            GeneralOptions.RadianceMethodChoice.GALERKIN.ordinal());
        stochasticJacobi = new StochasticJacobiOptions(general.getRadianceMethodOption(),
            GeneralOptions.RadianceMethodChoice.STOCHASTIC_JACOBI.ordinal());
        randomWalk = new RandomWalkOptions(general.getRadianceMethodOption(),
            GeneralOptions.RadianceMethodChoice.RANDOM_WALK.ordinal());
        photonMap = new PhotonMapOptions(general.getRadianceMethodOption(),
            GeneralOptions.RadianceMethodChoice.PHOTON_MAP.ordinal());
        rayMatting = new RayMattingOptions(general.getRaytracingMethodOption(),
            GeneralOptions.RaytracingMethodChoice.RAY_MATTING.ordinal());
        stochasticRaytracing = new StochasticRaytracingOptions(general.getRaytracingMethodOption(),
            GeneralOptions.RaytracingMethodChoice.STOCHASTIC_RAYTRACING.ordinal());
        bidirectionalPathTracing = new BidirectionalPathTracingOptions(general.getRaytracingMethodOption(),
            GeneralOptions.RaytracingMethodChoice.BIDIRECTIONAL_PATH_TRACING.ordinal());
        window = new WindowSystemOptions(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE, false);
        result = new CommandLineParseResult();
        parser.setDescription(DESCRIPTION);
        parser.setOperandCount(1, 1);
        parser.enablePrintConfiguration();
        parser.addGroup(general);
        parser.addGroup(camera);
        parser.addGroup(render);
        parser.addGroup(toneMap);
        parser.addGroup(batch);
        parser.addGroup(galerkin);
        parser.addGroup(stochasticJacobi);
        parser.addGroup(randomWalk);
        parser.addGroup(photonMap);
        parser.addGroup(rayMatting);
        parser.addGroup(stochasticRaytracing);
        parser.addGroup(bidirectionalPathTracing);
        parser.addGroup(window);
    }

    /**
    The checks that need more than one option
    */
    private void checkValues(double epsilon) {
        final CommandLineDiagnostics diagnostics = result.getDiagnostics();
        final String cameraProblem = camera.checkView(epsilon);
        if ( !cameraProblem.isEmpty() ) {
            diagnostics.addError(cameraProblem);
        }
        final String expressionProblem = bidirectionalPathTracing.checkExpressions();
        if ( !expressionProblem.isEmpty() ) {
            diagnostics.addError(expressionProblem);
        }
        if ( diagnostics.hasErrors() ) {
            result.setStatus(CommandLineParseResult.ParseStatus.ERROR_FOUND);
        }
    }

    /**
    Parses the command line and prints what it asks for: the help, the
    configuration, or the errors (doc/commandLineOptions.md)
    @param argv the arguments, the program name first
    @param exitCode one element, set to the exit code when this returns true
    @return true when the program must exit now with `exitCode[0]`
    */
    public boolean parse(int argc, String[] argv, double epsilon, int[] exitCode) {
        result = parser.parse(argc, argv);
        if ( result.getStatus() != CommandLineParseResult.ParseStatus.HELP_REQUESTED ) {
            checkValues(epsilon);
        }
        return CommandLineParser.reportOutcome(parser, result, exitCode);
    }

    /**
    The scene file, the only operand
    */
    public String getSceneFile() {
        return result.getOperand(0);
    }

    public GeneralOptions getGeneralOptions() {
        return general;
    }

    public CameraOptions getCameraOptions() {
        return camera;
    }

    public RenderOptions getRenderOptions() {
        return render;
    }

    public ToneMapOptions getToneMapOptions() {
        return toneMap;
    }

    public BatchOutputOptions getBatchOptions() {
        return batch;
    }

    public GalerkinOptions getGalerkinOptions() {
        return galerkin;
    }

    public StochasticJacobiOptions getStochasticJacobiOptions() {
        return stochasticJacobi;
    }

    public RandomWalkOptions getRandomWalkOptions() {
        return randomWalk;
    }

    public PhotonMapOptions getPhotonMapOptions() {
        return photonMap;
    }

    public RayMattingOptions getRayMattingOptions() {
        return rayMatting;
    }

    public StochasticRaytracingOptions getStochasticRaytracingOptions() {
        return stochasticRaytracing;
    }

    public BidirectionalPathTracingOptions getBidirectionalPathTracingOptions() {
        return bidirectionalPathTracing;
    }

    public WindowSystemOptions getWindowOptions() {
        return window;
    }
}

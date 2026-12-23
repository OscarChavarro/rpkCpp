package vsdk.toolkit.app.options;

import vsdk.toolkit.common.commandLineOptions.CommandLineDiagnostics;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.gui.WindowSystemOptions;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.DiscontinuityMeshingConfiguration;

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
    private final GeneralOptions generalOptions;
    private final CameraOptions cameraOptions;
    private final RenderOptions renderOptions;
    private final ToneMapOptions toneMapOptions;
    private final BatchOutputOptions batchOptions;
    private final GalerkinOptions galerkinOptions;
    private final DiscontinuityMeshingOptions discontinuityMeshingOptions;
    private final StochasticJacobiOptions stochasticJacobiOptions;
    private final RandomWalkOptions randomWalkOptions;
    private final PhotonMapOptions photonMapOptions;
    private final RayMattingOptions rayMattingOptions;
    private final StochasticRaytracingOptions stochasticRaytracingOptions;
    private final BidirectionalPathTracingOptions bidirectionalPathTracingOptions;
    private final WindowSystemOptions windowOptions;
    private CommandLineParseResult result;

    public RpkCommandLine() {
        parser = new CommandLineParser("rpk", "[options] SCENE.mgf");
        generalOptions = new GeneralOptions();
        cameraOptions = new CameraOptions();
        renderOptions = new RenderOptions();
        toneMapOptions = new ToneMapOptions();
        batchOptions = new BatchOutputOptions();
        galerkinOptions = new GalerkinOptions(generalOptions.getRadianceMethodOption(),
            GeneralOptions.RadianceMethodChoice.GALERKIN.ordinal());
        discontinuityMeshingOptions = new DiscontinuityMeshingOptions(generalOptions.getRadianceMethodOption(),
            GeneralOptions.RadianceMethodChoice.DISCONTINUITY_MESHING.ordinal(), new DiscontinuityMeshingConfiguration());
        stochasticJacobiOptions = new StochasticJacobiOptions(generalOptions.getRadianceMethodOption(),
            GeneralOptions.RadianceMethodChoice.STOCHASTIC_JACOBI.ordinal());
        randomWalkOptions = new RandomWalkOptions(generalOptions.getRadianceMethodOption(),
            GeneralOptions.RadianceMethodChoice.RANDOM_WALK.ordinal());
        photonMapOptions = new PhotonMapOptions(generalOptions.getRadianceMethodOption(),
            GeneralOptions.RadianceMethodChoice.PHOTON_MAP.ordinal());
        rayMattingOptions = new RayMattingOptions(generalOptions.getRaytracingMethodOption(),
            GeneralOptions.RaytracingMethodChoice.RAY_MATTING.ordinal());
        stochasticRaytracingOptions = new StochasticRaytracingOptions(generalOptions.getRaytracingMethodOption(),
            GeneralOptions.RaytracingMethodChoice.STOCHASTIC_RAYTRACING.ordinal());
        bidirectionalPathTracingOptions = new BidirectionalPathTracingOptions(generalOptions.getRaytracingMethodOption(),
            GeneralOptions.RaytracingMethodChoice.BIDIRECTIONAL_PATH_TRACING.ordinal());
        windowOptions = new WindowSystemOptions(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE, false);
        result = new CommandLineParseResult();
        parser.setDescription(DESCRIPTION);
        parser.setOperandCount(1, 1);
        parser.enablePrintConfiguration();
        parser.addGroup(generalOptions);
        parser.addGroup(cameraOptions);
        parser.addGroup(renderOptions);
        parser.addGroup(toneMapOptions);
        parser.addGroup(batchOptions);
        parser.addGroup(galerkinOptions);
        parser.addGroup(discontinuityMeshingOptions);
        parser.addGroup(stochasticJacobiOptions);
        parser.addGroup(randomWalkOptions);
        parser.addGroup(photonMapOptions);
        parser.addGroup(rayMattingOptions);
        parser.addGroup(stochasticRaytracingOptions);
        parser.addGroup(bidirectionalPathTracingOptions);
        parser.addGroup(windowOptions);
    }

    /**
    The checks that need more than one option
    */
    private void checkValues(double epsilon) {
        final CommandLineDiagnostics diagnostics = result.getDiagnostics();
        final String cameraProblem = cameraOptions.checkView(epsilon);
        if ( !cameraProblem.isEmpty() ) {
            diagnostics.addError(cameraProblem);
        }
        final String expressionProblem = bidirectionalPathTracingOptions.checkExpressions();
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
        return generalOptions;
    }

    public CameraOptions getCameraOptions() {
        return cameraOptions;
    }

    public RenderOptions getRenderOptions() {
        return renderOptions;
    }

    public ToneMapOptions getToneMapOptions() {
        return toneMapOptions;
    }

    public BatchOutputOptions getBatchOptions() {
        return batchOptions;
    }

    public GalerkinOptions getGalerkinOptions() {
        return galerkinOptions;
    }

    public DiscontinuityMeshingOptions getDiscontinuityMeshingOptions() {
        return discontinuityMeshingOptions;
    }

    public StochasticJacobiOptions getStochasticJacobiOptions() {
        return stochasticJacobiOptions;
    }

    public RandomWalkOptions getRandomWalkOptions() {
        return randomWalkOptions;
    }

    public PhotonMapOptions getPhotonMapOptions() {
        return photonMapOptions;
    }

    public RayMattingOptions getRayMattingOptions() {
        return rayMattingOptions;
    }

    public StochasticRaytracingOptions getStochasticRaytracingOptions() {
        return stochasticRaytracingOptions;
    }

    public BidirectionalPathTracingOptions getBidirectionalPathTracingOptions() {
        return bidirectionalPathTracingOptions;
    }

    public WindowSystemOptions getWindowOptions() {
        return windowOptions;
    }
}

package vsdk.toolkit.app.options;

import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.ColorRgbOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineChoice;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.scene.builder.ConstantColorBackground;
import vsdk.toolkit.scene.SceneAccelerationMethod;

/**
The options that are not of one radiance or raytracing method: image size,
scene reading, the methods, threads and background
*/
public class GeneralOptions extends CommandLineOptionGroup {
    /// Values of --radiance-method
    public enum RadianceMethodChoice {
        GALERKIN,
        STOCHASTIC_JACOBI,
        RANDOM_WALK,
        PHOTON_MAP,
        DISCONTINUITY_MESHING
    }

    /// Values of --raytracing-method
    public enum RaytracingMethodChoice {
        NO_RAYTRACING,
        RAY_CASTING,
        RAY_MATTING,
        STOCHASTIC_RAYTRACING,
        BIDIRECTIONAL_PATH_TRACING
    }

    private static final CommandLineChoice[] RADIANCE_METHODS = {
        new CommandLineChoice("galerkin", RadianceMethodChoice.GALERKIN.ordinal(), "Galerkin radiosity"),
        new CommandLineChoice("discontinuity-meshing", RadianceMethodChoice.DISCONTINUITY_MESHING.ordinal(),
            "Hierarchical radiosity with discontinuity meshing"),
        new CommandLineChoice("stochastic-jacobi", RadianceMethodChoice.STOCHASTIC_JACOBI.ordinal(),
            "Stochastic Jacobi radiosity"),
        new CommandLineChoice("random-walk", RadianceMethodChoice.RANDOM_WALK.ordinal(), "Random walk radiosity"),
        new CommandLineChoice("photon-map", RadianceMethodChoice.PHOTON_MAP.ordinal(), "Photon map")
    };

    // The names in the second column of the comments are the ones of Raytrace.rayTraceCreate
    private static final CommandLineChoice[] RAYTRACING_METHODS = {
        new CommandLineChoice("none", RaytracingMethodChoice.NO_RAYTRACING.ordinal(),
            "No pixel-based radiance computation"),
        new CommandLineChoice("ray-casting", RaytracingMethodChoice.RAY_CASTING.ordinal(),
            "Ray casting of the radiance solution"),
        new CommandLineChoice("ray-matting", RaytracingMethodChoice.RAY_MATTING.ordinal(), "Ray matting"),
        new CommandLineChoice("stochastic-raytracing", RaytracingMethodChoice.STOCHASTIC_RAYTRACING.ordinal(),
            "Stochastic raytracing and final gathers"),
        new CommandLineChoice("bidirectional-path-tracing",
            RaytracingMethodChoice.BIDIRECTIONAL_PATH_TRACING.ordinal(), "Bidirectional path tracing")
    };

    private static final String THREADS_DESCRIPTION = "Threads of --galerkin-iteration-method parallel-jacobi and "
        + "of --radiance-method discontinuity-meshing (0: one per processor) and of the final pass of "
        + "--raytracing-method stochastic-raytracing over a random walk solution (0 or 1: none).";

    private static final CommandLineChoice[] SCENE_ACCELERATIONS = {
        new CommandLineChoice("wald2007", SceneAccelerationMethod.WALD2007_ACCELERATION.ordinal(),
            "Binned SAH bounding volume hierarchy"),
        new CommandLineChoice("voxel", SceneAccelerationMethod.VOXEL_ACCELERATION.ordinal(),
            "RenderPark's voxel grid"),
        new CommandLineChoice("bruteforce", SceneAccelerationMethod.BRUTE_FORCE_ACCELERATION.ordinal(),
            "No spatial index: every patch is tested")
    };

    private final IntegerOption width;
    private final IntegerOption height;
    private final IntegerOption lightQuarterCircleDivs;
    private final IntegerOption reflectorQuarterCircleDivs;
    private final FlagOption forceOneSided;
    private final FlagOption monochrome;
    private final FlagOption visualDebugger;
    private final ChoiceOption sceneAcceleration;
    private final ColorRgbOption backgroundColor;
    private final IntegerOption threads;
    private final ChoiceOption radianceMethodOption;
    private final ChoiceOption raytracingMethodOption;

    public GeneralOptions() {
        super("general", "General options");
        width = new IntegerOption("width", "N", "Width of the images, in pixels.", 1920);
        height = new IntegerOption("height", "N", "Height of the images, in pixels.", 1080);
        lightQuarterCircleDivs = new IntegerOption("quarter-circle-divisions-lights", "N",
            "Segments of a quarter circle when the MGF curved surfaces of emitting materials (lights) are " +
            "tessellated. With other divisions than the reflectors' ones, a light keeps the power it has with " +
            "those.", 4);
        reflectorQuarterCircleDivs = new IntegerOption("quarter-circle-divisions-reflectors", "N",
            "Segments of a quarter circle when the MGF curved surfaces of the other materials (reflectors) are " +
            "tessellated.", 4);
        forceOneSided = new FlagOption("force-one-sided", "Take every MGF surface as one-sided.", true, true);
        monochrome = new FlagOption("monochrome", "Convert the colors of the MGF materials to gray.", false, false);
        visualDebugger = new FlagOption("visual-debugger",
            "Open the interactive OpenGL viewer after the computation.", false, false);
        sceneAcceleration = new ChoiceOption("scene-acceleration", "METHOD",
            "Spatial index of the ray queries against the scene.", SCENE_ACCELERATIONS,
            SceneAccelerationMethod.WALD2007_ACCELERATION.ordinal());
        backgroundColor = new ColorRgbOption("background-color", "R G B",
            "Color of a uniform background; without it there is no background.");
        threads = new IntegerOption("threads", "N", THREADS_DESCRIPTION, 0);
        radianceMethodOption = new ChoiceOption("radiance-method", "METHOD",
            "Method of the radiance (world space) solution.", RADIANCE_METHODS,
            RadianceMethodChoice.GALERKIN.ordinal());
        raytracingMethodOption = new ChoiceOption("raytracing-method", "METHOD",
            "Method of the pixel-based radiance computation.", RAYTRACING_METHODS,
            RaytracingMethodChoice.NO_RAYTRACING.ordinal());
        width.setMinimum(1);
        height.setMinimum(1);
        lightQuarterCircleDivs.setMinimum(1);
        reflectorQuarterCircleDivs.setMinimum(1);
        backgroundColor.setRange(0.0, 1.0);
        threads.setMinimum(0);
        radianceMethodOption.setRequired();
        addOption(width);
        addOption(height);
        addOption(lightQuarterCircleDivs);
        addOption(reflectorQuarterCircleDivs);
        addOption(forceOneSided);
        addOption(monochrome);
        addOption(visualDebugger);
        addOption(sceneAcceleration);
        addOption(backgroundColor);
        addOption(threads);
        addOption(radianceMethodOption);
        addOption(raytracingMethodOption);
    }

    public int getWidth() {
        return width.getValue();
    }

    public int getHeight() {
        return height.getValue();
    }

    public int getLightQuarterCircleDivs() {
        return lightQuarterCircleDivs.getValue();
    }

    public int getReflectorQuarterCircleDivs() {
        return reflectorQuarterCircleDivs.getValue();
    }

    public boolean isForceOneSided() {
        return forceOneSided.getValue();
    }

    public boolean isMonochrome() {
        return monochrome.getValue();
    }

    public boolean isVisualDebuggerEnabled() {
        return visualDebugger.getValue();
    }

    public SceneAccelerationMethod getSceneAcceleration() {
        return SceneAccelerationMethod.values()[sceneAcceleration.getValue()];
    }

    /**
    The background of --background-color, or null without it
    */
    public RpkBackground createBackground() {
        if ( !backgroundColor.hasValue() ) {
            return null;
        }
        return new ConstantColorBackground(backgroundColor.getValue());
    }

    public int getThreads() {
        return threads.getValue();
    }

    public RadianceMethodChoice getRadianceMethod() {
        return RadianceMethodChoice.values()[radianceMethodOption.getValue()];
    }

    public RaytracingMethodChoice getRaytracingMethod() {
        return RaytracingMethodChoice.values()[raytracingMethodOption.getValue()];
    }

    /**
    The name of the raytracer for `Raytrace.rayTraceCreate`
    ("none", "RayCasting", "RayMatting", "StochasticRaytracing",
    "BidirectionalPathTracing")
    */
    public String getRaytracerName() {
        switch ( getRaytracingMethod() ) {
            case RAY_CASTING:
                return "RayCasting";
            case RAY_MATTING:
                return "RayMatting";
            case STOCHASTIC_RAYTRACING:
                return "StochasticRaytracing";
            case BIDIRECTIONAL_PATH_TRACING:
                return "BidirectionalPathTracing";
            default:
                return "none";
        }
    }

    public ChoiceOption getRadianceMethodOption() {
        return radianceMethodOption;
    }

    public ChoiceOption getRaytracingMethodOption() {
        return raytracingMethodOption;
    }
}

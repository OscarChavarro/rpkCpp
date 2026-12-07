package vsdk.toolkit.app.options;

import vsdk.toolkit.common.commandLineOptions.OptionBase;
import vsdk.toolkit.common.commandLineOptions.OptionGroup;
import vsdk.toolkit.common.commandLineOptions.OptionParser;
import vsdk.toolkit.common.commandLineOptions.TypedOption;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.camera.Camera;

/**
Camera options: -eyepoint, -center, -updir and -fov. The field of view is
RenderPark's, half the angle on the smaller side of the image in degrees.
*/
public final class OptionsGroupCamera {
    private static final double DEFAULT_CAMERA_FIELD_OF_VIEW = 22.5;
    private static final Vector3Dd DEFAULT_CAMERA_EYE_POSITION = new Vector3Dd(10.0, 0.0, 0.0);
    private static final Vector3Dd DEFAULT_CAMERA_LOOK_POSITION = new Vector3Dd(0.0, 0.0, 0.0);
    private static final Vector3Dd DEFAULT_CAMERA_UP_DIRECTION = new Vector3Dd(0.0, 0.0, 1.0);

    // Values read by the camera options
    private static Vector3Dd eyePositionOption = new Vector3Dd();
    private static Vector3Dd lookPositionOption = new Vector3Dd();
    private static Vector3Dd upDirectionOption = new Vector3Dd();
    private static double fieldOfViewOption = 0.0;

    /**
    Places the camera at the eye position looking at the look position, with
    the up direction made orthogonal to the viewing direction, the viewport
    of the image and the vertical field of view that gives the RenderPark
    field of view (half the angle on the smaller image side, in degrees)
    */
    private static boolean setCamera(
        Camera camera,
        Vector3Dd eyePosition,
        Vector3Dd lookPosition,
        Vector3Dd upDirection,
        double fieldOfView,
        int imageWidth,
        int imageHeight,
        double epsilon)
    {
        final Vector3Dd viewDirection = lookPosition.subtract(eyePosition);
        if ( viewDirection.length() < epsilon ) {
            Logger.reportMessage("OptionsGroupCamera", Logger.ERROR, "setCamera", "eye point and look-point coincide");
            return false;
        }
        if ( viewDirection.crossProduct(upDirection).length() < epsilon * viewDirection.length() ) {
            Logger.reportMessage("OptionsGroupCamera", Logger.ERROR, "setCamera", "up-direction and viewing direction coincide");
            return false;
        }

        // The camera field of view is the full vertical angle
        double verticalFov = fieldOfView;
        if ( imageWidth < imageHeight ) {
            verticalFov = Math.atan(Math.tan(fieldOfView * Math.PI / 180.0) *
                (double)imageHeight / (double)imageWidth) * 180.0 / Math.PI;
        }

        camera.setPosition(eyePosition);
        camera.setFocusedPositionDirect(lookPosition);
        camera.setUpMaintainingOrthogonality(upDirection);
        camera.setFov(2.0 * verticalFov);
        camera.updateViewportResize(imageWidth, imageHeight);
        return true;
    }

    private static boolean parseVector3(
        int argc,
        String[] argv,
        TypedOption.MutableValue<Vector3Dd> value)
    {
        if (argc < 3 || argv == null || argv[0] == null || argv[1] == null || argv[2] == null) {
            return false;
        }
        try {
            value.value = value.value.withX(Double.parseDouble(argv[0]));
            value.value = value.value.withY(Double.parseDouble(argv[1]));
            value.value = value.value.withZ(Double.parseDouble(argv[2]));
            return true;
        }
        catch (NumberFormatException e) {
            return false;
        }
    }

    public static void cameraParseOptions(
        int[] argc,
        String[] argv,
        Camera camera,
        int imageWidth,
        int imageHeight,
        double epsilon)
    {
        TypedOption<Vector3Dd> eyePointOpt = new TypedOption<>(
            "-eyepoint",
            TypedOption.reference(() -> eyePositionOption, v -> eyePositionOption = v),
            3,
            null,
            OptionsGroupCamera::parseVector3);
        TypedOption<Vector3Dd> centerOpt = new TypedOption<>(
            "-center",
            TypedOption.reference(() -> lookPositionOption, v -> lookPositionOption = v),
            3,
            null,
            OptionsGroupCamera::parseVector3);
        TypedOption<Vector3Dd> upDirOpt = new TypedOption<>(
            "-updir",
            TypedOption.reference(() -> upDirectionOption, v -> upDirectionOption = v),
            3,
            null,
            OptionsGroupCamera::parseVector3);
        TypedOption<Double> fovOpt = new TypedOption<>(
            "-fov",
            TypedOption.reference(() -> fieldOfViewOption, v -> fieldOfViewOption = v),
            1,
            null,
            null);
        OptionBase[] cameraOptions = new OptionBase[] {
            TypedOption.REGISTER_OPTION(eyePointOpt, 4),
            TypedOption.REGISTER_OPTION(centerOpt, 4),
            TypedOption.REGISTER_OPTION(upDirOpt, 3),
            TypedOption.REGISTER_OPTION(fovOpt, 4)
        };

        eyePositionOption = DEFAULT_CAMERA_EYE_POSITION;
        lookPositionOption = DEFAULT_CAMERA_LOOK_POSITION;
        upDirectionOption = DEFAULT_CAMERA_UP_DIRECTION;
        fieldOfViewOption = DEFAULT_CAMERA_FIELD_OF_VIEW;
        OptionGroup[] cameraGroups = new OptionGroup[] {
            new OptionGroup("camera", cameraOptions, 4)
        };
        OptionParser.parse(argc, argv, cameraGroups, 1);

        if ( !setCamera(camera, eyePositionOption, lookPositionOption, upDirectionOption, fieldOfViewOption,
                        imageWidth, imageHeight, epsilon) ) {
            setCamera(camera, DEFAULT_CAMERA_EYE_POSITION, DEFAULT_CAMERA_LOOK_POSITION, DEFAULT_CAMERA_UP_DIRECTION,
                      DEFAULT_CAMERA_FIELD_OF_VIEW, imageWidth, imageHeight, epsilon);
        }
    }
}

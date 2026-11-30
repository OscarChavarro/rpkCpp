package vsdk.toolkit.app.options;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.commandLineOptions.OptionBase;
import vsdk.toolkit.common.commandLineOptions.OptionGroup;
import vsdk.toolkit.common.commandLineOptions.OptionParser;
import vsdk.toolkit.common.commandLineOptions.TypedOption;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.scene.Camera;

public final class OptionsGroupCamera {
    private static final double DEFAULT_CAMERA_FIELD_OF_VIEW = 22.5;
    private static final Vector3Dd DEFAULT_CAMERA_EYE_POSITION = new Vector3Dd(10.0, 0.0, 0.0);
    private static final Vector3Dd DEFAULT_CAMERA_LOOK_POSITION = new Vector3Dd(0.0, 0.0, 0.0);
    private static final Vector3Dd DEFAULT_CAMERA_UP_DIRECTION = new Vector3Dd(0.0, 0.0, 1.0);
    private static final ColorRgb DEFAULT_BACKGROUND_COLOR = new ColorRgb(0.0, 0.0, 0.0);
    private static Camera cameraState = new Camera();

    private static void cameraSetEyePositionOption(TypedOption.MutableValue<Vector3Dd> val) {
        cameraState.setEyePosition((double)val.value.x(), (double)val.value.y(), (double)val.value.z(), VSDK.EPSILON);
    }

    private static void cameraSetLookPositionOption(TypedOption.MutableValue<Vector3Dd> val) {
        cameraState.setLookPosition((double)val.value.x(), (double)val.value.y(), (double)val.value.z(), VSDK.EPSILON);
    }

    private static void cameraSetUpDirectionOption(TypedOption.MutableValue<Vector3Dd> val) {
        cameraState.setUpDirection((double)val.value.x(), (double)val.value.y(), (double)val.value.z(), VSDK.EPSILON);
    }

    private static void cameraSetFieldOfViewOption(TypedOption.MutableValue<Double> val) {
        cameraState.setFieldOfView(val.value, VSDK.EPSILON);
    }

    private static void cameraDefaults(Camera camera, int imageWidth, int imageHeight, double epsilon) {
        Vector3Dd eyePosition = new Vector3Dd(DEFAULT_CAMERA_EYE_POSITION.x(), DEFAULT_CAMERA_EYE_POSITION.y(), DEFAULT_CAMERA_EYE_POSITION.z());
        Vector3Dd lookPosition = new Vector3Dd(DEFAULT_CAMERA_LOOK_POSITION.x(), DEFAULT_CAMERA_LOOK_POSITION.y(), DEFAULT_CAMERA_LOOK_POSITION.z());
        Vector3Dd upDirection = new Vector3Dd(DEFAULT_CAMERA_UP_DIRECTION.x(), DEFAULT_CAMERA_UP_DIRECTION.y(), DEFAULT_CAMERA_UP_DIRECTION.z());
        ColorRgb backgroundColorSelected = new ColorRgb(
            DEFAULT_BACKGROUND_COLOR.getR(),
            DEFAULT_BACKGROUND_COLOR.getG(),
            DEFAULT_BACKGROUND_COLOR.getB());

        camera.set(
            eyePosition,
            lookPosition,
            upDirection,
            DEFAULT_CAMERA_FIELD_OF_VIEW,
            imageWidth,
            imageHeight,
            backgroundColorSelected, epsilon);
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
            TypedOption.reference(() -> cameraState.eyePosition, v -> cameraState.eyePosition = v),
            3,
            OptionsGroupCamera::cameraSetEyePositionOption,
            OptionsGroupCamera::parseVector3);
        TypedOption<Vector3Dd> centerOpt = new TypedOption<>(
            "-center",
            TypedOption.reference(() -> cameraState.lookPosition, v -> cameraState.lookPosition = v),
            3,
            OptionsGroupCamera::cameraSetLookPositionOption,
            OptionsGroupCamera::parseVector3);
        TypedOption<Vector3Dd> upDirOpt = new TypedOption<>(
            "-updir",
            TypedOption.reference(() -> cameraState.upDirection, v -> cameraState.upDirection = v),
            3,
            OptionsGroupCamera::cameraSetUpDirectionOption,
            OptionsGroupCamera::parseVector3);
        TypedOption<Double> fovOpt = new TypedOption<>(
            "-fov",
            TypedOption.reference(() -> cameraState.fieldOfVision, v -> cameraState.fieldOfVision = v),
            1,
            OptionsGroupCamera::cameraSetFieldOfViewOption,
            null);
        OptionBase[] cameraOptions = new OptionBase[] {
            TypedOption.REGISTER_OPTION(eyePointOpt, 4),
            TypedOption.REGISTER_OPTION(centerOpt, 4),
            TypedOption.REGISTER_OPTION(upDirOpt, 3),
            TypedOption.REGISTER_OPTION(fovOpt, 4)
        };

        OptionsGroupCamera.cameraDefaults(cameraState, imageWidth, imageHeight, epsilon);
        OptionGroup[] cameraGroups = new OptionGroup[] {
            new OptionGroup("camera", cameraOptions, 4)
        };
        OptionParser.parse(argc, argv, cameraGroups, 1);
        camera.set(
            cameraState.eyePosition,
            cameraState.lookPosition,
            cameraState.upDirection,
            cameraState.fieldOfVision,
            cameraState.xSize,
            cameraState.ySize,
            cameraState.background, epsilon);
    }
}

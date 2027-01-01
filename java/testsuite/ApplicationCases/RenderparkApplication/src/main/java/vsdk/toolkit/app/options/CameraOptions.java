package vsdk.toolkit.app.options;

import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.DoubleOption;
import vsdk.toolkit.common.commandLineOptions.Vector3DdOption;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;

/**
The view of the images. The field of view is RenderPark's: half the angle on
the shorter side of the image, in degrees.
*/
public class CameraOptions extends CommandLineOptionGroup {
    private static final double DEFAULT_FIELD_OF_VIEW = 22.5;

    private final Vector3DdOption position;
    private final Vector3DdOption focus;
    private final Vector3DdOption up;
    private final DoubleOption fieldOfView;

    public CameraOptions() {
        super("camera", "Camera options");
        position = new Vector3DdOption("camera-position", "X Y Z", "Position of the eye.",
            new Vector3Dd(10.0, 0.0, 0.0));
        focus = new Vector3DdOption("camera-focus", "X Y Z", "Point the camera looks at.",
            new Vector3Dd(0.0, 0.0, 0.0));
        up = new Vector3DdOption("camera-up", "X Y Z", "Up direction of the view.", new Vector3Dd(0.0, 0.0, 1.0));
        fieldOfView = new DoubleOption("camera-fov", "DEGREES",
            "Half of the field of view, along the shorter side of the image.", DEFAULT_FIELD_OF_VIEW);
        fieldOfView.setRange(0.0, 90.0);
        addOption(position);
        addOption(focus);
        addOption(up);
        addOption(fieldOfView);
    }

    /**
    @return empty when the view is valid; else the problem (a position
    equal to the focus, or an up direction parallel to the view)
    */
    public String checkView(double epsilon) {
        final Vector3Dd viewDirection = focus.getValue().subtract(position.getValue());
        if ( viewDirection.length() < epsilon ) {
            return "the camera position and focus coincide (--camera-position, --camera-focus)";
        }
        if ( viewDirection.crossProduct(up.getValue()).length() < epsilon * viewDirection.length() ) {
            return "the camera up direction is parallel to the view (--camera-up)";
        }
        return "";
    }

    /**
    Sets the view on the camera, for images `imageWidth` x `imageHeight`
    pixels; the view must be valid (`checkView`)
    */
    public void applyTo(Camera camera, int imageWidth, int imageHeight) {
        // The camera field of view is the full vertical angle
        final double fov = fieldOfView.getValue();
        double verticalFov = fov;
        if ( imageWidth < imageHeight ) {
            verticalFov = Math.atan(Math.tan(fov * Math.PI / 180.0) *
                (double)imageHeight / (double)imageWidth) * 180.0 / Math.PI;
        }
        camera.setPosition(position.getValue());
        camera.setFocusedPositionDirect(focus.getValue());
        camera.setUpMaintainingOrthogonality(up.getValue());
        camera.setFov(2.0 * verticalFov);
        camera.updateViewportResize(imageWidth, imageHeight);
    }
}

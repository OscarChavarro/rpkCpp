import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import { DoubleOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/DoubleOption";
import { Vector3DdOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/Vector3DdOption";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { Camera } from "@vitral/base/vsdk/toolkit/environment/camera/Camera";

/**
The view of the images
*/
export class CameraOptions extends CommandLineOptionGroup {
  private static readonly DEFAULT_FIELD_OF_VIEW = 22.5;
  private readonly position: Vector3DdOption;
  private readonly focus: Vector3DdOption;
  private readonly up: Vector3DdOption;
  private readonly fieldOfView: DoubleOption;

  public constructor() {
    super("camera", "Camera options");
    this.position = new Vector3DdOption("camera-position", "X Y Z", "Position of the eye.",
      new Vector3Dd(10.0, 0.0, 0.0));
    this.focus = new Vector3DdOption("camera-focus", "X Y Z", "Point the camera looks at.",
      new Vector3Dd(0.0, 0.0, 0.0));
    this.up = new Vector3DdOption("camera-up", "X Y Z", "Up direction of the view.", new Vector3Dd(0.0, 0.0, 1.0));
    this.fieldOfView = new DoubleOption("camera-fov", "DEGREES",
      "Half of the field of view, along the shorter side of the image.", CameraOptions.DEFAULT_FIELD_OF_VIEW);
    this.fieldOfView.setRange(0.0, 90.0);
    this.addOption(this.position);
    this.addOption(this.focus);
    this.addOption(this.up);
    this.addOption(this.fieldOfView);
  }

  /**
  @return empty when the view is valid; else the problem (a position
  equal to the focus, or an up direction parallel to the view)
  */
  public checkView(epsilon: number): string {
    const viewDirection = this.focus.getValue().subtract(this.position.getValue());
    if (viewDirection.length() < epsilon) {
      return "the camera position and focus coincide (--camera-position, --camera-focus)";
    }
    if (viewDirection.crossProduct(this.up.getValue()).length() < epsilon * viewDirection.length()) {
      return "the camera up direction is parallel to the view (--camera-up)";
    }
    return "";
  }

  /**
  Sets the view on the camera, for images `imageWidth` x `imageHeight`
  pixels; the view must be valid (`checkView`)
  */
  public applyTo(camera: Camera, imageWidth: number, imageHeight: number): void {
    // The camera field of view is the full vertical angle
    const fov = this.fieldOfView.getValue();
    let verticalFov = fov;
    if (imageWidth < imageHeight) {
      verticalFov = globalThis.Math.atan(globalThis.Math.tan(fov * globalThis.Math.PI / 180.0)
        * imageHeight / imageWidth) * 180.0 / globalThis.Math.PI;
    }
    camera.setPosition(this.position.getValue());
    camera.setFocusedPositionDirect(this.focus.getValue());
    camera.setUpMaintainingOrthogonality(this.up.getValue());
    camera.setFov(2.0 * verticalFov);
    camera.updateViewportResize(imageWidth, imageHeight);
  }
}

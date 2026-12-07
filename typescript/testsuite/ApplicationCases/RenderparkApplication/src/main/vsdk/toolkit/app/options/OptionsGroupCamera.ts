import { OptionBase } from "rpk-base/dist/vsdk/toolkit/common/commandLineOptions/OptionBase";
import { OptionGroup } from "rpk-base/dist/vsdk/toolkit/common/commandLineOptions/OptionGroup";
import { OptionParser } from "rpk-base/dist/vsdk/toolkit/common/commandLineOptions/OptionParser";
import { TypedOption } from "rpk-base/dist/vsdk/toolkit/common/commandLineOptions/TypedOption";
import { Vector3Dd } from "vitral/dist/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { Logger } from "vitral/dist/vsdk/toolkit/common/logging/Logger";
import { Camera } from "vitral/dist/vsdk/toolkit/environment/camera/Camera";

/**
Camera options: -eyepoint, -center, -updir and -fov. The field of view is
RenderPark's, half the angle on the smaller side of the image in degrees.
*/
export class OptionsGroupCamera {
  private static readonly DEFAULT_CAMERA_FIELD_OF_VIEW = 22.5;
  private static readonly DEFAULT_CAMERA_EYE_POSITION = new Vector3Dd(10.0, 0.0, 0.0);
  private static readonly DEFAULT_CAMERA_LOOK_POSITION = new Vector3Dd(0.0, 0.0, 0.0);
  private static readonly DEFAULT_CAMERA_UP_DIRECTION = new Vector3Dd(0.0, 0.0, 1.0);

  // Values read by the camera options
  private static eyePositionOption = new Vector3Dd();
  private static lookPositionOption = new Vector3Dd();
  private static upDirectionOption = new Vector3Dd();
  private static fieldOfViewOption = 0.0;

  private constructor() {
  }

  /**
  Places the camera at the eye position looking at the look position, with
  the up direction made orthogonal to the viewing direction, the viewport
  of the image and the vertical field of view that gives the RenderPark
  field of view (half the angle on the smaller image side, in degrees)
  */
  public static setCamera(
    camera: Camera,
    eyePosition: Vector3Dd,
    lookPosition: Vector3Dd,
    upDirection: Vector3Dd,
    fieldOfView: number,
    imageWidth: number,
    imageHeight: number,
    epsilon: number
  ): boolean {
    const viewDirection = lookPosition.subtract(eyePosition);
    if (viewDirection.length() < epsilon) {
      Logger.reportMessage("OptionsGroupCamera", Logger.ERROR, "setCamera", "eye point and look-point coincide");
      return false;
    }
    if (viewDirection.crossProduct(upDirection).length() < epsilon * viewDirection.length()) {
      Logger.reportMessage("OptionsGroupCamera", Logger.ERROR, "setCamera", "up-direction and viewing direction coincide");
      return false;
    }

    // The camera field of view is the full vertical angle
    let verticalFov = fieldOfView;
    if (imageWidth < imageHeight) {
      verticalFov = globalThis.Math.atan(globalThis.Math.tan(fieldOfView * globalThis.Math.PI / 180.0)
        * imageHeight / imageWidth) * 180.0 / globalThis.Math.PI;
    }

    camera.setPosition(eyePosition);
    camera.setFocusedPositionDirect(lookPosition);
    camera.setUpMaintainingOrthogonality(upDirection);
    camera.setFov(2.0 * verticalFov);
    camera.updateViewportResize(imageWidth, imageHeight);
    return true;
  }

  private static parseVector3(
    argc: number,
    argv: string[] | null,
    value: TypedOption.MutableValue<Vector3Dd>
  ): boolean {
    if (argc < 3 || argv === null || argv[0] === null || argv[1] === null || argv[2] === null) {
      return false;
    }
    const x = Number.parseFloat(argv[0]!);
    const y = Number.parseFloat(argv[1]!);
    const z = Number.parseFloat(argv[2]!);
    if (Number.isNaN(x) || Number.isNaN(y) || Number.isNaN(z)) {
      return false;
    }
    value.value = value.value.withX(x);
    value.value = value.value.withY(y);
    value.value = value.value.withZ(z);
    return true;
  }

  public static cameraParseOptions(
    argc: number[],
    argv: string[],
    camera: Camera,
    imageWidth: number,
    imageHeight: number,
    epsilon: number
  ): void {
    const eyePointOpt = new TypedOption<Vector3Dd>(
      "-eyepoint",
      TypedOption.reference(
        () => OptionsGroupCamera.eyePositionOption,
        (v) => {
          OptionsGroupCamera.eyePositionOption = v;
        }
      ),
      3,
      null,
      OptionsGroupCamera.parseVector3
    );
    const centerOpt = new TypedOption<Vector3Dd>(
      "-center",
      TypedOption.reference(
        () => OptionsGroupCamera.lookPositionOption,
        (v) => {
          OptionsGroupCamera.lookPositionOption = v;
        }
      ),
      3,
      null,
      OptionsGroupCamera.parseVector3
    );
    const upDirOpt = new TypedOption<Vector3Dd>(
      "-updir",
      TypedOption.reference(
        () => OptionsGroupCamera.upDirectionOption,
        (v) => {
          OptionsGroupCamera.upDirectionOption = v;
        }
      ),
      3,
      null,
      OptionsGroupCamera.parseVector3
    );
    const fovOpt = new TypedOption<number>(
      "-fov",
      TypedOption.reference(
        () => OptionsGroupCamera.fieldOfViewOption,
        (v) => {
          OptionsGroupCamera.fieldOfViewOption = v;
        }
      ),
      1,
      null,
      null
    );
    const cameraOptions: OptionBase[] = [
      TypedOption.REGISTER_OPTION(eyePointOpt, 4),
      TypedOption.REGISTER_OPTION(centerOpt, 4),
      TypedOption.REGISTER_OPTION(upDirOpt, 3),
      TypedOption.REGISTER_OPTION(fovOpt, 4),
    ];

    OptionsGroupCamera.eyePositionOption = OptionsGroupCamera.DEFAULT_CAMERA_EYE_POSITION;
    OptionsGroupCamera.lookPositionOption = OptionsGroupCamera.DEFAULT_CAMERA_LOOK_POSITION;
    OptionsGroupCamera.upDirectionOption = OptionsGroupCamera.DEFAULT_CAMERA_UP_DIRECTION;
    OptionsGroupCamera.fieldOfViewOption = OptionsGroupCamera.DEFAULT_CAMERA_FIELD_OF_VIEW;
    const cameraGroups = [
      new OptionGroup("camera", cameraOptions, 4),
    ];
    OptionParser.parse(argc, argv, cameraGroups, 1);

    if (!OptionsGroupCamera.setCamera(camera, OptionsGroupCamera.eyePositionOption, OptionsGroupCamera.lookPositionOption,
      OptionsGroupCamera.upDirectionOption, OptionsGroupCamera.fieldOfViewOption, imageWidth, imageHeight, epsilon)) {
      OptionsGroupCamera.setCamera(camera, OptionsGroupCamera.DEFAULT_CAMERA_EYE_POSITION,
        OptionsGroupCamera.DEFAULT_CAMERA_LOOK_POSITION, OptionsGroupCamera.DEFAULT_CAMERA_UP_DIRECTION,
        OptionsGroupCamera.DEFAULT_CAMERA_FIELD_OF_VIEW, imageWidth, imageHeight, epsilon);
    }
  }
}

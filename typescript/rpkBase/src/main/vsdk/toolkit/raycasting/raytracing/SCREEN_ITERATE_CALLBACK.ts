import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { RpkBackground } from "../../scene/RpkBackground";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";

export type SCREEN_ITERATE_CALLBACK<T> = (
  camera: CameraRaySampler,
  sceneQuery: SceneQuery,
  sceneSceneQueryWorkspace: SceneQueryWorkspace,
  sceneBackground: RpkBackground | null,
  x: number,
  y: number,
  data: T
) => ColorRgbMutable;

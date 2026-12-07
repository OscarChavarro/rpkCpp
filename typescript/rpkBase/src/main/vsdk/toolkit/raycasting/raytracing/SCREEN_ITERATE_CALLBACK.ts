import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Background } from "../../scene/Background";
import { CameraRaySampler } from "vitral/dist/vsdk/toolkit/environment/camera/CameraRaySampler";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";

export type SCREEN_ITERATE_CALLBACK<T> = (
  camera: CameraRaySampler,
  sceneQuery: SceneQuery,
  sceneSceneQueryWorkspace: SceneQueryWorkspace,
  sceneBackground: Background | null,
  x: number,
  y: number,
  data: T
) => ColorRgbMutable;

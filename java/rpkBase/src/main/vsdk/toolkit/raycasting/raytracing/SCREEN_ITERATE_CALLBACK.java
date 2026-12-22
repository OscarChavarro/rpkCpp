package vsdk.toolkit.raycasting.raytracing;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;

@FunctionalInterface
public interface SCREEN_ITERATE_CALLBACK<T> {
    ColorRgb call(CameraRaySampler camera, SceneQuery sceneQuery, SceneQueryWorkspace sceneSceneQueryWorkspace, RpkBackground sceneBackground, int x, int y, T data);
}

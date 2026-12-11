package vsdk.toolkit.scene.builder;

import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.render.FaceIndexSample;
import vsdk.toolkit.render.FaceVisibilityBuffer;
import vsdk.toolkit.render.SoftIds;

public class SoftIdsWrapper {
    private final Scene scene;
    private final FaceVisibilityBuffer target;

    public SoftIdsWrapper(Scene inScene, boolean backfaceCulling, double epsilon) {
        scene = inScene;
        target = new FaceVisibilityBuffer((int)scene.camera.getViewportXSize(), (int)scene.camera.getViewportYSize(), FaceIndexSample.background());
        SoftIds.renderVisibleFaces(scene, backfaceCulling, target, epsilon);
    }

    public void getSize(long[] width, long[] height) {
        width[0] = target.getWidth();
        height[0] = target.getHeight();
    }

    public Patch getPatchAtPixel(int x, int y) {
        final FaceIndexSample face = target.getSample(x, target.getHeight() - 1 - y);
        return face.isBackground() ? null : scene.getFace(face.getIndex());
    }
}

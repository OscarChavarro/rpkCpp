/**
Original version by Vincent Masselus adapted by Pieter Peers (2001-06-01)
*/

package vsdk.toolkit.raycasting.simple;

import java.util.ArrayList;
import vsdk.toolkit.common.Random;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.material.RendererConfiguration;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.common.statistics.Statistics;
import vsdk.toolkit.render.ImageOutputTarget;
import vsdk.toolkit.raycasting.common.BoxFilter;
import vsdk.toolkit.raycasting.common.NormalFilter;
import vsdk.toolkit.raycasting.common.PixelFilter;
import vsdk.toolkit.raycasting.common.RayTools;
import vsdk.toolkit.raycasting.common.RayTracer;
import vsdk.toolkit.raycasting.common.TentFilter;
import vsdk.toolkit.render.ScreenBuffer;
import vsdk.toolkit.scene.Camera;
import vsdk.toolkit.scene.RadianceMethod;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;

public final class RayMatter extends RayTracer {
    private static RayMatter rayMatter = null;
    private static final String NAME = "Ray Matting";
    private ScreenBuffer screenBuffer;
    private PixelFilter pixelFilter;
    private boolean doDeleteScreen;
    private RayMatterState rayMatterState;

    public RayMatter(
        ScreenBuffer screen,
        Camera camera,
        RayMatterState inRayMatterState,
        ToneMappingContext toneMapOptions)
    {
        rayMatterState = inRayMatterState;

        if (screen == null) {
            screenBuffer = new ScreenBuffer(null, camera, toneMapOptions);
            doDeleteScreen = false;
        }
        else {
            screenBuffer = screen;
            screenBuffer.setToneMappingContext(toneMapOptions);
            doDeleteScreen = false;
        }

        pixelFilter = null;
        screenBuffer.setRgbImage(true);
    }

    @Override
    public void defaults() {
        // Defaults are owned by the caller-provided RayMatterState instance.
    }

    @Override
    public String getName() {
        return NAME;
    }

    @Override
    public void initialize(ArrayList<Patch> lightPatches) {
    }

    @Override
    public void
    execute(
        ImageOutputTarget ip,
        Scene scene,
        RadianceMethod radianceMethod,
        ToneMappingContext toneMapOptions,
        RendererConfiguration renderOptions,
        double epsilon)
    {
        if (rayMatter != null) {
            rayMatter = null;
        }
        rayMatter = new RayMatter(
            null,
            scene.camera,
            rayMatterState,
            toneMapOptions);
        rayMatter.doMatting(scene.camera, scene.getSceneQuery(), scene.getSceneQueryWorkspace(), epsilon);
        if (ip != null && rayMatter != null) {
            rayMatter.save(ip);
        }
    }

    @Override
    public boolean saveImage(ImageOutputTarget imageOutputTarget) {
        if (rayMatter == null) {
            return false;
        }

        rayMatter.save(imageOutputTarget);
        return true;
    }

    @Override
    public void terminate() {
        rayMatter = null;
    }

    public void createFilter() {
        if (pixelFilter != null) {
            pixelFilter = null;
        }

        if (rayMatterState.filter == RayMatterFilterType.BOX_FILTER) {
            pixelFilter = new BoxFilter();
        }
        if (rayMatterState.filter == RayMatterFilterType.TENT_FILTER) {
            pixelFilter = new TentFilter();
        }
        if (rayMatterState.filter == RayMatterFilterType.GAUSS_FILTER) {
            pixelFilter = new NormalFilter();
        }
        if (rayMatterState.filter == RayMatterFilterType.GAUSS2_FILTER) {
            pixelFilter = new NormalFilter(0.5, 1.5);
        }
    }

    public void doMatting(Camera camera, SceneQuery sceneQuery, SceneQueryWorkspace sceneWorldSceneQueryWorkspace, double epsilon) {
        long t = System.nanoTime();
        short[] rayMatterRngState = new short[] {(short)0x1234, (short)0x5678, (short)0x9ABC};

        createFilter();

        // Main loop for ray matter
        for (int y = 0; y < camera.ySize; y++) {
            for (int x = 0; x < camera.xSize; x++) {
                double hits = 0;

                for (int i = 0; i < rayMatterState.samplesPerPixel; i++) {
                    // Uniform random var
                    double[] dx = new double[] {Random.erand48(rayMatterRngState)};
                    double[] dy = new double[] {Random.erand48(rayMatterRngState)};

                    // Insert non-uniform sampling here
                    if (pixelFilter != null) {
                        pixelFilter.sample(dx, dy);
                    }

                    // Generate ray
                    Ray ray = new Ray();
                    ray = ray.withOrigin(camera.eyePosition);
                    ray = ray.withDirection(screenBuffer.getPixelVector(x, y, (double)dx[0], (double)dy[0]));
                    ray = ray.withDirection(ray.getDirection().normalized(epsilon));

                    // Check if hit
                    if (RayTools.findRayIntersection(sceneQuery, sceneWorldSceneQueryWorkspace, ray, null, null, null, epsilon) != null) {
                        hits++;
                    }
                }

                // Add matte value to screen buffer
                double value = (hits / (double)rayMatterState.samplesPerPixel);
                if (value > 1.0) {
                    value = 1.0;
                }

                ColorRgb matte = new ColorRgb();
                matte = new ColorRgb(value, value, value);
                screenBuffer.add(x, y, matte);
            }

            screenBuffer.renderScanline(y);
        }

        Statistics.instance().rayTracer.totalTime = (double)(System.nanoTime() - t) / 1000000000.0;
        Statistics.instance().rayTracer.rayCount = 0;
        Statistics.instance().rayTracer.pixelCount = 0;
    }

    public void display() {
        screenBuffer.render();
    }

    public void save(ImageOutputTarget ip) {
        screenBuffer.writeFile(ip);
    }
}

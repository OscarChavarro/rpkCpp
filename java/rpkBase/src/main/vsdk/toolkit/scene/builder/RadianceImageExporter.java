package vsdk.toolkit.scene.builder;

import java.io.OutputStream;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.RadianceMethod;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;
import vsdk.toolkit.render.ImageOutputTarget;

public final class RadianceImageExporter {
    public static void exportImage(
        String fileName,
        OutputStream outputStream,
        int isPipe,
        Scene scene,
        RadianceMethod radianceMethod,
        ToneMappingContext toneMapOptions,
        boolean smoothShading,
        boolean backfaceCulling,
        double epsilon)
    {
        if (outputStream == null || scene == null || scene.camera == null) {
            return;
        }

        if (toneMapOptions == null) {
            Logger.reportMessage(null, Logger.ERROR, "RadianceImageExporter::exportImage", "Tone mapping context not provided for image export");
            return;
        }

        final CameraRaySampler raySampler = new CameraRaySampler(scene.camera);
        ScreenBuffer screenBuffer = new ScreenBuffer(null, raySampler, toneMapOptions);
        SoftIdsWrapper idRenderer = new SoftIdsWrapper(scene, backfaceCulling, epsilon);

        long[] width = new long[1];
        long[] height = new long[1];
        idRenderer.getSize(width, height);
        if (width[0] != screenBuffer.getHRes() || height[0] != screenBuffer.getVRes()) {
            Logger.reportMessage(null, Logger.ERROR, "RadianceImageExporter::exportImage", "ID buffer size does not match screen size");
            return;
        }

        for (int y = 0; y < height[0]; y++) {
            for (int x = 0; x < width[0]; x++) {
                Patch patch = idRenderer.getPatchAtPixel(x, y);
                if (patch != null) {
                    ColorRgb radiance = RadianceImageExporter.getRadianceAtPixel(
                        screenBuffer,
                        raySampler,
                        x,
                        y,
                        patch,
                        radianceMethod,
                        smoothShading, epsilon);
                    screenBuffer.add(x, y, radiance);
                }
            }
        }
        ImageOutputTarget imageOutputTarget = ImageOutputTarget.create(fileName, outputStream, isPipe);
        if (imageOutputTarget == null) {
            return;
        }

        screenBuffer.writeFile(imageOutputTarget);
    }

    private static void clipUv(int numberOfVertices, double[] u, double[] v, double epsilon) {
        if (u[0] > 1.0 - epsilon) {
            u[0] = 1.0 - epsilon;
        }
        if (v[0] > 1.0 - epsilon) {
            v[0] = 1.0 - epsilon;
        }
        if (numberOfVertices == 3 && (u[0] + v[0]) > 1.0 - epsilon) {
            if (u[0] > v[0]) {
                u[0] = 1.0 - v[0] - epsilon;
            }
            else {
                v[0] = 1.0 - u[0] - epsilon;
            }
        }
        if (u[0] < epsilon) {
            u[0] = epsilon;
        }
        if (v[0] < epsilon) {
            v[0] = epsilon;
        }
    }

    private static ColorRgb getRadianceAtPixel(
        ScreenBuffer screenBuffer,
        CameraRaySampler camera,
        int x,
        int y,
        Patch patch,
        RadianceMethod radianceMethod,
        boolean smoothShading,
        double epsilon)
    {
        ColorRgb radiance = new ColorRgb();
        radiance = new ColorRgb(0.0, 0.0, 0.0);

        if (screenBuffer == null || camera == null || patch == null || radianceMethod == null) {
            return radiance;
        }

        Vector3Dd rayDirection = screenBuffer.getPixelVector(x, y);
        rayDirection = rayDirection.normalized(epsilon);

        double denominator = patch.getNormal().dotProduct(rayDirection);
        if (denominator <= epsilon && denominator >= -epsilon) {
            return radiance;
        }

        double distance =
            -(patch.getNormal().dotProduct(camera.getEyePosition()) + patch.getPlaneConstant()) / denominator;
        Vector3Dd hitPoint = new Vector3Dd();
        hitPoint = camera.getEyePosition().add(rayDirection.multiply(distance));

        double[] u = new double[1];
        double[] v = new double[1];
        patch.uv(hitPoint, u, v);
        RadianceImageExporter.clipUv(patch.getNumberOfVertices(), u, v, epsilon);

        Vector3Dd eyeDirection = new Vector3Dd(-rayDirection.x(), -rayDirection.y(), -rayDirection.z());
        return radianceMethod.getRadiance(camera, patch, u[0], v[0], eyeDirection, smoothShading, epsilon);
    }
}

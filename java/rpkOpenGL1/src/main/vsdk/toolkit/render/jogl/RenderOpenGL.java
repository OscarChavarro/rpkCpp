package vsdk.toolkit.render.jogl;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.options.RpkConfiguration;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.scene.Camera;
import vsdk.toolkit.skin.RpkGeometry;

public final class RenderOpenGL {
    private RenderOpenGL() {
    }

    private static void renderGeomBounds(Camera camera, RpkGeometry geometry) {
        if ( geometry == null ) {
            return;
        }
        AxisAlignedBoundingBox geometryBoundingBox = geometry.getBoundingBox();
        if ( geometry.bounded ) {
            renderBoundingBox(geometryBoundingBox);
        }

        if ( geometry.isCompound() ) {
            ArrayList<RpkGeometry> geometryList = RpkGeometry.primitiveListCopy(geometry);
            for ( int i = 0; geometryList != null && i < geometryList.size(); i++ ) {
                renderGeomBounds(camera, geometryList.get(i));
            }
        }
    }

    public static void renderGetNearFar(Camera camera, ArrayList<RpkGeometry> sceneGeometries, double epsilon) {
        AxisAlignedBoundingBox bounds = AxisAlignedBoundingBox.empty();

        if ( sceneGeometries == null || sceneGeometries.isEmpty() ) {
            camera.far = 10.0;
            camera.near = 0.1;
            return;
        }

        bounds = RpkGeometry.listBounds(sceneGeometries, bounds);
        camera.fitClippingPlanes(bounds, epsilon);
    }

    public static void renderBoundingBox(AxisAlignedBoundingBox boundingBox) {
        if ( boundingBox == null ) {
            return;
        }

        Vector3Dd[] p = new Vector3Dd[8];
        for ( int i = 0; i < p.length; i++ ) {
            p[i] = new Vector3Dd();
        }

        double minX = boundingBox.getMin().x();
        double minY = boundingBox.getMin().y();
        double minZ = boundingBox.getMin().z();
        double maxX = boundingBox.getMax().x();
        double maxY = boundingBox.getMax().y();
        double maxZ = boundingBox.getMax().z();

        p[0] = new Vector3Dd(minX, minY, minZ);
        p[1] = new Vector3Dd(maxX, minY, minZ);
        p[2] = new Vector3Dd(minX, maxY, minZ);
        p[3] = new Vector3Dd(maxX, maxY, minZ);
        p[4] = new Vector3Dd(minX, minY, maxZ);
        p[5] = new Vector3Dd(maxX, minY, maxZ);
        p[6] = new Vector3Dd(minX, maxY, maxZ);
        p[7] = new Vector3Dd(maxX, maxY, maxZ);

        Opengl.openGlRenderLine(p[0], p[1]);
        Opengl.openGlRenderLine(p[1], p[3]);
        Opengl.openGlRenderLine(p[3], p[2]);
        Opengl.openGlRenderLine(p[2], p[0]);
        Opengl.openGlRenderLine(p[4], p[5]);
        Opengl.openGlRenderLine(p[5], p[7]);
        Opengl.openGlRenderLine(p[7], p[6]);
        Opengl.openGlRenderLine(p[6], p[4]);
        Opengl.openGlRenderLine(p[0], p[4]);
        Opengl.openGlRenderLine(p[1], p[5]);
        Opengl.openGlRenderLine(p[2], p[6]);
        Opengl.openGlRenderLine(p[3], p[7]);
    }

    public static void renderBoundingBoxHierarchy(Camera camera, ArrayList<RpkGeometry> sceneGeometries, RpkConfiguration renderOptions) {
        if ( renderOptions == null ) {
            return;
        }
        ColorRgb boundingBoxColor = renderOptions.getRendererConfiguration().getBoundingVolumeColor();
        Opengl.openGlRenderSetColor(boundingBoxColor, renderOptions);
        for ( int i = 0; sceneGeometries != null && i < sceneGeometries.size(); i++ ) {
            renderGeomBounds(camera, sceneGeometries.get(i));
        }
    }

    public static void renderClusterHierarchy(Camera camera, ArrayList<RpkGeometry> clusteredGeometryList, RpkConfiguration renderOptions) {
        if ( renderOptions == null ) {
            return;
        }
        ColorRgb clusterColor = renderOptions.getClusterColor();
        Opengl.openGlRenderSetColor(clusterColor, renderOptions);
        for ( int i = 0; clusteredGeometryList != null && i < clusteredGeometryList.size(); i++ ) {
            renderGeomBounds(camera, clusteredGeometryList.get(i));
        }
    }
}

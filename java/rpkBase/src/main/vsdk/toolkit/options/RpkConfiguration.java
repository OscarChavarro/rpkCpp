package vsdk.toolkit.options;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.material.RendererConfiguration;

/**
Display options of the RenderPark application and its OpenGL viewer.

The options that VITRAL's RendererConfiguration models are kept in one:
the shading type (smooth shading is Gouraud, flat shading is flat, no
shading is SHADING_TYPE_NOLIGHT), the drawing of surfaces, the patch
outlines (wires, with the wire color) and the bounding boxes (bounding
volumes, with their color). The rest are RenderPark's own.

The radiance methods, the raytracers and the writers do not read this
class: their callers pass them the values they need (smooth shading,
backface culling).
*/
public class RpkConfiguration {
    private final RendererConfiguration rendererConfiguration;
    private boolean backfaceCulling;
    private boolean drawClusters; // Show the cluster hierarchy
    private ColorRgb clusterColor; // Color of the cluster bounding boxes
    private double lineWidth;
    private boolean renderRayTracedImage; // Keeps a ray-traced image on the screen instead of the radiance view
    private static final ColorRgb DEFAULT_OUTLINE_COLOR = new ColorRgb(0.5, 0.0, 0.0);
    private static final ColorRgb DEFAULT_BOUNDING_BOX_COLOR = new ColorRgb(0.5, 0.0, 1.0);
    private static final ColorRgb DEFAULT_CLUSTER_COLOR = new ColorRgb(1.0, 0.5, 0.0);

    /**
    Smooth shading, surfaces drawn, no outlines, no bounding boxes (the defaults
    of RendererConfiguration), backface culling, no clusters, line width 1 and
    RenderPark's outline, bounding box and cluster colors.
    */
    public RpkConfiguration() {
        rendererConfiguration = new RendererConfiguration();
        backfaceCulling = true;
        drawClusters = false;
        clusterColor = DEFAULT_CLUSTER_COLOR;
        lineWidth = 1.0;
        renderRayTracedImage = false;

        rendererConfiguration.setShadingType(RendererConfiguration.SHADING_TYPE_GOURAUD);
        rendererConfiguration.setSurfaces(true);
        rendererConfiguration.setWires(false);
        rendererConfiguration.setBoundingVolume(false);
        rendererConfiguration.setWireColor(DEFAULT_OUTLINE_COLOR);
        rendererConfiguration.setBoundingVolumeColor(DEFAULT_BOUNDING_BOX_COLOR);
    }

    /**
    Java stand-in for the C++ copy constructor: a configuration with the
    values of the other one
    */
    public RpkConfiguration(RpkConfiguration other) {
        this();
        copyFrom(other);
    }

    /**
    Java stand-in for the C++ assignment operator: takes every value of the
    other configuration, the VITRAL RendererConfiguration included (its
    clone(other) copies the values into this object's own instance; the
    colors are immutable, so they are shared)
    */
    public void copyFrom(RpkConfiguration other) {
        rendererConfiguration.clone(other.rendererConfiguration);
        backfaceCulling = other.backfaceCulling;
        drawClusters = other.drawClusters;
        clusterColor = other.clusterColor;
        lineWidth = other.lineWidth;
        renderRayTracedImage = other.renderRayTracedImage;
    }

    public RendererConfiguration getRendererConfiguration() {
        return rendererConfiguration;
    }

    /**
    @return true when the shading type interpolates across faces (Gouraud
    or finer), false for flat shading and for no shading
    */
    public boolean isSmoothShading() {
        int shadingType = rendererConfiguration.getShadingType();
        return shadingType != RendererConfiguration.SHADING_TYPE_NOLIGHT &&
               shadingType != RendererConfiguration.SHADING_TYPE_FLAT;
    }

    public boolean isBackfaceCulling() {
        return backfaceCulling;
    }

    public boolean isDrawClusters() {
        return drawClusters;
    }

    public ColorRgb getClusterColor() {
        return clusterColor;
    }

    public double getLineWidth() {
        return lineWidth;
    }

    public boolean isRenderRayTracedImage() {
        return renderRayTracedImage;
    }

    public void setBackfaceCulling(boolean enabled) {
        backfaceCulling = enabled;
    }

    public void setDrawClusters(boolean enabled) {
        drawClusters = enabled;
    }

    public void setRenderRayTracedImage(boolean enabled) {
        renderRayTracedImage = enabled;
    }
}

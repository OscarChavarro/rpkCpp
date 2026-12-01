package vsdk.toolkit.material;

import vsdk.toolkit.common.color.ColorRgb;

/**
If this is undefined, the raytracing code can be trimmed as follows:
- PHOTON MAP module can be removed
- All of the ray-casting module can be removed except the RayCaster class

Build-time feature flags are configured from CMake.
*/
public class RendererConfiguration {
    private ColorRgb outlineColor; // Color in which to draw outlines
    private ColorRgb boundingBoxColor; // Color in which to draw bounding boxes
    private ColorRgb clusterColor; // Color in which to show cluster bounding boxes
    private double lineWidth;
    private boolean drawOutlines; // True for drawing facet outlines
    private boolean drawSurfaces;
    private boolean noShading; // False for using any kind of shading
    private boolean smoothShading; // True for rendering with Gouraud interpolation
    private boolean backfaceCulling; // True for backface culling
    private boolean drawBoundingBoxes; // True for showing bounding boxes
    private boolean drawClusters; // True for showing cluster hierarchy
    private boolean renderRayTracedImage; // For freezing ray-traced image on the screen when appropriate
    private boolean trace; // High-dynamic range ray-traced tiff
    private static final boolean DEFAULT_SMOOTH_SHADING = true;
    private static final boolean DEFAULT_BACKFACE_CULLING = true;
    private static final boolean DEFAULT_OUTLINE_DRAWING = false;
    private static final boolean DEFAULT_SURFACE_DRAWING = true;
    private static final boolean DEFAULT_BOUNDING_BOX_DRAWING = false;
    private static final boolean DEFAULT_CLUSTER_DRAWING = false;
    private static final ColorRgb DEFAULT_OUTLINE_COLOR = new ColorRgb(0.5, 0.0, 0.0);
    private static final ColorRgb DEFAULT_BOUNDING_BOX_COLOR = new ColorRgb(0.5, 0.0, 1.0);
    private static final ColorRgb DEFAULT_CLUSTER_COLOR = new ColorRgb(1.0, 0.5, 0.0);

    public RendererConfiguration() {
        outlineColor = DEFAULT_OUTLINE_COLOR;
        boundingBoxColor = DEFAULT_BOUNDING_BOX_COLOR;
        clusterColor = DEFAULT_CLUSTER_COLOR;

        smoothShading = DEFAULT_SMOOTH_SHADING;
        backfaceCulling = DEFAULT_BACKFACE_CULLING;
        drawSurfaces = DEFAULT_SURFACE_DRAWING;
        drawOutlines = DEFAULT_OUTLINE_DRAWING;
        drawBoundingBoxes = DEFAULT_BOUNDING_BOX_DRAWING;
        drawClusters = DEFAULT_CLUSTER_DRAWING;
        noShading = false;
        lineWidth = 1.0;
        renderRayTracedImage = false;
        trace = false;
    }

    /**
    Java stand-in for the C++ copy constructor: a configuration with the
    values of the other one
    */
    public RendererConfiguration(RendererConfiguration other) {
        this();
        copyFrom(other);
    }

    /**
    Java stand-in for the C++ assignment operator: takes every value of the
    other configuration (colours are immutable, so they are shared)
    */
    public void copyFrom(RendererConfiguration other) {
        outlineColor = other.outlineColor;
        boundingBoxColor = other.boundingBoxColor;
        clusterColor = other.clusterColor;
        lineWidth = other.lineWidth;
        drawOutlines = other.drawOutlines;
        drawSurfaces = other.drawSurfaces;
        noShading = other.noShading;
        smoothShading = other.smoothShading;
        backfaceCulling = other.backfaceCulling;
        drawBoundingBoxes = other.drawBoundingBoxes;
        drawClusters = other.drawClusters;
        renderRayTracedImage = other.renderRayTracedImage;
        trace = other.trace;
    }

    public double getLineWidth() {
        return lineWidth;
    }

    public boolean isDrawOutlines() {
        return drawOutlines;
    }

    public boolean isDrawSurfaces() {
        return drawSurfaces;
    }

    public boolean isNoShading() {
        return noShading;
    }

    public boolean isSmoothShading() {
        return smoothShading;
    }

    public boolean isBackfaceCulling() {
        return backfaceCulling;
    }

    public boolean isDrawBoundingBoxes() {
        return drawBoundingBoxes;
    }

    public boolean isDrawClusters() {
        return drawClusters;
    }

    public boolean isRenderRayTracedImage() {
        return renderRayTracedImage;
    }

    public boolean isTrace() {
        return trace;
    }

    public void setLineWidth(double width) {
        lineWidth = width;
    }

    public void setDrawOutlines(boolean enabled) {
        drawOutlines = enabled;
    }

    public void setDrawSurfaces(boolean enabled) {
        drawSurfaces = enabled;
    }

    public void setNoShading(boolean enabled) {
        noShading = enabled;
    }

    public void setSmoothShading(boolean enabled) {
        smoothShading = enabled;
    }

    public void setBackfaceCulling(boolean enabled) {
        backfaceCulling = enabled;
    }

    public void setDrawBoundingBoxes(boolean enabled) {
        drawBoundingBoxes = enabled;
    }

    public void setDrawClusters(boolean enabled) {
        drawClusters = enabled;
    }

    public void setRenderRayTracedImage(boolean enabled) {
        renderRayTracedImage = enabled;
    }

    public void setTrace(boolean enabled) {
        trace = enabled;
    }

    public ColorRgb getOutlineColor() {
        return outlineColor;
    }

    public ColorRgb getBoundingBoxColor() {
        return boundingBoxColor;
    }

    public ColorRgb getClusterColor() {
        return clusterColor;
    }

    public void setOutlineColor(ColorRgb color) {
        outlineColor = color;
    }

    public void setBoundingBoxColor(ColorRgb color) {
        boundingBoxColor = color;
    }

    public void setClusterColor(ColorRgb color) {
        clusterColor = color;
    }
}

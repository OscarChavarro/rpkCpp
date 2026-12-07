#include "vsdk/toolkit/options/RpkConfiguration.h"

const ColorRgb RpkConfiguration::DEFAULT_OUTLINE_COLOR = ColorRgb(0.5, 0.0, 0.0);
const ColorRgb RpkConfiguration::DEFAULT_BOUNDING_BOX_COLOR = ColorRgb(0.5, 0.0, 1.0);
const ColorRgb RpkConfiguration::DEFAULT_CLUSTER_COLOR = ColorRgb(1.0, 0.5, 0.0);

/**
Smooth shading, surfaces drawn, no outlines, no bounding boxes (the defaults
of RendererConfiguration), backface culling, no clusters, line width 1 and
RenderPark's outline, bounding box and cluster colors.
*/
RpkConfiguration::RpkConfiguration():
    rendererConfiguration(),
    backfaceCulling(true),
    drawClusters(false),
    clusterColor(DEFAULT_CLUSTER_COLOR),
    lineWidth(1.0),
    renderRayTracedImage(false)
{
    rendererConfiguration.setShadingType(RendererConfiguration::SHADING_TYPE_GOURAUD);
    rendererConfiguration.setSurfaces(true);
    rendererConfiguration.setWires(false);
    rendererConfiguration.setBoundingVolume(false);
    rendererConfiguration.setWireColor(DEFAULT_OUTLINE_COLOR);
    rendererConfiguration.setBoundingVolumeColor(DEFAULT_BOUNDING_BOX_COLOR);
}

RpkConfiguration::~RpkConfiguration() {
}

void
RpkConfiguration::setBackfaceCulling(const bool enabled) {
    backfaceCulling = enabled;
}

void
RpkConfiguration::setDrawClusters(const bool enabled) {
    drawClusters = enabled;
}

void
RpkConfiguration::setRenderRayTracedImage(const bool enabled) {
    renderRayTracedImage = enabled;
}

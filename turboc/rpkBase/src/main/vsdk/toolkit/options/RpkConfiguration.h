#ifndef __RPK_CONFIGURATION__
#define __RPK_CONFIGURATION__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"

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
class RpkConfiguration {
  private:
    RendererConfiguration rendererConfiguration;
    bool backfaceCulling;
    bool drawClusters; // Show the cluster hierarchy
    ColorRgb clusterColor; // Color of the cluster bounding boxes
    double lineWidth;
    bool renderRayTracedImage; // Keeps a ray-traced image on the screen instead of the radiance view
    static const ColorRgb DEFAULT_OUTLINE_COLOR;
    static const ColorRgb DEFAULT_BOUNDING_BOX_COLOR;
    static const ColorRgb DEFAULT_CLUSTER_COLOR;

  public:
    RpkConfiguration();
    virtual ~RpkConfiguration();

    const RendererConfiguration *getRendererConfiguration() const;
    RendererConfiguration *getRendererConfiguration();

    /**
    @return true when the shading type interpolates across faces (Gouraud
    or finer), false for flat shading and for no shading
    */
    bool isSmoothShading() const;
    bool isBackfaceCulling() const;
    bool isDrawClusters() const;
    const ColorRgb &getClusterColor() const;
    double getLineWidth() const;
    bool isRenderRayTracedImage() const;

    void setBackfaceCulling(bool enabled);
    void setDrawClusters(bool enabled);
    void setRenderRayTracedImage(bool enabled);
};

inline const RendererConfiguration *
RpkConfiguration::getRendererConfiguration() const {
    return &rendererConfiguration;
}

inline RendererConfiguration *
RpkConfiguration::getRendererConfiguration() {
    return &rendererConfiguration;
}

inline bool
RpkConfiguration::isSmoothShading() const {
    const int shadingType = rendererConfiguration.getShadingType();
    return shadingType != RendererConfiguration::SHADING_TYPE_NOLIGHT &&
           shadingType != RendererConfiguration::SHADING_TYPE_FLAT;
}

inline bool
RpkConfiguration::isBackfaceCulling() const {
    return backfaceCulling;
}

inline bool
RpkConfiguration::isDrawClusters() const {
    return drawClusters;
}

inline const ColorRgb &
RpkConfiguration::getClusterColor() const {
    return clusterColor;
}

inline double
RpkConfiguration::getLineWidth() const {
    return lineWidth;
}

inline bool
RpkConfiguration::isRenderRayTracedImage() const {
    return renderRayTracedImage;
}

#endif

#ifndef __RENDERER_CONFIGURATION__
#define __RENDERER_CONFIGURATION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/IndirectIlluminationModel.h"
#include "vsdk/toolkit/environment/material/ShadingType.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.h"
class RendererConfiguration {
public:
    enum {
        SHADING_TYPE_NOLIGHT = 0,
        SHADING_TYPE_FLAT = 1,
        SHADING_TYPE_GOURAUD = 2,
        SHADING_TYPE_PHONG = 3,
        SHADING_TYPE_COOK_TERRANCE = 4
    };

private:
    int shadingType;
    BOOLEAN surfaces;
    BOOLEAN wires;
    BOOLEAN boundingVolume;
    BOOLEAN selectionCorners;
    BOOLEAN texture;
    BOOLEAN bumpMap;
    BOOLEAN points;
    BOOLEAN normals;
    BOOLEAN trianglesNormals;
    // Cast shadows in the renderers that compute them as an option (i.e. the
    // hidden surface removal of Weiler and Atherton)
    BOOLEAN withShadows;
    BOOLEAN useVertexColors;
    double vertexNormalSmoothingThresholdDegrees;
    ColorRgb wireColor;
    ColorRgb boundingVolumeColor;
    int lodHint;
    TriangleMeshAccelerationMethod::Value meshAccelerationMethod;
    // Bits of the IndirectIlluminationModel schemes that the renderers add
    int indirectIlluminationModels;

public:
    RendererConfiguration();
    virtual ~RendererConfiguration() {}

    int compareTo(const RendererConfiguration& other) const;
    void cloneFrom(const RendererConfiguration& other);
    RendererConfiguration clone() const;

    void setLodHint(int l);
    int getLodHint() const;

    void setWireColor(const ColorRgb& c);
    void setWireColor(double r, double g, double b);
    ColorRgb getWireColor() const;

    void setSurfaces(BOOLEAN b);
    void setWires(BOOLEAN b);
    void setBoundingVolume(BOOLEAN b);
    void setSelectionCorners(BOOLEAN c);
    void setTexture(BOOLEAN b);
    void setBumpMap(BOOLEAN b);
    void setPoints(BOOLEAN b);
    void setNormals(BOOLEAN b);
    void setTrianglesNormals(BOOLEAN b);
    void setWithShadows(BOOLEAN b);
    void setShadingType(int type);
    void setShadingType(ShadingType type);
    void setVertexNormalSmoothingThresholdDegrees(double thresholdDegrees);

    BOOLEAN isSurfacesSet() const;
    BOOLEAN isWiresSet() const;
    BOOLEAN isBoundingVolumeSet() const;
    BOOLEAN isSelectionCornersSet() const;
    BOOLEAN isTextureSet() const;
    BOOLEAN isBumpMapSet() const;
    BOOLEAN isPointsSet() const;
    BOOLEAN isNormalsSet() const;
    BOOLEAN isTrianglesNormalsSet() const;
    BOOLEAN isWithShadowsSet() const;

    int getShadingType() const;
    ShadingType getShadingTypeEnum() const;
    double getVertexNormalSmoothingThresholdDegrees() const;

    void changeSurfaces();
    void changeWires();
    void changeBoundingVolume();
    void changeSelectionCorners();
    void changeTexture();
    void changeBumpMap();
    void changePoints();
    void changeNormals();
    void changeTrianglesNormals();
    void changeWithShadows();
    void changeShadingType();

    BOOLEAN getUseVertexColors() const;
    void setUseVertexColors(BOOLEAN useVertexColors);
    ColorRgb getBoundingVolumeColor() const;

    /**
    Method used by the raytracers to intersect rays with triangle meshes
    (default `WALD2007_BINNED_SAH`). It changes only the speed: every method
    gives the same image.
    */
    void setMeshAccelerationMethod(TriangleMeshAccelerationMethod::Value method);
    TriangleMeshAccelerationMethod::Value getMeshAccelerationMethod() const;
    void setBoundingVolumeColor(const ColorRgb& boundingVolumeColor);

    /**
    Schemes of indirect illumination that the renderers (raytracers and
    GLSL programs) combine, as bits of `IndirectIlluminationModelUtil::bit`.
    The default is the constant ambient term alone;
    `IndirectIlluminationModelUtil::NONE` disables the indirect
    illumination.
    */
    void setIndirectIlluminationModels(int models);
    int getIndirectIlluminationModels() const;
    BOOLEAN isIndirectIlluminationModelSet(IndirectIlluminationModel::Value model) const;

    String toString() const;
};

#endif

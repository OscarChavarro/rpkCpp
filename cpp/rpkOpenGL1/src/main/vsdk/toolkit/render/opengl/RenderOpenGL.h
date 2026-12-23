#ifndef __RENDER_OPEN_GL__
#define __RENDER_OPEN_GL__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/options/RpkConfiguration.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/RpkGeometry.h"
#include "vsdk/toolkit/environment/camera/Camera.h"

class RenderOpenGL {
  private:
    static void renderGeomBounds(Camera *camera, const RpkGeometry *geometry);

  public:
    static void renderBoundingBox(AxisAlignedBoundingBox boundingBox);
    static void renderBoundingBoxHierarchy(Camera *camera, const java::ArrayList<RpkGeometry *> *sceneGeometries, const RpkConfiguration *renderOptions);
    static void renderClusterHierarchy(Camera *camera, const java::ArrayList<RpkGeometry *> *clusteredGeometryList, const RpkConfiguration *renderOptions);
};

#endif

#ifndef __MESH_SURFACE_INITIALIZER__
#define __MESH_SURFACE_INITIALIZER__

#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/MeshSurface.h"

class MeshSurfaceInitializer {
  private:
    static void surfaceConnectFace(MeshSurface *mesh, Patch *face);

  public:
    static void initializeFacesDefaults(MeshSurface *pSurface);
    static void fillFacesBackPointers(MeshSurface *pSurface);
};

#endif

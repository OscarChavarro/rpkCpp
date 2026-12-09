#ifndef __MGF_MATERIAL_CONTEXT__
#define __MGF_MATERIAL_CONTEXT__

#include "vsdk/toolkit/io/geometry/mgf/MgfMaterial.h"

/**
An MGF material context ("m"): a material, and a counter of its changes
since the faces last used it, which tells the reader when the scene builder
needs a new definition
*/
class _MgfMaterialContext {
  private:
    MgfMaterial material;
    int clock;

  public:
    _MgfMaterialContext();
    _MgfMaterialContext(const MgfMaterial &inMaterial, int inClock);

    const MgfMaterial &getMaterial() const;
    // The material to change; markChanged() counts the change
    MgfMaterial &getMaterial();
    // The context takes another material: one change more
    void replaceMaterial(const MgfMaterial &value);

    int getClock() const;
    void markChanged();
    // The faces use the material as it is
    void markUsed();
};

#endif

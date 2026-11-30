#ifndef __MATERIAL_SELECTION_CONTEXT__
#define __MATERIAL_SELECTION_CONTEXT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/material/RpkMaterial.h"

class MaterialSelectionContext {
  public:
    RpkMaterial *currentMaterial;
    java::String currentMaterialName; // Empty when the current material is unnamed
    java::ArrayList<RpkMaterial *> *materials;

    MaterialSelectionContext();
};

#endif

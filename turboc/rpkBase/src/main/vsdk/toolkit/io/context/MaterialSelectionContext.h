#ifndef __MATERIAL_SELECTION_CONTEXT__
#define __MATERIAL_SELECTION_CONTEXT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/material/RpkMaterial.h"

class MaterialSelectionContext {
  public:
    RpkMaterial *currentMaterial;
    String currentMaterialName; // Empty when the current material is unnamed
    ArrayList<RpkMaterial *> *materials;

    MaterialSelectionContext();
};

#endif

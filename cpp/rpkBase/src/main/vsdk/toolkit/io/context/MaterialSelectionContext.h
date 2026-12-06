#ifndef __MATERIAL_SELECTION_CONTEXT__
#define __MATERIAL_SELECTION_CONTEXT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/mgfBuilder/MgfMaterialDefinition.h"

class MaterialSelectionContext {
  private:
    MgfMaterialDefinition *initialMaterial;

    // Not copyable: declared, not defined
    MaterialSelectionContext(const MaterialSelectionContext &);
    MaterialSelectionContext &operator=(const MaterialSelectionContext &);

  public:
    // Material of the faces being read: the initial material or one of the
    // definitions (not owned)
    const MgfMaterialDefinition *currentMaterial;
    java::String currentMaterialName; // Empty when the current material is unnamed
    // Materials given to the scene builder, in definition order: the index is
    // the builder's material handle
    java::ArrayList<MgfMaterialDefinition *> *materials;

    MaterialSelectionContext();
    ~MaterialSelectionContext();

    // The material of the faces read before any material is used: the scene
    // builder's material with handle -1
    void setInitialMaterial(const java::String &name, bool sided);
};

#endif

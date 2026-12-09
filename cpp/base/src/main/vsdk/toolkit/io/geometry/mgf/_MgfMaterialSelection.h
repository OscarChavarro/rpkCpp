#ifndef __MGF_MATERIAL_SELECTION__
#define __MGF_MATERIAL_SELECTION__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialDefinition.h"

/**
The materials given to the scene builder, and the one the faces being read
use. The definitions are owned, in definition order: the index of one is
the builder's material handle.
*/
class _MgfMaterialSelection {
  private:
    MgfMaterialDefinition *initialMaterial;
    const MgfMaterialDefinition *currentMaterial;
    java::String currentMaterialName;
    java::ArrayList<MgfMaterialDefinition *> definitions;

    // Not copyable: declared, not defined
    _MgfMaterialSelection(const _MgfMaterialSelection &);
    _MgfMaterialSelection &operator=(const _MgfMaterialSelection &);

  public:
    // The material of the faces read before any material is used: the scene
    // builder's material with handle -1
    _MgfMaterialSelection(const java::String &initialName, bool initialSided);
    ~_MgfMaterialSelection();

    // Material of the faces being read: the initial material or one of the definitions
    const MgfMaterialDefinition *getCurrentMaterial() const;
    void setCurrentMaterial(const MgfMaterialDefinition *material);

    // Name of the current material context; empty when it is unnamed
    const java::String &getCurrentMaterialName() const;
    void setCurrentMaterialName(const java::String &name);

    // Keeps a definition; returns its index
    int addDefinition(MgfMaterialDefinition *definition);
    int getNumberOfDefinitions() const;
    const MgfMaterialDefinition *getDefinition(int index) const;
};

#endif

#ifndef __MGF_MATERIAL_SELECTION__
#define __MGF_MATERIAL_SELECTION__

#include "vsdk/toolkit/common/VSDK.h"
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
    /// OWN: deleted in `_MgfMaterialSelection::~_MgfMaterialSelection`.
    MgfMaterialDefinition *initialMaterial;
    /// ARENA: definition of the `definitions` list, or `initialMaterial`; deleted with this object.
    const MgfMaterialDefinition *currentMaterialRef;
    String currentMaterialName;
    /// OWN: elements deleted in `_MgfMaterialSelection::~_MgfMaterialSelection`.
    ArrayList<MgfMaterialDefinition *> definitions;

    // Not copyable: declared, not defined
    _MgfMaterialSelection(const _MgfMaterialSelection &);
    _MgfMaterialSelection &operator=(const _MgfMaterialSelection &);

  public:
    // The material of the faces read before any material is used: the scene
    // builder's material with handle -1
    _MgfMaterialSelection(const String &initialName, BOOLEAN initialSided);
    ~_MgfMaterialSelection();

    // Material of the faces being read: the initial material or one of the definitions
    /// ARENA (return): definition of the `definitions` list or the initial one; valid while this
    /// object lives; never deleted by the caller.
    const MgfMaterialDefinition *getCurrentMaterial() const;
    /// ARENA: `materialRef`: definition of this object; never deleted here.
    void setCurrentMaterial(const MgfMaterialDefinition *materialRef);

    // Name of the current material context; empty when it is unnamed
    const String &getCurrentMaterialName() const;
    void setCurrentMaterialName(const String &name);

    // Keeps a definition; returns its index
    /// OWN: `definition`: ownership passes to the `definitions` list; deleted in the destructor.
    int addDefinition(MgfMaterialDefinition *definition);
    int getNumberOfDefinitions() const;
    /// ARENA (return): definition of the `definitions` list; valid while this object lives; never
    /// deleted by the caller.
    const MgfMaterialDefinition *getDefinition(int index) const;
};

#endif

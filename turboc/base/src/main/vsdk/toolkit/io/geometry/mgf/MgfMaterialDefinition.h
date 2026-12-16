#ifndef __MGF_MATERIAL_DEFINITION__
#define __MGF_MATERIAL_DEFINITION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfMaterial.h"

/**
A material the MGF reader gives a scene builder: the name of its material
context, the MGF material as the file wrote it (colors, spectra and
efficacies, roughnesses, complex index), and its sides as the reader applies
them (one-sided when the reader makes every surface one-sided). A builder
converts it into its own model, for instance with MgfMaterialConverter.
*/
class MgfMaterialDefinition {
  private:
    const String name;
    const MgfMaterial material;
    const BOOLEAN sided;

    // Not copyable: declared, not defined
    MgfMaterialDefinition(const MgfMaterialDefinition &);
    MgfMaterialDefinition &operator=(const MgfMaterialDefinition &);

  public:
    MgfMaterialDefinition(const String &inName, const MgfMaterial &inMaterial, BOOLEAN inSided);

    const String &getName() const;
    const MgfMaterial &getMaterial() const;
    BOOLEAN isSided() const;
};

#endif

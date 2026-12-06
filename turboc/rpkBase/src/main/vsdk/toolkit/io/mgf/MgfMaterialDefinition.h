#ifndef __MGF_MATERIAL_DEFINITION__
#define __MGF_MATERIAL_DEFINITION__

#include "java/lang/String.h"
#include "vsdk/toolkit/io/mgf/MgfMaterialLobe.h"

/**
A material as the MGF reader converts it: emission, reflection and
transmission lobes (NULL for an absent one) in the RGB color space of the
reader, the refraction index of the transmission and whether the material is
two-sided (false) or one-sided (true). The definition owns its lobes; a scene
builder copies what it keeps.
*/
class MgfMaterialDefinition {
  public:
    // Adopts the lobes
    MgfMaterialDefinition(
        const String &inName,
        const MgfMaterialLobe *inEmission,
        const MgfMaterialLobe *inReflection,
        const MgfMaterialLobe *inTransmission,
        double inRefractionIndexReal,
        double inRefractionIndexImaginary,
        bool inSided);
    ~MgfMaterialDefinition();

    const String &getName() const { return name; }
    const MgfMaterialLobe *getEmission() const { return emission; }
    const MgfMaterialLobe *getReflection() const { return reflection; }
    const MgfMaterialLobe *getTransmission() const { return transmission; }
    double getRefractionIndexReal() const { return refractionIndexReal; }
    double getRefractionIndexImaginary() const { return refractionIndexImaginary; }
    bool isSided() const { return sided; }

  private:
    // Not copyable: declared, not defined
    MgfMaterialDefinition(const MgfMaterialDefinition &);
    MgfMaterialDefinition &operator=(const MgfMaterialDefinition &);

    const String name;
    const MgfMaterialLobe *emission;
    const MgfMaterialLobe *reflection;
    const MgfMaterialLobe *transmission;
    const double refractionIndexReal;
    const double refractionIndexImaginary;
    const bool sided;
};

#endif

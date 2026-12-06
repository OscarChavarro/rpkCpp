#ifndef __MGF_MATERIAL_DEFINITION__
#define __MGF_MATERIAL_DEFINITION__

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/material/PhongLobe.h"

/**
A material as the MGF reader converts it: emission, reflection and
transmission lobes (null for an absent one) in the RGB color space of the
reader, the refraction index of the transmission and whether the material is
two-sided (false) or one-sided (true). The definition owns its lobes; a scene
builder copies what it keeps.
*/
class MgfMaterialDefinition {
  public:
    // Adopts the lobes
    MgfMaterialDefinition(
        const java::String &inName,
        const PhongLobe *inEmission,
        const PhongLobe *inReflection,
        const PhongLobe *inTransmission,
        double inRefractionIndexReal,
        double inRefractionIndexImaginary,
        bool inSided);
    ~MgfMaterialDefinition();
    MgfMaterialDefinition(const MgfMaterialDefinition &) = delete;
    MgfMaterialDefinition &operator=(const MgfMaterialDefinition &) = delete;

    const java::String &getName() const { return name; }
    const PhongLobe *getEmission() const { return emission; }
    const PhongLobe *getReflection() const { return reflection; }
    const PhongLobe *getTransmission() const { return transmission; }
    double getRefractionIndexReal() const { return refractionIndexReal; }
    double getRefractionIndexImaginary() const { return refractionIndexImaginary; }
    bool isSided() const { return sided; }

  private:
    const java::String name;
    const PhongLobe *emission;
    const PhongLobe *reflection;
    const PhongLobe *transmission;
    const double refractionIndexReal;
    const double refractionIndexImaginary;
    const bool sided;
};

#endif

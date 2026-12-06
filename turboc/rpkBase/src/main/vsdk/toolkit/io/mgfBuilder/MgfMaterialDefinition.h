#ifndef __MGF_MATERIAL_DEFINITION__
#define __MGF_MATERIAL_DEFINITION__

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/material/PhongLobe.h"

/**
A material as the MGF reader converts it: emission, reflection and
transmission lobes (NULL for an absent one) in the RGB color space of the
reader, the refraction index of the transmission and whether the material is
two-sided (false) or one-sided (true). The definition owns its lobes; a scene
builder copies what it keeps.
*/
class MgfMaterialDefinition {
  private:
    // Not copyable: declared, not defined
    MgfMaterialDefinition(const MgfMaterialDefinition &);
    MgfMaterialDefinition &operator=(const MgfMaterialDefinition &);

    const String name;
    const PhongLobe *emission;
    const PhongLobe *reflection;
    const PhongLobe *transmission;
    const double refractionIndexReal;
    const double refractionIndexImaginary;
    const bool sided;

  public:
    // Adopts the lobes
    MgfMaterialDefinition(
        const String &inName,
        const PhongLobe *inEmission,
        const PhongLobe *inReflection,
        const PhongLobe *inTransmission,
        double inRefractionIndexReal,
        double inRefractionIndexImaginary,
        bool inSided);
    ~MgfMaterialDefinition();

    const String &getName() const;
    const PhongLobe *getEmission() const;
    const PhongLobe *getReflection() const;
    const PhongLobe *getTransmission() const;
    double getRefractionIndexReal() const;
    double getRefractionIndexImaginary() const;
    bool isSided() const;
};

inline const String &
MgfMaterialDefinition::getName() const {
    return name;
}

inline const PhongLobe *
MgfMaterialDefinition::getEmission() const {
    return emission;
}

inline const PhongLobe *
MgfMaterialDefinition::getReflection() const {
    return reflection;
}

inline const PhongLobe *
MgfMaterialDefinition::getTransmission() const {
    return transmission;
}

inline double
MgfMaterialDefinition::getRefractionIndexReal() const {
    return refractionIndexReal;
}

inline double
MgfMaterialDefinition::getRefractionIndexImaginary() const {
    return refractionIndexImaginary;
}

inline bool
MgfMaterialDefinition::isSided() const {
    return sided;
}

#endif

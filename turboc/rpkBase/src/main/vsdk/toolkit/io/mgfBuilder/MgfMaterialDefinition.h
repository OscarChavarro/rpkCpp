#ifndef __MGF_MATERIAL_DEFINITION__
#define __MGF_MATERIAL_DEFINITION__

#include "java/lang/String.h"
#include "vsdk/toolkit/io/mgfBuilder/MgfMaterialLobe.h"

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
    const MgfMaterialLobe *emission;
    const MgfMaterialLobe *reflection;
    const MgfMaterialLobe *transmission;
    const double refractionIndexReal;
    const double refractionIndexImaginary;
    const bool sided;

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

    const String &getName() const;
    const MgfMaterialLobe *getEmission() const;
    const MgfMaterialLobe *getReflection() const;
    const MgfMaterialLobe *getTransmission() const;
    double getRefractionIndexReal() const;
    double getRefractionIndexImaginary() const;
    bool isSided() const;
};

inline const String &
MgfMaterialDefinition::getName() const {
    return name;
}

inline const MgfMaterialLobe *
MgfMaterialDefinition::getEmission() const {
    return emission;
}

inline const MgfMaterialLobe *
MgfMaterialDefinition::getReflection() const {
    return reflection;
}

inline const MgfMaterialLobe *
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

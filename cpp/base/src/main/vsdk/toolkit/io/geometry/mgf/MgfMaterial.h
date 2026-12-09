#ifndef __MGF_MATERIAL__
#define __MGF_MATERIAL__

#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialComponent.h"

/**
An MGF material as the file gives it: its five components, its complex
index of refraction ("ir") and its sides ("sides")
*/
class MgfMaterial {
  private:
    bool sided; // true if one-sided, false if two-sided
    double refractionIndexReal;
    double refractionIndexImaginary;
    MgfMaterialComponent diffuseReflection;
    MgfMaterialComponent diffuseTransmission;
    MgfMaterialComponent diffuseEmission;
    MgfMaterialComponent specularReflection;
    MgfMaterialComponent specularTransmission;

  public:
    // The default MGF material: a two-sided black absorber with index 1
    MgfMaterial();

    bool isSided() const;
    void setSided(bool value);

    double getRefractionIndexReal() const;
    double getRefractionIndexImaginary() const;
    void setRefractionIndex(double real, double imaginary);

    const MgfMaterialComponent &getDiffuseReflection() const;
    void setDiffuseReflection(const MgfMaterialComponent &value);
    const MgfMaterialComponent &getDiffuseTransmission() const;
    void setDiffuseTransmission(const MgfMaterialComponent &value);
    const MgfMaterialComponent &getDiffuseEmission() const;
    void setDiffuseEmission(const MgfMaterialComponent &value);
    const MgfMaterialComponent &getSpecularReflection() const;
    void setSpecularReflection(const MgfMaterialComponent &value);
    const MgfMaterialComponent &getSpecularTransmission() const;
    void setSpecularTransmission(const MgfMaterialComponent &value);
};

#endif

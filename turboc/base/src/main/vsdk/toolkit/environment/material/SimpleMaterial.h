#ifndef __SIMPLE_MATERIAL__
#define __SIMPLE_MATERIAL__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/Entity.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/material/Material.h"

class SimpleMaterial : public Entity, public Material {
  private:
    ColorRgb ambient;
    ColorRgb diffuse;
    ColorRgb specular;
    ColorRgb emission;
    ColorRgb transmittance;
    BOOLEAN doubleSided;
    double reflectionCoefficient;
    double refractionCoefficient;
    double indexOfRefraction;
    String name;
    double opacity;
    double phongExponent;

  public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// Resolves the `instanceOf` inherited from both `Entity` and `Material`
    BOOLEAN instanceOf(const Class &type) const
    {
        return Entity::instanceOf(type);
    }

    SimpleMaterial();
    SimpleMaterial(const SimpleMaterial& m);
    SimpleMaterial(
        const String& name,
        const ColorRgb& ambient,
        const ColorRgb& diffuse,
        const ColorRgb& specular,
        const ColorRgb& emission,
        const ColorRgb& transmittance,
        BOOLEAN doubleSided,
        double reflectionCoefficient,
        double refractionCoefficient,
        double indexOfRefraction,
        double opacity,
        double phongExponent);

    SimpleMaterial(
        const String& name,
        const ColorRgb& ambient,
        const ColorRgb& diffuse,
        const ColorRgb& specular,
        BOOLEAN doubleSided,
        double reflectionCoefficient,
        double refractionCoefficient,
        double opacity,
        double phongExponent);
    virtual ~SimpleMaterial() {}

    const String& getName() const;

    SimpleMaterial withName(const String& n) const;
    SimpleMaterial withAmbient(const ColorRgb& a) const;
    SimpleMaterial withDiffuse(const ColorRgb& d) const;
    SimpleMaterial withSpecular(const ColorRgb& s) const;
    SimpleMaterial withEmission(const ColorRgb& e) const;
    SimpleMaterial withTransmittance(const ColorRgb& t) const;
    SimpleMaterial withPhongExponent(double p) const;
    SimpleMaterial withReflectionCoefficient(double kr) const;
    SimpleMaterial withRefractionCoefficient(double kr) const;
    SimpleMaterial withIndexOfRefraction(double ior) const;
    SimpleMaterial withOpacity(double a) const;
    SimpleMaterial withDoubleSided(BOOLEAN b) const;

    BOOLEAN isDoubleSided() const;

    ColorRgb getAmbient() const;
    const ColorRgb& getAmbientReference() const;
    ColorRgb getDiffuse() const;
    const ColorRgb& getDiffuseReference() const;
    ColorRgb getSpecular() const;
    const ColorRgb& getSpecularReference() const;
    ColorRgb getEmission() const;
    const ColorRgb& getEmissionReference() const;
    ColorRgb getTransmittance() const;
    const ColorRgb& getTransmittanceReference() const;

    double getPhongExponent() const;
    double getReflectionCoefficient() const;
    double getRefractionCoefficient() const;
    double getIndexOfRefraction() const;
    double getOpacity() const;

    String toString() const;

    /// OWN (return): new object; the caller deletes it.
    Material *copy() const;
    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    /// BORROW (return): this object; never deleted by the caller.
    Material *translate(Vector3Dd *vectorRef);
    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    /// BORROW (return): this object; never deleted by the caller.
    Material *rotate(Vector3Dd *vectorRef);
    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    /// BORROW (return): this object; never deleted by the caller.
    Material *scale(Vector3Dd *vectorRef);
};

#endif

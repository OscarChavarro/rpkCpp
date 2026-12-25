#ifndef __PHONG_MATERIAL__
#define __PHONG_MATERIAL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Class.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/material/Material.h"
#include "vsdk/toolkit/environment/material/PhongLobe.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/environment/material/SurfaceShadingPoint.h"
#include "vsdk/toolkit/environment/material/Texture.h"

/**
Surface material made of Phong lobes, as MGF scenes describe materials: an
optional reflection lobe, an optional transmission lobe, an optional emission
lobe, an optional color texture that replaces the diffuse reflection, a name
and a sidedness (one-sided surfaces scatter and emit on their front only).

It answers the integrated quantities a radiosity solver consumes:
scatteredPower (reflectance plus transmittance by component) and emittance
by component, and the directional ones a raytracer consumes: evaluation,
sampling from supplied variates and the density of a direction, for the
scattering (reflection, transmission and the texture, which scatters as a
diffuse reflector whose albedo is the texture color) and for the emission
(diffuse only). Their conventions are PhongLobe's; the arithmetic is
RenderPark's, so results are bit-identical to its split BSDF and Phong EDF.

Media. Transmission needs the refraction index on both sides of the
surface: the directional scattering functions take the materials of the
medium the ray comes from (inMedium) and of the one beyond (outMedium), and
read their getRefractionIndex(). A null medium in evaluation and sampling
has the index 0 (RenderPark's unset index); in densityOf it has the vacuum
index 1. A material without transmission lobe has the vacuum index.

Ownership and copies. The material owns its lobes and its name; the texture
is shared, read-only and owned by whoever loaded it, and must outlive every
material that refers to it. Construction adopts the lobes passed in (NULL
for an absent lobe). The material is immutable once built, so one instance
can be read from any number of threads. copy() is a deep copy of the lobes and
the name that shares the texture. The geometric transforms of Material do not
change a surface material and return the material itself.
*/
class PhongMaterial : public Material {
  private:
    /// OWN: deleted in `PhongMaterial::~PhongMaterial`.
    char *name;
    const BOOLEAN sided;
    /// OWN: deleted in `PhongMaterial::~PhongMaterial`.
    const PhongLobe *reflection;
    /// OWN: deleted in `PhongMaterial::~PhongMaterial`.
    const PhongLobe *transmission;
    /// OWN: deleted in `PhongMaterial::~PhongMaterial`.
    const PhongLobe *emission;
    /// SHARED: read-only texture owned by whoever loaded it; must outlive every material that uses
    /// it; never deleted here.
    const Texture *textureRef;
    const double storedRefractionIndexReal;
    const double storedRefractionIndexImaginary;

    ColorRgb textureColor(const SurfaceShadingPoint &point) const;
    /// BORROW: `texturePartRef`, `reflectionPartRef`, `transmissionPartRef`,
    /// `reflectionComponentsRef`, `transmissionComponentsRef`: valid during the call; never deleted
    /// here.
    void samplingProbabilities(
        const SurfaceShadingPoint &point,
        int components,
        double *texturePartRef,
        double *reflectionPartRef,
        double *transmissionPartRef,
        int *reflectionComponentsRef,
        int *transmissionComponentsRef) const;

    // C++ port note: the copy of the name, shared by the constructors (the
    // first one delegates to the second in the cpp port)
    /// BORROW: `inNameRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static char *copyName(const char *inNameRef);

    // C++ port note: not copyable (deleted in the cpp port): declared and
    // not defined
    PhongMaterial(const PhongMaterial &);
    PhongMaterial &operator=(const PhongMaterial &);

  public:
    /**
    The texture color replaces this component of the scattered power
    when a texture is present.
    */
    enum { TEXTURED_COMPONENT = ScatteringComponent::REFLECTION_DIFFUSE };

    /// BORROW: `inNameRef`: valid during the call; never deleted here.
    /// OWN: `inReflection`, `inTransmission`, `inEmission`: ownership passes to this material;
    /// deleted in the destructor; may be null.
    /// SHARED: `inTextureRef`: read-only texture of whoever loaded it, kept in `textureRef`; must
    /// outlive this material; may be null.
    PhongMaterial(
        const char *inNameRef,
        const PhongLobe *inReflection,
        const PhongLobe *inTransmission,
        const PhongLobe *inEmission,
        const Texture *inTextureRef,
        BOOLEAN inSided);

    /** As above, with the complex refraction index of the transmission lobe */
    /// BORROW: `inNameRef`: valid during the call; never deleted here.
    /// OWN: `inReflection`, `inTransmission`, `inEmission`: ownership passes to this material;
    /// deleted in the destructor; may be null.
    /// SHARED: `inTextureRef`: read-only texture of whoever loaded it, kept in `textureRef`; must
    /// outlive this material; may be null.
    PhongMaterial(
        const char *inNameRef,
        const PhongLobe *inReflection,
        const PhongLobe *inTransmission,
        const PhongLobe *inEmission,
        const Texture *inTextureRef,
        BOOLEAN inSided,
        double inRefractionIndexReal,
        double inRefractionIndexImaginary);
    virtual ~PhongMaterial();

    /// BORROW (return): attribute `name`; never deleted by the caller.
    const char *getName() const;
    BOOLEAN isSided() const;
    BOOLEAN isTextured() const;
    BOOLEAN hasEmission() const;
    /// BORROW (return): attribute `reflection`; never deleted by the caller.
    const PhongLobe *getReflection() const;
    /// BORROW (return): attribute `transmission`; never deleted by the caller.
    const PhongLobe *getTransmission() const;
    /// BORROW (return): attribute `emission`; never deleted by the caller.
    const PhongLobe *getEmission() const;
    /// SHARED (return): read-only texture of whoever loaded it, or null; never deleted by the
    /// caller.
    const Texture *getTexture() const;

    /**
    Integrated reflectance plus transmittance of the requested components
    (ScatteringComponent mask covering both lobes). When the material is
    textured and TEXTURED_COMPONENT is requested, the texture color at
    textureCoordinate (its x and y) is added first and that component is
    then left out of the reflection lobe. A null textureCoordinate means
    the coordinate is unknown: a warning is reported and the texture adds
    nothing.
    */
    /// BORROW: `textureCoordinateRef`: valid during the call; never deleted here.
    ColorRgb scatteredPower(int components, const Vector3Dd *textureCoordinateRef) const;

    /**
    Integrated emittance of the requested components (ScatteringComponent
    DIFFUSE, GLOSSY, SPECULAR), black when the material does not emit.
    */
    ColorRgb emittance(int components) const;

    /**
    Real part of the refraction index seen by a ray that crosses the
    surface: the transmission lobe's, 1 (vacuum) without one
    */
    double getRefractionIndex() const;

    /** Imaginary part of the transmission lobe's refraction index, 0 without one */
    double getRefractionIndexImaginary() const;

    /**
    Approximate real refraction index equivalent to the complex one
    (getRefractionIndex(), getRefractionIndexImaginary()), with the same
    normal-incidence Fresnel reflectance (Graphics Gems II, p. 289)
    */
    double getGeometricRefractionIndex() const;

    /** Stored refraction index, also without transmission lobe (for persistence) */
    double getStoredRefractionIndexReal() const;
    double getStoredRefractionIndexImaginary() const;

    /**
    Scattering (BSDF) value for the requested components (ScatteringComponent
    mask over both lobes). The transmission part is added only when the
    material has a reflection lobe, as RenderPark does.
    */
    /// BORROW: `inMediumRef`, `outMediumRef`: valid during the call; never deleted here.
    ColorRgb scatteringEvaluate(
        const SurfaceShadingPoint &point,
        const PhongMaterial *inMediumRef,
        const PhongMaterial *outMediumRef,
        const Vector3Dd &in,
        const Vector3Dd &out,
        int components) const;

    /**
    Samples a scattered direction: the first variate chooses the texture,
    the reflection or the transmission in proportion to their average
    albedos (and absorption, with Russian roulette), then the chosen part
    samples the direction; *density is the density of the direction summed
    over all parts, 0 when no direction was produced
    */
    /// BORROW: `inMediumRef`, `outMediumRef`, `densityRef`: valid during the call; never deleted
    /// here.
    Vector3Dd scatteringSample(
        const SurfaceShadingPoint &point,
        const PhongMaterial *inMediumRef,
        const PhongMaterial *outMediumRef,
        const Vector3Dd &in,
        BOOLEAN russianRoulette,
        int components,
        double x1,
        double x2,
        double *densityRef) const;

    /**
    Density with which scatteringSample (without Russian roulette)
    produces `out`, and the survival probability of the roulette
    */
    /// BORROW: `inMediumRef`, `outMediumRef`, `densityRef`, `survivalRef`: valid during the call;
    /// never deleted here.
    void scatteringDensity(
        const SurfaceShadingPoint &point,
        const PhongMaterial *inMediumRef,
        const PhongMaterial *outMediumRef,
        const Vector3Dd &in,
        const Vector3Dd &out,
        int components,
        double *densityRef,
        double *survivalRef) const;

    /**
    scatteringEvaluate of each requested component on its own, into
    componentValues[i] for component 1 << i (black for the others, six
    entries); returns their sum
    */
    /// BORROW: `inMediumRef`, `outMediumRef`, `componentValuesRef`: valid during the call; never
    /// deleted here.
    ColorRgb scatteringEvaluateComponents(
        const SurfaceShadingPoint &point,
        const PhongMaterial *inMediumRef,
        const PhongMaterial *outMediumRef,
        const Vector3Dd &in,
        const Vector3Dd &out,
        int components,
        ColorRgb *componentValuesRef) const;

    /**
    Emitted radiance into `out` of the requested emission components (only
    the diffuse one emits: Kd / pi), and, when density is not null, the
    density of `out` under emissionSample. Black when the point or its
    normal is unknown (reported), or `out` is below the surface.
    */
    /// BORROW: `pointRef`, `densityRef`: valid during the call; never deleted here.
    ColorRgb emissionEvaluate(
        const SurfaceShadingPoint *pointRef,
        const Vector3Dd &out,
        int components,
        double *densityRef) const;

    /**
    Samples an emitted direction (cosine distributed around the normal when
    the diffuse component is requested; (0, 0, 1) otherwise or when the
    normal is unknown); the radiance along it and its density go to the
    non-null pointers
    */
    /// BORROW: `pointRef`, `radianceRef`, `densityRef`: valid during the call; never deleted here.
    Vector3Dd emissionSample(
        const SurfaceShadingPoint *pointRef,
        int components,
        double xi1,
        double xi2,
        ColorRgb *radianceRef,
        double *densityRef) const;

    /// OWN (return): new object; the caller deletes it.
    virtual Material *copy() const;
    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    /// BORROW (return): this object; never deleted by the caller.
    virtual Material *translate(Vector3Dd *vectorRef);
    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    /// BORROW (return): this object; never deleted by the caller.
    virtual Material *rotate(Vector3Dd *vectorRef);
    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    /// BORROW (return): this object; never deleted by the caller.
    virtual Material *scale(Vector3Dd *vectorRef);

    /// Run time class descriptor (see `Class`)
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;
};

inline const char *
PhongMaterial::getName() const {
    return name;
}

inline BOOLEAN
PhongMaterial::isSided() const {
    return sided;
}

inline BOOLEAN
PhongMaterial::isTextured() const {
    return textureRef != NULL;
}

inline BOOLEAN
PhongMaterial::hasEmission() const {
    return emission != NULL;
}

inline const PhongLobe *
PhongMaterial::getReflection() const {
    return reflection;
}

inline const PhongLobe *
PhongMaterial::getTransmission() const {
    return transmission;
}

inline const PhongLobe *
PhongMaterial::getEmission() const {
    return emission;
}

inline const Texture *
PhongMaterial::getTexture() const {
    return textureRef;
}

inline double
PhongMaterial::getRefractionIndex() const {
    return transmission != NULL ? storedRefractionIndexReal : 1.0;
}

inline double
PhongMaterial::getRefractionIndexImaginary() const {
    return transmission != NULL ? storedRefractionIndexImaginary : 0.0;
}

inline double
PhongMaterial::getStoredRefractionIndexReal() const {
    return storedRefractionIndexReal;
}

inline double
PhongMaterial::getStoredRefractionIndexImaginary() const {
    return storedRefractionIndexImaginary;
}

#endif

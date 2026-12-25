#ifndef __MGF_MATERIAL_CONVERTER__
#define __MGF_MATERIAL_CONVERTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/Cie.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialDefinition.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfWarningReporter.h"

/**
Turns an MGF material into a VITRAL PhongMaterial: each component's (x, y)
and value become RGB in a color space (clipped to its gamut), the
reflectances and transmittances are scaled down when they add up to 1 or
more, the emittance goes from lumens to watts through the luminous efficacy
of its own color (the "ed" page), a roughness a becomes the Phong exponent
(0.6 / a)^2, and the index of refraction is kept for transmitting materials
only.

Two options change the conversion: the emittance through the color space's
white efficacy instead (RenderPark's conversion before 2026-12-09), and the
Phong exponent of the MGF application notes, off by default (owner decisions
D6 and D7 of rpkCpp doc/mgfPlan.md).
*/
class MgfMaterialConverter {
  private:
    Cie colorSpace;
    BOOLEAN monochrome;
    BOOLEAN emittanceByColorEfficacy;
    BOOLEAN mgfNotesPhongExponent;
    double epsilon;

    /// BORROW: `warningsRef`: valid during the call; never deleted here.
    ColorRgb convertColor(const MgfColor &color, double intensity, MgfWarningReporter *warningsRef) const;
    ColorRgb grayOf(const ColorRgb &color) const;
    /// BORROW: `rgbRef`: valid during the call; never deleted here.
    static BOOLEAN clipGamut(double *rgbRef);
    static double colorMax(const ColorRgb &color);
    double phongExponent(double roughness) const;
    /// BORROW: `warningsRef`: valid during the call; never deleted here.
    double edEfficacyInLumensPerWatt(const MgfColor &color, MgfWarningReporter *warningsRef) const;
    /// BORROW: `warningsRef`, `messageRef`: valid during the call; never deleted here.
    static void warn(MgfWarningReporter *warningsRef, const char *messageRef);

  public:
    // RGB of the default Cie, in color
    MgfMaterialConverter();

    /// RGB color space MGF colors (CIE xy) are converted into
    const Cie &getColorSpace() const;
    void setColorSpace(const Cie &value);

    /// Colors become greys of the same luminance
    BOOLEAN isMonochrome() const;
    void setMonochrome(BOOLEAN value);

    /// "ed" goes from lumens to watts with the efficacy of its own color
    /// (its spectrum), as the "ed" page says (the default); false uses the
    /// color space's white efficacy (Cie::WHITE_EFFICACY_LUMENS_PER_WATT by
    /// default) instead
    BOOLEAN isEmittanceByColorEfficacy() const;
    void setEmittanceByColorEfficacy(BOOLEAN value);

    /// A roughness a gives the Phong exponent 2 / a^2, the conversion of the
    /// MGF application notes ("Converting between Phong specular power and
    /// Gaussian roughness"), instead of (0.6 / a)^2
    BOOLEAN isMgfNotesPhongExponent() const;
    void setMgfNotesPhongExponent(BOOLEAN value);

    // The new material is the caller's. warnings may be NULL
    /// BORROW: `definitionRef`, `warningsRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    PhongMaterial *convert(const MgfMaterialDefinition *definitionRef, MgfWarningReporter *warningsRef) const;
};

#endif

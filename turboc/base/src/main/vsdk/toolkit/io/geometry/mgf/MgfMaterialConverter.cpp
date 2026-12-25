#include "java/lang/Double.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialConverter.h"

MgfMaterialConverter::MgfMaterialConverter():
    colorSpace(),
    monochrome(FALSE),
    emittanceByColorEfficacy(TRUE),
    mgfNotesPhongExponent(FALSE),
    epsilon(VSDK::EPSILON)
{
}

const Cie &
MgfMaterialConverter::getColorSpace() const {
    return colorSpace;
}

void
MgfMaterialConverter::setColorSpace(const Cie &value) {
    colorSpace = value;
}

BOOLEAN
MgfMaterialConverter::isMonochrome() const {
    return monochrome;
}

void
MgfMaterialConverter::setMonochrome(BOOLEAN value) {
    monochrome = value;
}

BOOLEAN
MgfMaterialConverter::isEmittanceByColorEfficacy() const {
    return emittanceByColorEfficacy;
}

void
MgfMaterialConverter::setEmittanceByColorEfficacy(BOOLEAN value) {
    emittanceByColorEfficacy = value;
}

BOOLEAN
MgfMaterialConverter::isMgfNotesPhongExponent() const {
    return mgfNotesPhongExponent;
}

void
MgfMaterialConverter::setMgfNotesPhongExponent(BOOLEAN value) {
    mgfNotesPhongExponent = value;
}

void
MgfMaterialConverter::warn(MgfWarningReporter *warningsRef, const char *messageRef) {
    if ( warningsRef != NULL ) {
        warningsRef->warning(messageRef);
    }
}

/**
Returns true if the color was desaturated during clipping against the
monitor gamut
*/
BOOLEAN
MgfMaterialConverter::clipGamut(double *rgbRef) {
    // Really SHOULD desaturate instead of just clipping!
    BOOLEAN desaturated = FALSE;
    for ( int i = 0; i < 3; i++ ) {
        if ( rgbRef[i] < 0.0 ) {
            rgbRef[i] = 0.0;
            desaturated = TRUE;
        }
    }
    return desaturated;
}

/**
The largest of the RGB samples. Every wavelength of the visible spectrum
should be checked; as a first approximation only the three primaries are
*/
double
MgfMaterialConverter::colorMax(const ColorRgb &color) {
    const double samples[3] = {color.getR(), color.getG(), color.getB()};
    double mx = -Double::MAX_VALUE;
    for ( int i = 0; i < 3; i++ ) {
        if ( samples[i] > mx ) {
            mx = samples[i];
        }
    }
    return mx;
}

/**
Specular power = (0.6 / roughness)^2, or 2 / roughness^2 with the MGF
notes' conversion; 0 for a smooth surface
*/
double
MgfMaterialConverter::phongExponent(double roughness) const {
    if ( roughness == 0.0 ) {
        return 0.0;
    }
    if ( mgfNotesPhongExponent ) {
        return 2.0 / (roughness * roughness);
    }
    const double n = 0.6 / roughness;
    return n * n;
}

/**
Lumens per watt of an emittance of the given color
*/
double
MgfMaterialConverter::edEfficacyInLumensPerWatt(const MgfColor &color, MgfWarningReporter *warningsRef) const {
    if ( !emittanceByColorEfficacy ) {
        return colorSpace.getEfficacyInLumensPerWatt();
    }
    const double efficacyInLumensPerWatt = color.withRepresentation(MgfColor::EFFICACY_IS_SET).getEfficacyInLumensPerWatt();
    if ( efficacyInLumensPerWatt <= epsilon ) {
        warn(warningsRef, "emittance color without luminous efficacy ... using the color space's");
        return colorSpace.getEfficacyInLumensPerWatt();
    }
    return efficacyInLumensPerWatt;
}

/**
The RGB of an MGF color of the given value
*/
ColorRgb
MgfMaterialConverter::convertColor(const MgfColor &color, double intensity, MgfWarningReporter *warningsRef) const {
    double xyz[3];
    double rgb[3];

    const MgfColor xy = color.withRepresentation(MgfColor::XY_IS_SET);
    if ( xy.getChromaticityY() > epsilon ) {
        xyz[0] = xy.getChromaticityX() / xy.getChromaticityY() * intensity;
        xyz[1] = 1.0 * intensity;
        xyz[2] = (1.0 - xy.getChromaticityX() - xy.getChromaticityY()) / xy.getChromaticityY() * intensity;
    } else {
        warn(warningsRef, "invalid color specification (Y<=0) ... setting to black");
        xyz[0] = 0.0;
        xyz[1] = 0.0;
        xyz[2] = 0.0;
    }

    if ( xyz[0] < 0.0 || xyz[1] < 0.0 || xyz[2] < 0.0 ) {
        warn(warningsRef, "invalid color specification (negative CIE XYZ components) ... clipping to zero");
        for ( int i = 0; i < 3; i++ ) {
            if ( xyz[i] < 0.0 ) {
                xyz[i] = 0.0;
            }
        }
    }

    colorSpace.transformColorFromXYZ2RGB(xyz, rgb);
    if ( clipGamut(rgb) ) {
        warn(warningsRef, "color desaturated during gamut clipping");
    }
    return ColorRgb(rgb[0], rgb[1], rgb[2]);
}

ColorRgb
MgfMaterialConverter::grayOf(const ColorRgb &color) const {
    const double gray = colorSpace.spectrumGray(color.getR(), color.getG(), color.getB());
    return ColorRgb(gray, gray, gray);
}

PhongMaterial *
MgfMaterialConverter::convert(const MgfMaterialDefinition *definitionRef, MgfWarningReporter *warningsRef) const {
    const MgfMaterial &material = definitionRef->getMaterial();

    // Intensities and chromaticities to RGB: "ed" is in lumens / m^2, the
    // reflectances and transmittances have no units
    ColorRgb edInLumensPerSquareMeter = convertColor(material.getDiffuseEmission().getColor(), material.getDiffuseEmission().getValue(), warningsRef);
    ColorRgb Rd = convertColor(material.getDiffuseReflection().getColor(), material.getDiffuseReflection().getValue(), warningsRef);
    ColorRgb Td = convertColor(material.getDiffuseTransmission().getColor(), material.getDiffuseTransmission().getValue(), warningsRef);
    ColorRgb Rs = convertColor(material.getSpecularReflection().getColor(), material.getSpecularReflection().getValue(), warningsRef);
    ColorRgb Ts = convertColor(material.getSpecularTransmission().getColor(), material.getSpecularTransmission().getValue(), warningsRef);

    // Check/correct range of reflectances and transmittances
    double a = colorMax(Rd.add(Rs));
    if ( a > 1.0 - epsilon ) {
        warn(warningsRef, "invalid material specification: total reflectance shall be < 1");
        a = (1.0 - epsilon) / a;
        Rd = Rd.multiply(a);
        Rs = Rs.multiply(a);
    }

    a = colorMax(Td.add(Ts));
    if ( a > 1.0 - epsilon ) {
        warn(warningsRef, "invalid material specification: total transmittance shall be < 1");
        a = (1.0 - epsilon) / a;
        Td = Td.multiply(a);
        Ts = Ts.multiply(a);
    }

    // Convert lumen / m^2 to W / m^2
    ColorRgb edInWattsPerSquareMeter = edInLumensPerSquareMeter.multiply(
        1.0 / edEfficacyInLumensPerWatt(material.getDiffuseEmission().getColor(), warningsRef));

    ColorRgb esInWattsPerSquareMeter(0.0, 0.0, 0.0);

    if ( monochrome ) {
        edInWattsPerSquareMeter = grayOf(edInWattsPerSquareMeter);
        esInWattsPerSquareMeter = grayOf(esInWattsPerSquareMeter);
        Rd = grayOf(Rd);
        Rs = grayOf(Rs);
        Td = grayOf(Td);
        Ts = grayOf(Ts);
    }

    /// OWN: handed to `emission`.
    PhongLobe *emission = NULL;
    if ( !edInWattsPerSquareMeter.isBlack() || !esInWattsPerSquareMeter.isBlack() ) {
        emission = new PhongLobe(edInWattsPerSquareMeter, esInWattsPerSquareMeter, 0.0);
    }

    /// OWN: handed to `reflection`.
    PhongLobe *reflection = NULL;
    if ( !Rd.isBlack() || !Rs.isBlack() ) {
        reflection = new PhongLobe(Rd, Rs, phongExponent(material.getSpecularReflection().getRoughness()));
    }

    /// OWN: handed to `transmission`.
    PhongLobe *transmission = NULL;
    double refractionIndexReal = 1.0;
    double refractionIndexImaginary = 0.0;
    if ( !Td.isBlack() || !Ts.isBlack() ) {
        transmission = new PhongLobe(Td, Ts, phongExponent(material.getSpecularTransmission().getRoughness()));
        refractionIndexReal = material.getRefractionIndexReal();
        refractionIndexImaginary = material.getRefractionIndexImaginary();
    }

    return new PhongMaterial(
        definitionRef->getName().c_str(),
        reflection,
        transmission,
        emission,
        NULL,
        definitionRef->isSided(),
        refractionIndexReal,
        refractionIndexImaginary);
}

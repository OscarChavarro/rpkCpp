#include <string.h>

#include "MgfTraceSceneBuilder.h"

MgfTraceSceneBuilder::MgfTraceSceneBuilder(MgfSceneBuilder *inTarget, FILE *inOutput):
    target(inTarget),
    output(inOutput),
    converter()
{
}

/**
Writes the double as glibc's printf "%a" does: "0x1.<hex digits>p<+-exponent>"
for normal numbers, without the trailing zero digits (and without the point
when no digit is left), "0x0.<hex digits>p-1022" for subnormal ones,
"0x0p+0" for zero, "inf" and "nan", each with a '-' when the sign bit is set.
The bits are read in the byte order of the x86 processors (little endian)
*/
void
MgfTraceSceneBuilder::writeHexadecimal(double value) {
    const char *hexadecimalDigits = "0123456789abcdef";
    unsigned char bytes[8];
    char digits[14];
    int numberOfDigits;
    int exponent;
    int i;

    memcpy(bytes, &value, sizeof(bytes));
    exponent = ((bytes[7] & 0x7f) << 4) | (bytes[6] >> 4);

    // The 52 bits of the fraction, as 13 hexadecimal digits
    digits[0] = hexadecimalDigits[bytes[6] & 0x0f];
    for ( i = 0; i < 6; i++ ) {
        digits[1 + 2 * i] = hexadecimalDigits[bytes[5 - i] >> 4];
        digits[2 + 2 * i] = hexadecimalDigits[bytes[5 - i] & 0x0f];
    }
    numberOfDigits = 13;
    while ( numberOfDigits > 0 && digits[numberOfDigits - 1] == '0' ) {
        numberOfDigits--;
    }
    digits[numberOfDigits] = '\0';

    if ( (bytes[7] & 0x80) != 0 ) {
        fputc('-', output);
    }
    if ( exponent == 0x7ff ) {
        fputs(numberOfDigits == 0 ? "inf" : "nan", output);
    } else if ( exponent == 0 && numberOfDigits == 0 ) {
        fputs("0x0p+0", output);
    } else if ( exponent == 0 ) {
        fprintf(output, "0x0.%sp-1022", digits);
    } else if ( numberOfDigits == 0 ) {
        fprintf(output, "0x1p%+d", exponent - 1023);
    } else {
        fprintf(output, "0x1.%sp%+d", digits, exponent - 1023);
    }
}

void
MgfTraceSceneBuilder::writeLobe(const char *label, const PhongLobe *lobe) {
    if ( lobe == NULL ) {
        fprintf(output, " %s=none", label);
        return;
    }
    const ColorRgb &d = lobe->getDiffuse();
    const ColorRgb &s = lobe->getNonDiffuse();
    fprintf(output, " %s=(", label);
    writeHexadecimal(d.getR());
    fputc(' ', output);
    writeHexadecimal(d.getG());
    fputc(' ', output);
    writeHexadecimal(d.getB());
    fputs(" | ", output);
    writeHexadecimal(s.getR());
    fputc(' ', output);
    writeHexadecimal(s.getG());
    fputc(' ', output);
    writeHexadecimal(s.getB());
    fputs(" | ", output);
    writeHexadecimal(lobe->getExponent());
    fputc(')', output);
}

/**
A component: value, roughness, the representations the color was given in,
and its (x, y), efficacy and spectrum, all computed
*/
void
MgfTraceSceneBuilder::writeComponent(const char *label, const MgfMaterialComponent &component) {
    const MgfColor &given = component.getColor();
    const MgfColor color = given.withRepresentation(MgfColor::XY_IS_SET | MgfColor::SPECTRUM_IS_SET | MgfColor::EFFICACY_IS_SET);
    int i;

    fprintf(output, " %s=(", label);
    writeHexadecimal(component.getValue());
    fputc(' ', output);
    writeHexadecimal(component.getRoughness());
    fprintf(output, " | flags=%o xy=(", given.getFlags());
    writeHexadecimal(color.getChromaticityX());
    fputc(' ', output);
    writeHexadecimal(color.getChromaticityY());
    fputs(") eff=", output);
    writeHexadecimal(color.getEfficacyInLumensPerWatt());
    fputs(" spectrum=", output);
    for ( i = 0; i < MgfColor::NUMBER_OF_SPECTRAL_SAMPLES; i++ ) {
        fprintf(output, "%s%d", i == 0 ? "" : ",", color.getSample(i));
    }
    fputc(')', output);
}

void
MgfTraceSceneBuilder::writeRecord(const MgfMaterialDefinition *definition) {
    const MgfMaterial &material = definition->getMaterial();
    fprintf(output, "materialRecord '%s' sides=%d ir=(", definition->getName().c_str(),
        material.isSided() ? 1 : 2);
    writeHexadecimal(material.getRefractionIndexReal());
    fputc(' ', output);
    writeHexadecimal(material.getRefractionIndexImaginary());
    fputc(')', output);
    writeComponent("rd", material.getDiffuseReflection());
    writeComponent("td", material.getDiffuseTransmission());
    writeComponent("ed", material.getDiffuseEmission());
    writeComponent("rs", material.getSpecularReflection());
    writeComponent("ts", material.getSpecularTransmission());
    fputc('\n', output);
}

int
MgfTraceSceneBuilder::defineMaterial(const MgfMaterialDefinition *definition, MgfWarningReporter *warnings) {
    const int handle = target->defineMaterial(definition, warnings);
    writeRecord(definition);
    const PhongMaterial *material = converter.convert(definition, NULL);
    fprintf(output, "defineMaterial '%s'", definition->getName().c_str());
    writeLobe("emission", material->getEmission());
    writeLobe("reflection", material->getReflection());
    writeLobe("transmission", material->getTransmission());
    fputs(" ir=(", output);
    writeHexadecimal(material->getStoredRefractionIndexReal());
    fputc(' ', output);
    writeHexadecimal(material->getStoredRefractionIndexImaginary());
    fprintf(output, ") sided=%d -> %d\n", definition->isSided() ? 1 : 0, handle);
    delete material;
    return handle;
}

void
MgfTraceSceneBuilder::selectMaterial(int materialHandle) {
    fprintf(output, "selectMaterial %d\n", materialHandle);
    target->selectMaterial(materialHandle);
}

void
MgfTraceSceneBuilder::beginSurface() {
    fprintf(output, "beginSurface\n");
    target->beginSurface();
}

BOOLEAN
MgfTraceSceneBuilder::endSurface(const String &objectName) {
    const BOOLEAN kept = target->endSurface(objectName);
    fprintf(output, "endSurface '%s' -> %d\n", objectName.c_str(), kept ? 1 : 0);
    return kept;
}

BOOLEAN
MgfTraceSceneBuilder::beginObject() {
    const BOOLEAN opened = target->beginObject();
    fprintf(output, "beginObject -> %d\n", opened ? 1 : 0);
    return opened;
}

int
MgfTraceSceneBuilder::endObject() {
    const int result = target->endObject();
    fprintf(output, "endObject -> %d\n", result);
    return result;
}

void
MgfTraceSceneBuilder::beginScene() {
    fprintf(output, "beginScene\n");
    target->beginScene();
}

void
MgfTraceSceneBuilder::endScene() {
    fprintf(output, "endScene\n");
    target->endScene();
}

int
MgfTraceSceneBuilder::addVertex(const Vector3Dd &point, const Vector3Dd *normal) {
    const int handle = target->addVertex(point, normal);
    fputs("addVertex (", output);
    writeHexadecimal(point.x());
    fputc(' ', output);
    writeHexadecimal(point.y());
    fputc(' ', output);
    writeHexadecimal(point.z());
    fputc(')', output);
    if ( normal != NULL ) {
        fputs(" n=(", output);
        writeHexadecimal(normal->x());
        fputc(' ', output);
        writeHexadecimal(normal->y());
        fputc(' ', output);
        writeHexadecimal(normal->z());
        fputc(')', output);
    }
    fprintf(output, " -> %d\n", handle);
    return handle;
}

void
MgfTraceSceneBuilder::addBackVertex(int vertexHandle) {
    fprintf(output, "addBackVertex %d\n", vertexHandle);
    target->addBackVertex(vertexHandle);
}

void
MgfTraceSceneBuilder::addFace(int numberOfVertices, const int *vertexHandles, BOOLEAN reversed, BOOLEAN withBackFace) {
    int i;

    fprintf(output, "addFace");
    for ( i = 0; i < numberOfVertices; i++ ) {
        fprintf(output, " %d", vertexHandles[i]);
    }
    fprintf(output, " reversed=%d back=%d\n", reversed ? 1 : 0, withBackFace ? 1 : 0);
    target->addFace(numberOfVertices, vertexHandles, reversed, withBackFace);
}

MgfMaterialConverter &
MgfTraceSceneBuilder::getConverter() {
    return converter;
}

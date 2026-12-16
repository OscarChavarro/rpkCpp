#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.h"

MgfReaderConfiguration::MgfReaderConfiguration():
    singleSided(FALSE),
    lightQuarterCircleDivs(DEFAULT_QUARTER_CIRCLE_DIVS),
    reflectorQuarterCircleDivs(DEFAULT_QUARTER_CIRCLE_DIVS),
    initialMaterialName("(default)"),
    initialMaterialSided(FALSE),
    strict(FALSE)
{
}

BOOLEAN
MgfReaderConfiguration::isSingleSided() const {
    return singleSided;
}

void
MgfReaderConfiguration::setSingleSided(BOOLEAN value) {
    singleSided = value;
}

int
MgfReaderConfiguration::getLightQuarterCircleDivs() const {
    return lightQuarterCircleDivs;
}

void
MgfReaderConfiguration::setLightQuarterCircleDivs(int value) {
    lightQuarterCircleDivs = value;
}

int
MgfReaderConfiguration::getReflectorQuarterCircleDivs() const {
    return reflectorQuarterCircleDivs;
}

void
MgfReaderConfiguration::setReflectorQuarterCircleDivs(int value) {
    reflectorQuarterCircleDivs = value;
}

const String &
MgfReaderConfiguration::getInitialMaterialName() const {
    return initialMaterialName;
}

BOOLEAN
MgfReaderConfiguration::isInitialMaterialSided() const {
    return initialMaterialSided;
}

void
MgfReaderConfiguration::setInitialMaterial(const String &name, BOOLEAN sided) {
    initialMaterialName = name;
    initialMaterialSided = sided;
}

BOOLEAN
MgfReaderConfiguration::isStrict() const {
    return strict;
}

void
MgfReaderConfiguration::setStrict(BOOLEAN value) {
    strict = value;
}

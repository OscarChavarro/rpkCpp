#include "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.h"

MgfReaderConfiguration::MgfReaderConfiguration():
    singleSided(false),
    lightQuarterCircleDivs(DEFAULT_QUARTER_CIRCLE_DIVS),
    reflectorQuarterCircleDivs(DEFAULT_QUARTER_CIRCLE_DIVS),
    initialMaterialName("(default)"),
    initialMaterialSided(false),
    strict(false)
{
}

bool
MgfReaderConfiguration::isSingleSided() const {
    return singleSided;
}

void
MgfReaderConfiguration::setSingleSided(bool value) {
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

const java::String &
MgfReaderConfiguration::getInitialMaterialName() const {
    return initialMaterialName;
}

bool
MgfReaderConfiguration::isInitialMaterialSided() const {
    return initialMaterialSided;
}

void
MgfReaderConfiguration::setInitialMaterial(const java::String &name, bool sided) {
    initialMaterialName = name;
    initialMaterialSided = sided;
}

bool
MgfReaderConfiguration::isStrict() const {
    return strict;
}

void
MgfReaderConfiguration::setStrict(bool value) {
    strict = value;
}

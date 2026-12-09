#include "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.h"

MgfReaderConfiguration::MgfReaderConfiguration():
    singleSided(false),
    quarterCircleDivisions(DEFAULT_QUARTER_CIRCLE_DIVISIONS),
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
MgfReaderConfiguration::getQuarterCircleDivisions() const {
    return quarterCircleDivisions;
}

void
MgfReaderConfiguration::setQuarterCircleDivisions(int value) {
    quarterCircleDivisions = value;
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

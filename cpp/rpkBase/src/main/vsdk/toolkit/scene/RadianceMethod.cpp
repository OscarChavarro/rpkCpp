#include "vsdk/toolkit/scene/RadianceMethod.h"

RadianceMethod::RadianceMethod() {
}

RadianceMethod::~RadianceMethod() {
}

const RadianceHierarchyView *
RadianceMethod::getHierarchyView() const {
    return nullptr;
}

void
RadianceMethod::readSolution(const Scene * /*scene*/, const char * /*consumer*/) {
}

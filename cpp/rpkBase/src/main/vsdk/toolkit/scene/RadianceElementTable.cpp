#include "vsdk/toolkit/scene/RadianceElementTable.h"

RadianceElementTable::RadianceElementTable(const int inNumberOfFaces):
    elements(new RpkElement *[inNumberOfFaces > 0 ? inNumberOfFaces : 1]),
    numberOfFaces(inNumberOfFaces),
    hierarchyView(nullptr)
{
    for ( int i = 0; i < numberOfFaces; i++ ) {
        elements[i] = nullptr;
    }
}

RadianceElementTable::~RadianceElementTable() {
    delete[] elements;
}

#include "vsdk/toolkit/scene/DirectPotentialTable.h"

DirectPotentialTable::DirectPotentialTable(const int inNumberOfFaces):
    potentials(new double[inNumberOfFaces]),
    numberOfFaces(inNumberOfFaces),
    maximumPotential(0.0),
    maximumImportance(0.0)
{
    for ( int i = 0; i < numberOfFaces; i++ ) {
        potentials[i] = 0.0;
    }
}

DirectPotentialTable::~DirectPotentialTable() {
    delete[] potentials;
}

void
DirectPotentialTable::setMaximums(const double inMaximumPotential, const double inMaximumImportance) {
    maximumPotential = inMaximumPotential;
    maximumImportance = inMaximumImportance;
}

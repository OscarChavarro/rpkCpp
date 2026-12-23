#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinDirectPotentials.h"

GalerkinDirectPotentials::GalerkinDirectPotentials():
    potentials(NULL),
    numberOfFaces(0),
    maximumPotential(0.0),
    maximumImportance(0.0)
{
}

GalerkinDirectPotentials::~GalerkinDirectPotentials() {
    delete[] potentials;
    potentials = NULL;
}

void
GalerkinDirectPotentials::setNumberOfFaces(const int inNumberOfFaces) {
    if ( inNumberOfFaces == numberOfFaces ) {
        return;
    }
    delete[] potentials;
    numberOfFaces = inNumberOfFaces > 0 ? inNumberOfFaces : 0;
    potentials = numberOfFaces > 0 ? new double[numberOfFaces] : NULL;
    for ( int i = 0; i < numberOfFaces; i++ ) {
        potentials[i] = 0.0;
    }
}

int
GalerkinDirectPotentials::getNumberOfFaces() const {
    return numberOfFaces;
}

void
GalerkinDirectPotentials::set(const int faceIndex, const double potential) {
    potentials[faceIndex] = potential;
}

double
GalerkinDirectPotentials::getMaximumPotential() const {
    return maximumPotential;
}

double
GalerkinDirectPotentials::getMaximumImportance() const {
    return maximumImportance;
}

void
GalerkinDirectPotentials::setMaximums(const double inMaximumPotential, const double inMaximumImportance) {
    maximumPotential = inMaximumPotential;
    maximumImportance = inMaximumImportance;
}

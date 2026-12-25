#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"

GalerkinFaceTable::GalerkinFaceTable():
    face(NULL),
    bounds(NULL),
    diffuseReflectance(NULL),
    diffuseEmittance(NULL),
    lightSource(NULL),
    twin(NULL),
    order(NULL),
    numberOfFaces(0),
    numberOfOrderedFaces(0),
    capacity(0)
{
}

GalerkinFaceTable::~GalerkinFaceTable() {
    delete[] face;
    delete[] bounds;
    delete[] diffuseReflectance;
    delete[] diffuseEmittance;
    delete[] lightSource;
    delete[] twin;
    delete[] order;
}

/**
Grows the columns to hold at least the given number of rows, keeping the
rows there are; the new rows are empty (no face, no twin)
*/
void
GalerkinFaceTable::ensureCapacity(const int rows) {
    if ( rows <= capacity ) {
        return;
    }
    int newCapacity = capacity > 0 ? capacity : 64;
    while ( newCapacity < rows ) {
        newCapacity *= 2;
    }

    /// OWN: handed to `face`.
    PlanarFace *newFace = new PlanarFace[newCapacity];
    /// OWN: handed to `bounds`.
    AxisAlignedBoundingBox *newBounds = new AxisAlignedBoundingBox[newCapacity];
    /// OWN: handed to `diffuseReflectance`.
    ColorRgb *newRd = new ColorRgb[newCapacity];
    /// OWN: handed to `diffuseEmittance`.
    ColorRgb *newEd = new ColorRgb[newCapacity];
    /// OWN: handed to `lightSource`.
    BOOLEAN *newLightSource = new BOOLEAN[newCapacity];
    /// OWN: handed to `twin`.
    int *newTwin = new int[newCapacity];
    /// OWN: handed to `order`.
    int *newOrder = new int[newCapacity];
    for ( int i = 0; i < newCapacity; i++ ) {
        if ( i < capacity ) {
            newFace[i] = face[i];
            newBounds[i] = bounds[i];
            newRd[i] = diffuseReflectance[i];
            newEd[i] = diffuseEmittance[i];
            newLightSource[i] = lightSource[i];
            newTwin[i] = twin[i];
            newOrder[i] = order[i];
        } else {
            newBounds[i] = AxisAlignedBoundingBox::empty();
            newLightSource[i] = FALSE;
            newTwin[i] = -1;
            newOrder[i] = -1;
        }
    }

    delete[] face;
    delete[] bounds;
    delete[] diffuseReflectance;
    delete[] diffuseEmittance;
    delete[] lightSource;
    delete[] twin;
    delete[] order;
    face = newFace;
    bounds = newBounds;
    diffuseReflectance = newRd;
    diffuseEmittance = newEd;
    lightSource = newLightSource;
    twin = newTwin;
    order = newOrder;
    capacity = newCapacity;
}

void
GalerkinFaceTable::addFace(
    const int faceIndex,
    const PlanarFace &inFace,
    const ColorRgb &inRd,
    const ColorRgb &inEd,
    const BOOLEAN inLightSource,
    const int inTwin)
{
    ensureCapacity((faceIndex > numberOfOrderedFaces ? faceIndex : numberOfOrderedFaces) + 1);

    face[faceIndex] = inFace;
    // The box of the vertices, in vertex order
    AxisAlignedBoundingBox box = AxisAlignedBoundingBox::empty();
    for ( int i = 0; i < inFace.getNumberOfVertices(); i++ ) {
        box = box.expandedBy(inFace.getPosition(i));
    }
    bounds[faceIndex] = box;
    diffuseReflectance[faceIndex] = inRd;
    diffuseEmittance[faceIndex] = inEd;
    lightSource[faceIndex] = inLightSource;
    twin[faceIndex] = inTwin;
    order[numberOfOrderedFaces] = faceIndex;
    numberOfOrderedFaces++;
    if ( faceIndex + 1 > numberOfFaces ) {
        numberOfFaces = faceIndex + 1;
    }
}

void
GalerkinFaceTable::clear() {
    numberOfFaces = 0;
    numberOfOrderedFaces = 0;
    for ( int i = 0; i < capacity; i++ ) {
        face[i] = PlanarFace();
        bounds[i] = AxisAlignedBoundingBox::empty();
        diffuseReflectance[i] = ColorRgb();
        diffuseEmittance[i] = ColorRgb();
        lightSource[i] = FALSE;
        twin[i] = -1;
        order[i] = -1;
    }
}

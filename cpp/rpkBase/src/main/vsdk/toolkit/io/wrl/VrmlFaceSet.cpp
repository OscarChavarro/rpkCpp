#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/wrl/VrmlFaceSet.h"

VrmlFaceSet::VrmlFaceSet():
    points(),
    colors(),
    faceSizes()
{
}

void
VrmlFaceSet::addFace(int numberOfVertices, const Vector3Dd *facePoints, const ColorRgb *faceColors) {
    for ( int i = 0; i < numberOfVertices; i++ ) {
        points.add(facePoints[i]);
        colors.add(faceColors[i]);
    }
    faceSizes.add(numberOfVertices);
}

int
VrmlFaceSet::getNumberOfFaces() const {
    return static_cast<int>(faceSizes.size());
}

int
VrmlFaceSet::getFaceSize(int face) const {
    return faceSizes.get(face);
}

int
VrmlFaceSet::getNumberOfVertices() const {
    return static_cast<int>(points.size());
}

const Vector3Dd &
VrmlFaceSet::getPoint(int vertex) const {
    return points.get(vertex);
}

const ColorRgb &
VrmlFaceSet::getColor(int vertex) const {
    return colors.get(vertex);
}

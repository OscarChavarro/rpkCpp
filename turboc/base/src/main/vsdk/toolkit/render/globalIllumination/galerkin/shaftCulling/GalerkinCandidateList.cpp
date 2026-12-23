#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinCandidateList.h"

GalerkinCandidateList::GalerkinCandidateList():
    node(),
    firstFace(),
    numberOfFaces(),
    bounds(),
    faces()
{
}

GalerkinCandidateList::~GalerkinCandidateList() {
}

void
GalerkinCandidateList::addNode(const int inNode) {
    node.add(inNode);
    firstFace.add(((int)(faces.size())));
    numberOfFaces.add(0);
    bounds.add(AxisAlignedBoundingBox::empty());
}

void
GalerkinCandidateList::addFaceSet(const ArrayList<int> &faceList, const AxisAlignedBoundingBox &faceSetBounds) {
    node.add(-1);
    firstFace.add(((int)(faces.size())));
    numberOfFaces.add(((int)(faceList.size())));
    bounds.add(faceSetBounds);
    for ( int i = 0; i < faceList.size(); i++ ) {
        faces.add(faceList.get(i));
    }
}

void
GalerkinCandidateList::addEntryOf(const GalerkinCandidateList &other, const int entry) {
    if ( !other.isFaceSet(entry) ) {
        addNode(other.getNode(entry));
        return;
    }
    node.add(-1);
    firstFace.add(((int)(faces.size())));
    numberOfFaces.add(other.getNumberOfFaces(entry));
    bounds.add(other.getBounds(entry));
    for ( int k = 0; k < other.getNumberOfFaces(entry); k++ ) {
        faces.add(other.getFace(entry, k));
    }
}

void
GalerkinCandidateList::clear() {
    node.clear();
    firstFace.clear();
    numberOfFaces.clear();
    bounds.clear();
    faces.clear();
}

int
GalerkinCandidateList::size() const {
    return ((int)(node.size()));
}

int
GalerkinCandidateList::getNode(const int entry) const {
    return node.get(entry);
}

BOOLEAN
GalerkinCandidateList::isFaceSet(const int entry) const {
    return node.get(entry) < 0;
}

int
GalerkinCandidateList::getNumberOfFaces(const int entry) const {
    return numberOfFaces.get(entry);
}

int
GalerkinCandidateList::getFace(const int entry, const int k) const {
    return faces.get(firstFace.get(entry) + k);
}

const AxisAlignedBoundingBox &
GalerkinCandidateList::getBounds(const int entry) const {
    return bounds.get(entry);
}

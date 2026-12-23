#ifndef __GALERKIN_CANDIDATE_LIST__
#define __GALERKIN_CANDIDATE_LIST__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"

/**
The occluder candidates of a visibility test of a Galerkin solve: an ordered
list of entries, each one either a node of the GalerkinGeometryTable or a face
set made by shaft culling (the faces of a primitive node that lie in a shaft),
which holds its faces (face indices of the GalerkinFaceTable) and the bounding
box around them.

The visibility tests visit the entries in their order. A face set is visited
as a FACE_SET node: its bounding box first, then its faces.

Mutable while shaft culling fills it; then read-only.
*/
class GalerkinCandidateList {
  private:
    ArrayList<int> node; // The node of each entry, -1 for a face set
    ArrayList<int> firstFace; // Of the face set of each entry in faces
    ArrayList<int> numberOfFaces;
    ArrayList<AxisAlignedBoundingBox> bounds; // Of the face set of each entry
    ArrayList<int> faces; // The faces of every face set, contiguous per entry

    // Not copyable: declared, not defined
    GalerkinCandidateList(const GalerkinCandidateList &);
    GalerkinCandidateList &operator=(const GalerkinCandidateList &);

  public:
    GalerkinCandidateList();
    ~GalerkinCandidateList();

    /** Appends a node of the geometry table */
    void addNode(int inNode);
    /** Appends a face set: the faces of the list, with the bounding box given */
    void addFaceSet(const ArrayList<int> &faceList, const AxisAlignedBoundingBox &faceSetBounds);
    /** Appends a copy of the entry of another list */
    void addEntryOf(const GalerkinCandidateList &other, int entry);
    /** Removes every entry */
    void clear();

    int size() const;
    /** The node of the entry, -1 when the entry is a face set */
    int getNode(int entry) const;
    BOOLEAN isFaceSet(int entry) const;
    int getNumberOfFaces(int entry) const;
    /** The k-th face of the face set of the entry */
    int getFace(int entry, int k) const;
    const AxisAlignedBoundingBox &getBounds(int entry) const;
};

#endif

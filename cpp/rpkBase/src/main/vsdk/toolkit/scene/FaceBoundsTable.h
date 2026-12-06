#ifndef __FACE_BOUNDS_TABLE__
#define __FACE_BOUNDS_TABLE__

#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"

/**
Conservative bounds of every face of a scene, in one contiguous array indexed
by the dense face index (Patch::getFaceIndex()). Built once by the scene after
the face indices are assigned, from Patch::computeBounds, and read-only
afterwards: the voxel grid and shaft culling (its patch tests and the bounds of
the patch sets it creates) read it, so any number of threads can share it.
*/
class FaceBoundsTable {
  private:
    AxisAlignedBoundingBox *bounds;
    const int numberOfFaces;

    // Not copyable: declared, not defined
    FaceBoundsTable(const FaceBoundsTable &);
    FaceBoundsTable &operator=(const FaceBoundsTable &);

  public:
    FaceBoundsTable(Patch *const *faces, int inNumberOfFaces);
    ~FaceBoundsTable();

    int getNumberOfFaces() const;
    const AxisAlignedBoundingBox &get(int faceIndex) const;
};

inline int
FaceBoundsTable::getNumberOfFaces() const {
    return numberOfFaces;
}

inline const AxisAlignedBoundingBox &
FaceBoundsTable::get(const int faceIndex) const {
    return bounds[faceIndex];
}

#endif

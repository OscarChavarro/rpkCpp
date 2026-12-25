#ifndef __GALERKIN_FACE_TABLE__
#define __GALERKIN_FACE_TABLE__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"

/**
The input of a Galerkin solve: one row per face of the scene, indexed by the
dense face index the caller gives every face (0 to getNumberOfFaces() - 1).
Each row holds plain data only:

- the geometry of the face, a PlanarFace (positions, plane, area,
  parametrization), and its bounding box, the box of its vertices taken in
  vertex order
- its diffuse reflectance Rd and its diffuse emittance Ed, as the material
  gives them (Ed is an exitance: the solver divides it by pi), and whether the
  face is a light source
- the face index of its twin face (the other side of a double-sided
  surface), or -1

The rows are also kept in the order in which they were added, the order in
which the iterations visit the faces (getFaceInOrder).

The caller fills the table before the solve (addFace) and empties it after
(clear); the solver only reads it, so any number of threads can share it.
*/
class GalerkinFaceTable {
  private:
    /// OWN: deleted in `GalerkinFaceTable::ensureCapacity`,
    /// `GalerkinFaceTable::~GalerkinFaceTable`.
    PlanarFace *face;
    /// OWN: deleted in `GalerkinFaceTable::ensureCapacity`,
    /// `GalerkinFaceTable::~GalerkinFaceTable`.
    AxisAlignedBoundingBox *bounds;
    /// OWN: deleted in `GalerkinFaceTable::ensureCapacity`,
    /// `GalerkinFaceTable::~GalerkinFaceTable`.
    ColorRgb *diffuseReflectance;
    /// OWN: deleted in `GalerkinFaceTable::ensureCapacity`,
    /// `GalerkinFaceTable::~GalerkinFaceTable`.
    ColorRgb *diffuseEmittance;
    /// OWN: deleted in `GalerkinFaceTable::ensureCapacity`,
    /// `GalerkinFaceTable::~GalerkinFaceTable`.
    BOOLEAN *lightSource;
    /// OWN: deleted in `GalerkinFaceTable::ensureCapacity`,
    /// `GalerkinFaceTable::~GalerkinFaceTable`.
    int *twin;
    /// OWN: deleted in `GalerkinFaceTable::ensureCapacity`,
    /// `GalerkinFaceTable::~GalerkinFaceTable`.
    int *order;
    int numberOfFaces; // Rows: the largest face index added plus one
    int numberOfOrderedFaces; // Faces added
    int capacity;

    void ensureCapacity(int rows);

    // Not copyable: declared, not defined
    GalerkinFaceTable(const GalerkinFaceTable &);
    GalerkinFaceTable &operator=(const GalerkinFaceTable &);

  public:
    GalerkinFaceTable();
    ~GalerkinFaceTable();

    /** Adds the row of a face; the order of the calls is the order of getFaceInOrder */
    void addFace(
        int faceIndex,
        const PlanarFace &inFace,
        const ColorRgb &inRd,
        const ColorRgb &inEd,
        BOOLEAN inLightSource,
        int inTwin);

    /** Removes every row */
    void clear();

    int getNumberOfFaces() const;
    int getNumberOfOrderedFaces() const;
    /** The face index of the k-th face added */
    int getFaceInOrder(int k) const;
    const PlanarFace &getFace(int faceIndex) const;
    const AxisAlignedBoundingBox &getBounds(int faceIndex) const;
    const ColorRgb &getRd(int faceIndex) const;
    const ColorRgb &getEd(int faceIndex) const;
    BOOLEAN isLightSource(int faceIndex) const;
    /** The face index of the twin face, or -1 */
    int getTwin(int faceIndex) const;
};

inline int
GalerkinFaceTable::getNumberOfFaces() const {
    return numberOfFaces;
}

inline int
GalerkinFaceTable::getNumberOfOrderedFaces() const {
    return numberOfOrderedFaces;
}

inline int
GalerkinFaceTable::getFaceInOrder(const int k) const {
    return order[k];
}

inline const PlanarFace &
GalerkinFaceTable::getFace(const int faceIndex) const {
    return face[faceIndex];
}

inline const AxisAlignedBoundingBox &
GalerkinFaceTable::getBounds(const int faceIndex) const {
    return bounds[faceIndex];
}

inline const ColorRgb &
GalerkinFaceTable::getRd(const int faceIndex) const {
    return diffuseReflectance[faceIndex];
}

inline const ColorRgb &
GalerkinFaceTable::getEd(const int faceIndex) const {
    return diffuseEmittance[faceIndex];
}

inline BOOLEAN
GalerkinFaceTable::isLightSource(const int faceIndex) const {
    return lightSource[faceIndex];
}

inline int
GalerkinFaceTable::getTwin(const int faceIndex) const {
    return twin[faceIndex];
}

#endif

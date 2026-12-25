#ifndef __PLANAR_FACE_TABLE__
#define __PLANAR_FACE_TABLE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFaceParametrization.h"

/**
Whether a face that is hit by a ray counts.

C++ port note: a template argument of `rangeHit` in the cpp port. Legacy
compilers have no member templates, so the filters extend this class, that is
only asked for the faces that are hit.
*/
class PlanarFaceFilter {
  public:
    virtual ~PlanarFaceFilter();
    virtual BOOLEAN accepts(int face) const = 0;
};

/**
What the ray test of a `PlanarFace` reads, for many faces, in one contiguous
table of numbers: the plane and the vertices projected along the dominant
axis. `rangeHit` gives the answers of `PlanarFace::rayHit`, bit for bit, for
consecutive faces and without visiting the face objects.

Filled with `addFace`, closed with `close`, and then only read, by any number of threads. It has no
pointers, so it can be copied as it is to a buffer of a compute shader.
*/
class PlanarFaceTable {
  public:
    // Values per face: normal, plane constant and four projected vertices
    enum { STRIDE = 12 };

  private:
    enum { PLANE_VALUES = 4 };

    // Kinds of face, the tag of the switch of `rangeHit`
    enum {
        TRIANGLE_YZ = 0,
        TRIANGLE_XZ = 1,
        TRIANGLE_XY = 2,
        QUADRILATERAL_YZ = 3,
        QUADRILATERAL_XZ = 4,
        QUADRILATERAL_XY = 5
    };

    ArrayList<double> values;
    ArrayList<int> kinds;
    ArrayList<int> runEnds; // Of the run of faces of the same kind that contains each face

    /// BORROW: `valueRef`, `hitRef`: valid during the call; never deleted here.
    static BOOLEAN faceHit(int kind, const double *valueRef, const Vector3Dd &origin, const Vector3Dd &direction, BOOLEAN acceptFront,
        BOOLEAN acceptBack, double minimumDistance, double maximumDistance, PlanarFace::RayHit *hitRef);
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    int runHit(int kind, int first, int end, const Vector3Dd &origin, const Vector3Dd &direction, BOOLEAN acceptFront,
        BOOLEAN acceptBack, double minimumDistance, double &inOutBestDistance, BOOLEAN anyHit, const PlanarFaceFilter &filter,
        PlanarFace::RayHit *hitRef) const;

  public:
    PlanarFaceTable();

    /** @return the index of the face in the table */
    int addFace(const PlanarFace &face);
    /** Call it after the last face: finds the runs */
    void close();
    int getNumberOfFaces() const { return (int)kinds.size(); }

    /**
    Tests the faces [first, first + count) in this order: two levels of
    dispatch, one per run of faces of the same kind and then a loop. (C++ port
    note: the kind is a template argument of that loop in the cpp port.) The interval shrinks with every hit, so of
    several at the same distance the last one is taken.
    @param filter whether a face that is hit counts
    @param anyHit ends at the first hit
    @return the face of the accepted hit, or -1; `hitRef` is only written with one
    */
    /// BORROW: `hitRef`: output record of the caller, may be null; only written during the call.
    int rangeHit(int first, int count, const Vector3Dd &origin, const Vector3Dd &direction, BOOLEAN acceptFront,
        BOOLEAN acceptBack, double minimumDistance, double &inOutBestDistance, BOOLEAN anyHit, const PlanarFaceFilter &filter,
        PlanarFace::RayHit *hitRef) const;
};

#endif

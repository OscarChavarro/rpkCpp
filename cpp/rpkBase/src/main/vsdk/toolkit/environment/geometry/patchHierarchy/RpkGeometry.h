#ifndef __RPK_GEOMETRY__
#define __RPK_GEOMETRY__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkRayHit.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkElement.h"
#include "vsdk/toolkit/environment/geometry/elements/ExcludableGeometry.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/GeometryClassId.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"

/**
Currently, there are three types of geometries:
- Compound: an aggregate geometry which is basically a list of other
  geometries, useful for representing the scene in a hierarchical manner
- MeshSurface: a primitive geometry which is a list of patches representing
  an object with given Material properties
- PatchSet: a primitive geometry consisting of a list of patches

Each of these primitives has certain specific data. The geometry class
contains data that is independent of geometry type.
*/

class RpkGeometry : public ExcludableGeometry {
  private:
    // Interval [firstFaceIndex, lastFaceIndex] of Patch::getFaceIndex()
    // values of the patches below this geometry. Scene::buildFaceTable()
    // numbers the faces depth-first over the cluster hierarchy, so every
    // geometry of that hierarchy covers a contiguous interval. Empty
    // (first > last) until the face table is built.
    int firstFaceIndex;
    int lastFaceIndex;

    static java::ArrayList<RpkGeometry *> *
    cloneGeometryList(const java::ArrayList<RpkGeometry *> *input);

    // Geometries alive, counted as the C++ port of RenderPark always did:
    // incremented when a geometry is built and again when it is cloned,
    // decremented when it is destroyed. A clone takes it as its id
    static int numberOfGeometries;

  protected:
    static AxisAlignedBoundingBox *
    patchListBounds(const java::ArrayList<Patch *> *patchList, AxisAlignedBoundingBox *boundingBox);

  public:
 // Will become protected
    static int nextGeometryId;

    /**
    Accounts for a geometry destroyed in place instead of through destroy
    (the pool-managed patch sets of shaft culling)
    */
    static void forgetDestroyedGeometry();

    explicit RpkGeometry(GeometryClassId inClassName);

    bool
    discretizationIntersectPreTest(
        const Ray *ray,
        double minimumDistance,
        const double *maximumDistance,
        const RayExclusionSet &exclusions,
        double epsilon
    ) const;

  //public:
    int id; // Unique ID number
    AxisAlignedBoundingBox boundingBox;
    RpkElement *radianceData; // Data specific to the radiance algorithm being used
    int itemCount;
    char bounded; // A flag indicating if the geometry has a bounding box, non-zero if bounded geometry
    char shaftCullGeometry; // Generated during shaft culling
    bool isDuplicate;

    GeometryClassId className;

    RpkGeometry();
    virtual ~RpkGeometry();

    bool isCompound() const;
    int getFirstFaceIndex() const;
    int getLastFaceIndex() const;
    void setFaceIndexRange(int first, int last);

    virtual RpkRayHit *
    discretizationIntersect(
        Ray *ray,
        double minimumDistance,
        double *maximumDistance,
        int hitFlags,
        RpkRayHit *hitStore,
        const RayExclusionSet &exclusions,
        double epsilon) const;

    static RpkRayHit *
    patchListIntersect(
        const java::ArrayList<Patch *> *patchList,
        const Ray *ray,
        double minimumDistance,
        double *maximumDistance,
        int hitFlags,
        RpkRayHit *hitStore,
        const RayExclusionSet &exclusions);

    AxisAlignedBoundingBox getBoundingBox() const;
    RpkGeometry *clone(double epsilon) const;

    static void destroy(RpkGeometry *geometry);
    static java::ArrayList<RpkGeometry *> *primitiveListCopy(const RpkGeometry *geometry);
    static java::ArrayList<Patch *> *patchListReference(const RpkGeometry *geometry);
    static void listBounds(const java::ArrayList<RpkGeometry *> *geometryList, AxisAlignedBoundingBox *boundingBox);

    static RpkRayHit *
    listDiscretizationIntersect(
        const java::ArrayList<RpkGeometry *> *geometryList,
        Ray *ray,
        double minimumDistance,
        double *maximumDistance,
        int hitFlags,
        RpkRayHit *hitStore,
        const RayExclusionSet &exclusions,
        double epsilon);
};

#endif

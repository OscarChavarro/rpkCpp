#ifndef __DISCONTINUITY_OCCLUDER_INDEX__
#define __DISCONTINUITY_OCCLUDER_INDEX__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"

/**
A bounding box tree over the patches of the scene, for the discontinuity
location: the patches whose box meets a query box (the box of a source
polygon and a receiver, or of a receiver), in ascending patch order, so
that the location sees its candidates in the same order as a scan of every
patch. Replaces the scan of every patch for every (receiver, source) pair,
O(patches) per pair, by O(log patches + candidates)
(doc/discontinuityMeshing.md, decision 15). Built once before the location,
read-only afterwards: the workers share it.
*/
class OccluderIndex {
  private:
    // Patches per leaf
    static constexpr int LEAF_SIZE = 8;

    // Per patch: its box (6 doubles: minimum x y z, maximum x y z)
    java::ArrayList<double> patchBoxes;
    // Per node: its box (6 doubles)
    java::ArrayList<double> nodeBoxes;
    // Per node: first item, item count (leaves), left and right child (-1 in a leaf)
    java::ArrayList<int> nodeLinks;
    // Patch positions, grouped by leaf
    java::ArrayList<int> items;

    // Not copyable: declared, not defined
    OccluderIndex(const OccluderIndex &);
    OccluderIndex &operator=(const OccluderIndex &);

    int buildNode(int first, int count);
    static bool overlaps(const double *box, const Vector3Dd &minimum, const Vector3Dd &maximum, double margin);
    static void sortAscending(java::ArrayList<int> *values, java::ArrayList<int> *buffer);

  public:
    explicit OccluderIndex(const java::ArrayList<PatchMesh *> *meshes);

    /**
    The positions in the patch list of the patches whose box meets the query
    box enlarged by margin, ascending
    @param buffer scratch space of the caller
    */
    void query(
        const Vector3Dd &minimum,
        const Vector3Dd &maximum,
        double margin,
        java::ArrayList<int> *result,
        java::ArrayList<int> *buffer) const;
};

#endif

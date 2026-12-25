#ifndef __DISCONT_OCCLUDER_INDEX__
#define __DISCONT_OCCLUDER_INDEX__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"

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
    static const int LEAF_SIZE = 8;

    // Per patch: its box (6 doubles: minimum x y z, maximum x y z)
    ArrayList<double> patchBoxes;
    // Per node: its box (6 doubles)
    ArrayList<double> nodeBoxes;
    // Per node: first item, item count (leaves), left and right child (-1 in a leaf)
    ArrayList<int> nodeLinks;
    // Patch positions, grouped by leaf
    ArrayList<int> items;

    // Not copyable: declared, not defined
    OccluderIndex(const OccluderIndex &);
    OccluderIndex &operator=(const OccluderIndex &);

    int buildNode(int first, int count);
    /// BORROW: `boxRef`: valid during the call; never deleted here.
    static BOOLEAN overlaps(const double *boxRef, const Vector3Dd &minimum, const Vector3Dd &maximum, double margin);
    /// BORROW: `valuesRef`, `bufferRef`: valid during the call; never deleted here.
    static void sortAscending(ArrayList<int> *valuesRef, ArrayList<int> *bufferRef);

  public:
    /// BORROW: `meshesRef`: valid during the call; never deleted here.
    explicit OccluderIndex(const ArrayList<PatchMesh *> *meshesRef);

    /**
    The positions in the patch list of the patches whose box meets the query
    box enlarged by margin, ascending
    @param bufferRef scratch space of the caller
    */
    /// BORROW: `resultRef`, `bufferRef`: valid during the call; never deleted here.
    void query(
        const Vector3Dd &minimum,
        const Vector3Dd &maximum,
        double margin,
        ArrayList<int> *resultRef,
        ArrayList<int> *bufferRef) const;
};

#endif

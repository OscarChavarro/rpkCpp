#ifndef __PATCH_CLUSTER_OCTREE_NODE__
#define __PATCH_CLUSTER_OCTREE_NODE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/RpkGeometry.h"

class PatchClusterOctreeNode {
  private:
    static constexpr int XYZ_EQUAL_MASK = 0x08;
    // No clusters are created with less than this number of patches.
    static constexpr int MINIMUM_NUMBER_OF_PATCHES_PER_CLUSTER = 3;

    java::ArrayList<Patch *> *patches;
    PatchClusterOctreeNode *children[8]{}; // Clusters form an octree
    AxisAlignedBoundingBox boundingBox = AxisAlignedBoundingBox::empty(); // Bounding box for the cluster
    Vector3Dd boundingBoxCentroid; // Mid-point of the bounding box
    static java::ArrayList<RpkGeometry *> *clusterNodeGeometriesToDelete;
    static void addToDeletionCache(RpkGeometry *geometry);

    PatchClusterOctreeNode();
    bool movePatchToSubOctantCluster(int patchIndexOnParent, double epsilon) const;
    void clusterAddPatch(Patch *patch);
    int octantIndex(const Vector3Dd &p) const;

  public:
    explicit PatchClusterOctreeNode(const java::ArrayList<Patch *> *inPatches);
    virtual ~PatchClusterOctreeNode();

    void splitCluster(double epsilon);
    RpkGeometry *convertClusterToGeometry(double epsilon) const;
    static void deleteCachedGeometries();
    void print(int level) const;
};

inline int
PatchClusterOctreeNode::octantIndex(const Vector3Dd &p) const {
    Vector3Dd c = boundingBox.centroid();
    int index = 0;

    if (p.x() > c.x()) {
        index |= 1;
    }

    if (p.y() > c.y()) {
        index |= 2;
    }

    if (p.z() > c.z()) {
        index |= 4;
    }

    return index;
}

#endif

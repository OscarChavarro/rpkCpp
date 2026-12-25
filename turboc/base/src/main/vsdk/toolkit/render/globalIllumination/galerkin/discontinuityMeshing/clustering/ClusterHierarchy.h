#ifndef __DISCONT_CLUSTER_HIERARCHY__
#define __DISCONT_CLUSTER_HIERARCHY__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

class ClusterNode;
class PatchMesh;
class GalerkinGeometryTable;

/**
Cluster tree follows the scene hierarchy (the aggregate nodes of a
GalerkinGeometryTable, from a root node); the faces of the other nodes use
median splits.
*/
class ClusterHierarchy {
  private:
    /// OWN: deleted in `ClusterHierarchy::~ClusterHierarchy`.
    ClusterNode *root;
    int numberOfClusters;
    /// ARENA: nodes of the tree of `root`; deleted with it; null for a face without mesh.
    ArrayList<ClusterNode *> patchNodes;
    ClusterHierarchy(const ClusterHierarchy &);
    ClusterHierarchy &operator=(const ClusterHierarchy &);
    /// BORROW: `geometriesRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static ClusterNode *buildGeometry(const GalerkinGeometryTable *geometriesRef, int node, const ArrayList<PatchMesh *> &faces);
    /// OWN (return): new subtree, or null; the caller owns it.
    static ClusterNode *buildFaces(int first, int last, const ArrayList<PatchMesh *> &faces);
    /// ARENA: `nodeRef`: node of the tree of `root`; deleted with it.
    void assignIds(ClusterNode *nodeRef);
  public:
    /**
    @param geometriesRef the geometry table of the solve, or nullptr for no clusters
    @param rootNode the node of the table the tree starts at, -1 for no clusters
    @param faces the patch mesh of each face index (nullptr for none)
    */
    /// BORROW: `geometriesRef`: valid during the call; never deleted here.
    ClusterHierarchy(const GalerkinGeometryTable *geometriesRef, int rootNode, const ArrayList<PatchMesh *> &faces);
    ~ClusterHierarchy();
    /// ARENA (return): node of the `ClusterHierarchy` of the solver; deleted with the hierarchy.
    ClusterNode *getRoot() const;
    int getNumberOfClusters() const;
    void updateRadiance();
    /** See ClusterNode::markDiscontinuities; call once after the discontinuity location */
    void markDiscontinuities();
    void pushReceived();
    ColorRgb getReceivedForFace(int faceIndex) const;
};

#endif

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
    ClusterNode *root;
    int numberOfClusters;
    ArrayList<ClusterNode *> patchNodes;
    ClusterHierarchy(const ClusterHierarchy &);
    ClusterHierarchy &operator=(const ClusterHierarchy &);
    static ClusterNode *buildGeometry(const GalerkinGeometryTable *geometries, int node, const ArrayList<PatchMesh *> &faces);
    static ClusterNode *buildFaces(int first, int last, const ArrayList<PatchMesh *> &faces);
    void assignIds(ClusterNode *node);
  public:
    /**
    @param geometries the geometry table of the solve, or nullptr for no clusters
    @param rootNode the node of the table the tree starts at, -1 for no clusters
    @param faces the patch mesh of each face index (nullptr for none)
    */
    ClusterHierarchy(const GalerkinGeometryTable *geometries, int rootNode, const ArrayList<PatchMesh *> &faces);
    ~ClusterHierarchy();
    ClusterNode *getRoot() const;
    int getNumberOfClusters() const;
    void updateRadiance();
    /** See ClusterNode::markDiscontinuities; call once after the discontinuity location */
    void markDiscontinuities();
    void pushReceived();
    ColorRgb getReceivedForFace(int faceIndex) const;
};

#endif

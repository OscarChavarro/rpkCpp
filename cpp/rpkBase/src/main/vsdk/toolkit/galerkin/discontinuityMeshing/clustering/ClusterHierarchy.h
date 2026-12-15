#ifndef __DISCONTINUITY_CLUSTER_HIERARCHY__
#define __DISCONTINUITY_CLUSTER_HIERARCHY__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

class ClusterNode;
class PatchMesh;
class RpkGeometry;

/** Cluster tree follows the scene hierarchy; primitive faces use median splits. */
class ClusterHierarchy {
  private:
    ClusterNode *root;
    int numberOfClusters;
    java::ArrayList<ClusterNode *> patchNodes;
    ClusterHierarchy(const ClusterHierarchy &);
    ClusterHierarchy &operator=(const ClusterHierarchy &);
    static ClusterNode *buildGeometry(const RpkGeometry *geometry, const java::ArrayList<PatchMesh *> &faces);
    static ClusterNode *buildFaces(int first, int last, const java::ArrayList<PatchMesh *> &faces);
    void assignIds(ClusterNode *node);
  public:
    ClusterHierarchy(const RpkGeometry *geometry, const java::ArrayList<PatchMesh *> &faces);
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

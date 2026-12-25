#ifndef __DISCONT_CLUSTER_ENDPOINT__
#define __DISCONT_CLUSTER_ENDPOINT__

class ClusterNode;
class TriangleElement;

/** A borrowed cluster or triangle endpoint in a directed transport pair. */
class ClusterEndpoint {
  private:
    /// ARENA: node of the `ClusterHierarchy` of the solver; deleted with the hierarchy.
    ClusterNode *clusterRef;
    /// ARENA: element of the tree of its `PatchMesh`; deleted with the patch mesh.
    TriangleElement *triangleRef;
  public:
    ClusterEndpoint();
    /// ARENA: `valueRef`: node of the `ClusterHierarchy` of the solver; deleted with the hierarchy.
    explicit ClusterEndpoint(ClusterNode *valueRef);
    /// ARENA: `valueRef`: node of the `ClusterHierarchy` of the solver; deleted with the hierarchy.
    explicit ClusterEndpoint(TriangleElement *valueRef);
    /// ARENA (return): node of the `ClusterHierarchy` of the solver; deleted with the hierarchy.
    ClusterNode *getCluster() const;
    /// ARENA (return): element of the tree of its `PatchMesh`; deleted with the patch mesh.
    TriangleElement *getTriangle() const;
    int getFirstFace() const;
    int getLastFace() const;
    int getNumberOfChildren() const;
    ClusterEndpoint getChild(int index) const;
};

#endif

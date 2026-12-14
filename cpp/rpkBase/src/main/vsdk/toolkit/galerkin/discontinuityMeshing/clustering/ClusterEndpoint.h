#ifndef __DISCONTINUITY_CLUSTER_ENDPOINT__
#define __DISCONTINUITY_CLUSTER_ENDPOINT__

class ClusterNode;
class TriangleElement;

/** A borrowed cluster or triangle endpoint in a directed transport pair. */
class ClusterEndpoint {
  private:
    ClusterNode *cluster;
    TriangleElement *triangle;
  public:
    ClusterEndpoint();
    explicit ClusterEndpoint(ClusterNode *value);
    explicit ClusterEndpoint(TriangleElement *value);
    ClusterNode *getCluster() const;
    TriangleElement *getTriangle() const;
    int getFirstFace() const;
    int getLastFace() const;
    int getNumberOfChildren() const;
    ClusterEndpoint getChild(int index) const;
};

#endif

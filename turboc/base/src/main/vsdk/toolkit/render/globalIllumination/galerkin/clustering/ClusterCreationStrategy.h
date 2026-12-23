#ifndef __CLUSTER_CREATION_STRATEGY__
#define __CLUSTER_CREATION_STRATEGY__

#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"

/**
Creates the cluster elements of a solve, one per node of the cluster
hierarchy of the GalerkinGeometryTable of the state, and binds each one to
its node in the state. The irregular sub-element lists of the clusters are
owned by the clusters: destroyClusterHierarchy deletes them with the clusters.
*/
class ClusterCreationStrategy {
  private:
    static void
    faceAddClusterChild(int face, GalerkinElement *galerkinElement);
    static void
    clusterInit(GalerkinElement *galerkinElement, const GalerkinState *galerkinState);
    static void
    nodeAddClusterChild(int node, GalerkinElement *galerkinElement, GalerkinState *galerkinState);
    static ArrayList<GalerkinElement *> *
    irregularSubElementsOf(GalerkinElement *galerkinElement);

  public:
    /** Creates the cluster hierarchy of the node (-1 for none) and returns its top cluster */
    static GalerkinElement *createClusterHierarchy(int node, GalerkinState *galerkinState);
    /** Deletes a cluster hierarchy, its clusters and their sub-element lists, not its surface elements */
    static void destroyClusterHierarchy(GalerkinElement *clusterElement);
};

#endif

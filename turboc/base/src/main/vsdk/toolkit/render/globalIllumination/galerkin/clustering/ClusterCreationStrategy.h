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
    /// ARENA: `galerkinElementRef`: element of the `GalerkinElementTable` of the state; deleted
    /// with its tree by the solver.
    static void
    faceAddClusterChild(int face, GalerkinElement *galerkinElementRef);
    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    clusterInit(GalerkinElement *galerkinElementRef, const GalerkinState *galerkinStateRef);
    /// ARENA: `galerkinElementRef`: element of the `GalerkinElementTable` of the state; deleted
    /// with its tree by the solver.
    /// BORROW: `galerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner); never
    /// deleted here.
    static void
    nodeAddClusterChild(int node, GalerkinElement *galerkinElementRef, GalerkinState *galerkinStateRef);
    /// BORROW: `galerkinElementRef`: valid during the call; never deleted here.
    /// BORROW (return): result of `GalerkinElement::getIrregularSubElements`; never deleted by the
    /// caller.
    static ArrayList<GalerkinElement *> *
    irregularSubElementsOf(GalerkinElement *galerkinElementRef);

  public:
    /** Creates the cluster hierarchy of the node (-1 for none) and returns its top cluster */
    /// BORROW: `galerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner); never
    /// deleted here.
    /// ARENA (return): root of the new cluster tree, or null; deleted by
    /// `ClusterCreationStrategy::destroyClusterHierarchy`.
    static GalerkinElement *createClusterHierarchy(int node, GalerkinState *galerkinStateRef);
    /** Deletes a cluster hierarchy, its clusters and their sub-element lists, not its surface elements */
    /// OWN: `clusterElement`: the cluster and its sub-clusters are deleted by the callee; its
    /// surface elements are not.
    static void destroyClusterHierarchy(GalerkinElement *clusterElement);
};

#endif

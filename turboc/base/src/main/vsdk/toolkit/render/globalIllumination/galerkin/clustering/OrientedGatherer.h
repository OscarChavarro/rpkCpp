#ifndef __ORIENTED_GATHERER__
#define __ORIENTED_GATHERER__

#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterLeafOperation.h"
class OrientedGatherer : public ClusterLeafOperation {
  private:
    /// ARENA: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction::release`.
    Interaction *linkRef;
    /// BORROW: array of the caller; valid during the cluster traversal; never deleted here.
    ColorRgb *sourceRadianceRef;

  public:
    /// ARENA: `inLinkRef`: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction::release`.
    /// BORROW: `inSourceRadianceRef`: kept in attribute `sourceRadianceRef` (see its owner); never
    /// deleted here.
    OrientedGatherer(Interaction *inLinkRef, ColorRgb *inSourceRadianceRef);
    ~OrientedGatherer();

    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call; never deleted here.
    void apply(GalerkinElement *galerkinElementRef, const GalerkinState *galerkinStateRef, double epsilon);
};

#endif

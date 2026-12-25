#ifndef __CLUSTER_TRAVERSAL_STRATEGY__
#define __CLUSTER_TRAVERSAL_STRATEGY__

#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterLeafOperation.h"

class ElementSamples;
class ScratchVisibilityWorkspace;

/**
The scratch workspace, used by the Z-visibility clustering strategy only (it
may be NULL for the others), is the solver's
*/
class ClusterTraversalStrategy {
  public:
    /// BORROW: `receiverElementRef`: valid during the call; never deleted here.
    static double srfcPrjctAreaTSmplPnt(const GalerkinElement *receiverElementRef, double epsilon);
    /// BORROW: `rcvRef`, `linkRef`, `sourceRadianceRef`: valid during the call; never deleted here.
    static void
    isotropicGatherRadiance(GalerkinElement *rcvRef, double areaFactor, const Interaction *linkRef, const ColorRgb *sourceRadianceRef);

    /// BORROW: `leafOperationRef`, `parentElementRef`, `galerkinStateRef`: valid during the call;
    /// never deleted here.
    static void
    traverseAllLeafElements(
        ClusterLeafOperation *leafOperationRef,
        GalerkinElement *parentElementRef,
        GalerkinState *galerkinStateRef,
        double epsilon);

    /// BORROW: `linkRef`, `scratchRef`, `galerkinStateRef`: valid during the call; never deleted
    /// here.
    static ColorRgb sourceClusterRadiance(Interaction *linkRef, ScratchVisibilityWorkspace *scratchRef, GalerkinState *galerkinStateRef, double epsilon);
    /// BORROW: `linkRef`, `scratchRef`, `galerkinStateRef`: valid during the call; never deleted
    /// here.
    static double receiverArea(Interaction *linkRef, ScratchVisibilityWorkspace *scratchRef, GalerkinState *galerkinStateRef, double epsilon);
    /// ARENA: `linkRef`: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction::release`.
    /// BORROW: `srcRadRef`: kept in attribute `sourceRadianceRef` (see its owner); never deleted
    /// here.
    /// BORROW: `scratchRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void gatherRadiance(Interaction *linkRef, ColorRgb *srcRadRef, ScratchVisibilityWorkspace *scratchRef, GalerkinState *galerkinStateRef, double epsilon);
    /// BORROW: `linkRef`, `scratchRef`, `galerkinStateRef`, `pixelAreaRef`: valid during the call;
    /// never deleted here.
    static BOOLEAN receiverSamples(Interaction *linkRef, ScratchVisibilityWorkspace *scratchRef, GalerkinState *galerkinStateRef, double *pixelAreaRef, double epsilon);
    /// BORROW: `linkRef`, `srcRadRef`, `visibleElementsRef`: valid during the call; never deleted
    /// here.
    static void gatherRadianceFromSamples(
        Interaction *linkRef,
        ColorRgb *srcRadRef,
        double pixelArea,
        const ElementSamples *visibleElementsRef,
        long int numberOfVisibleElements);
    /// BORROW: `clusterRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static ColorRgb maxRadiance(GalerkinElement *clusterRef, GalerkinState *galerkinStateRef, double epsilon);
    /// ARENA: `sourceElementRef`: element of the `GalerkinElementTable` of the state; deleted with
    /// its tree by the solver.
    /// BORROW: `scratchRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static ColorRgb clusterRadianceToSamplePoint(GalerkinElement *sourceElementRef, Vector3Dd samplePoint, ScratchVisibilityWorkspace *scratchRef, GalerkinState *galerkinStateRef, double epsilon);
};

#endif

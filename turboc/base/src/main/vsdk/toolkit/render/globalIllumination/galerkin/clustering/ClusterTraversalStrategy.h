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
    static double srfcPrjctAreaTSmplPnt(const GalerkinElement *receiverElement, double epsilon);
    static void
    isotropicGatherRadiance(GalerkinElement *rcv, double areaFactor, const Interaction *link, const ColorRgb *sourceRadiance);

    static void
    traverseAllLeafElements(
        ClusterLeafOperation *leafOperation,
        GalerkinElement *parentElement,
        GalerkinState *galerkinState,
        double epsilon);

    static ColorRgb sourceClusterRadiance(Interaction *link, ScratchVisibilityWorkspace *scratch, GalerkinState *galerkinState, double epsilon);
    static double receiverArea(Interaction *link, ScratchVisibilityWorkspace *scratch, GalerkinState *galerkinState, double epsilon);
    static void gatherRadiance(Interaction *link, ColorRgb *srcRad, ScratchVisibilityWorkspace *scratch, GalerkinState *galerkinState, double epsilon);
    static BOOLEAN receiverSamples(Interaction *link, ScratchVisibilityWorkspace *scratch, GalerkinState *galerkinState, double *pixelArea, double epsilon);
    static void gatherRadianceFromSamples(
        Interaction *link,
        ColorRgb *srcRad,
        double pixelArea,
        const ElementSamples *visibleElements,
        long int numberOfVisibleElements);
    static ColorRgb maxRadiance(GalerkinElement *cluster, GalerkinState *galerkinState, double epsilon);
    static ColorRgb clusterRadianceToSamplePoint(GalerkinElement *sourceElement, Vector3Dd samplePoint, ScratchVisibilityWorkspace *scratch, GalerkinState *galerkinState, double epsilon);
};

#endif

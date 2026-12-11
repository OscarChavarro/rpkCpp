#ifndef __CLUSTER_TRAVERSAL_STRATEGY__
#define __CLUSTER_TRAVERSAL_STRATEGY__

#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinState.h"
#include "vsdk/toolkit/galerkin/clustering/ClusterLeafOperation.h"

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
    isotropicGatherRadiance(GalerkinElement *rcv, double areaFactor, const Interaction *link, const ColorRgbMutable *sourceRadiance);

    static void
    traverseAllLeafElements(
        ClusterLeafOperation *leafOperation,
        GalerkinElement *parentElement,
        GalerkinState *galerkinState,
        double epsilon);

    static ColorRgbMutable sourceClusterRadiance(Interaction *link, ScratchVisibilityWorkspace *scratch, GalerkinState *galerkinState, double epsilon);
    static double receiverArea(Interaction *link, ScratchVisibilityWorkspace *scratch, GalerkinState *galerkinState, double epsilon);
    static void gatherRadiance(Interaction *link, ColorRgbMutable *srcRad, ScratchVisibilityWorkspace *scratch, GalerkinState *galerkinState, double epsilon);
    static bool receiverSamples(Interaction *link, ScratchVisibilityWorkspace *scratch, GalerkinState *galerkinState, double *pixelArea, double epsilon);
    static void gatherRadianceFromSamples(
        Interaction *link,
        ColorRgbMutable *srcRad,
        double pixelArea,
        const ElementSamples *visibleElements,
        long int numberOfVisibleElements);
    static ColorRgbMutable maxRadiance(GalerkinElement *cluster, GalerkinState *galerkinState, double epsilon);
    static ColorRgbMutable clusterRadianceToSamplePoint(GalerkinElement *sourceElement, Vector3Dd samplePoint, ScratchVisibilityWorkspace *scratch, GalerkinState *galerkinState, double epsilon);
};

#endif

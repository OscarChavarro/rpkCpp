/**
Cluster-specific operations

Reference:

[SILL1995a] Sillion & Drettakis, "Featured-based Control of Visibility Error: A Multi-resolution
Clustering Algorithm for Global Illumination", SIGGRAPH '95 p145
*/

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ClusterTraversalStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ScratchVisibilityStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/ElementSamples.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/ScratchVisibilityWorkspace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/MaximumRadianceAccumulator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/OrientedGatherer.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/PowerAccumulator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/clustering/ProjectedAreaAccumulator.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

/**
Executes func for every surface element in the cluster
*/
void
ClusterTraversalStrategy::traverseAllLeafElements(
    ClusterLeafOperation *leafOperation,
    GalerkinElement *parentElement,
    GalerkinState *galerkinState,
    double epsilon)
{
    if ( !parentElement->isCluster() && leafOperation != NULL ) {
        leafOperation->apply(parentElement, galerkinState, epsilon);
    } else {
        for ( int i = 0;
            parentElement->getIrregularSubElements() != NULL && i < parentElement->getIrregularSubElements()->size();
            i++ ) {
            GalerkinElement *childCluster = ((GalerkinElement *)(parentElement->getIrregularSubElements()->get(i)));
            ClusterTraversalStrategy::traverseAllLeafElements(
                leafOperation, childCluster, galerkinState, epsilon);
        }
    }
}

/**
Returns the radiance or un-shot radiance (depending on the
iteration method) emitted by the source element, a cluster,
towards the samplePoint point
*/
ColorRgb
ClusterTraversalStrategy::clusterRadianceToSamplePoint(
    GalerkinElement *sourceElement,
    Vector3Dd samplePoint,
    ScratchVisibilityWorkspace *scratch,
    GalerkinState *galerkinState,
    double epsilon)
{
    switch ( galerkinState->clusteringStrategy ) {
        case ISOTROPIC:
            return sourceElement->getRadiance()[0];

        case ORIENTED: {
            // Accumulate the power emitted by the patches in the source cluster
            // towards the samplePoint point
            PowerAccumulator leafOperation(ColorRgb(0.0, 0.0, 0.0), samplePoint);
            ClusterTraversalStrategy::traverseAllLeafElements(
                &leafOperation,
                sourceElement,
                galerkinState,
                epsilon);
            const ColorRgb sourceRadiance = leafOperation.getAccumulatedRadiance();

            // Divide by the source area used for computing the form factor:
            // sourceElement->area / 4.0 (average projected area)
            return sourceRadiance.multiply(4.0 / sourceElement->getArea());
        }

        case Z_VISIBILITY:
            if ( !sourceElement->isCluster() || sourceElement->getClusterBounds().containsPointWithTolerance(samplePoint, 0.0) ) {
                return sourceElement->getRadiance()[0];
            } else {
                double areaFactor;

                // Render pointers to the elements in the source cluster into the scratch frame
                // buffer, seen from the samplePoint point
                const AxisAlignedBoundingBox boundingBox =
                    ScratchVisibilityStrategy::scratchRenderElements(sourceElement, samplePoint, scratch, galerkinState, epsilon);

                // Compute average radiance on the virtual screen
                const ColorRgb sourceRadiance = ScratchVisibilityStrategy::scratchRadiance(scratch, galerkinState);

                // Area factor = area of virtual screen / source cluster area used for
                // form factor computation
                areaFactor = (boundingBox.extent(0) * boundingBox.extent(1)) / (0.25 * sourceElement->getArea());
                return sourceRadiance.multiply(((double)(areaFactor)));
            }

        default:
            Logger::reportMessage("ClusterTraversalStrategy", Logger::FATAL_ERROR, "clusterRadianceToSamplePoint", String("Invalid clustering strategy ") + String::valueOf((int)galerkinState->clusteringStrategy) + "\n");
    }
    return ColorRgb(0.0, 0.0, 0.0); // Not reached: a FATAL_ERROR report throws
}

/**
Determines the average radiance or un-shot radiance (depending on
the iteration method) emitted by the source cluster towards the
receiver in the link. The source should be a cluster
*/
ColorRgb
ClusterTraversalStrategy::sourceClusterRadiance(Interaction *link, ScratchVisibilityWorkspace *scratch, GalerkinState *galerkinState, double epsilon) {
    GalerkinElement *sourceElement = link->getSourceElement();
    const GalerkinElement *receiverElement = link->getReceiverElement();

    if ( !sourceElement->isCluster() || sourceElement == receiverElement ) {
        Logger::reportMessage("ClusterTraversalStrategy", Logger::FATAL_ERROR, "sourceClusterRadiance", "Source and receiver are the same or receiver is not a cluster");
    }

    // Take a sample point on the receiver
    return ClusterTraversalStrategy::clusterRadianceToSamplePoint(
        sourceElement, receiverElement->midPoint(), scratch, galerkinState, epsilon);
}

/**
Computes projected area of receiver surface element towards the sample point.
Ignores intra cluster visibility
*/
double
ClusterTraversalStrategy::srfcPrjctAreaTSmplPnt(const GalerkinElement *receiverElement, double epsilon) {
    double rcvCos;
    double distance;
    Vector3Dd dir;
    Vector3Dd samplePoint;

    dir = samplePoint.subtract(receiverElement->getFace().getMidPoint());
    distance = dir.length();
    if ( distance < epsilon ) {
        rcvCos = 1.0;
    } else {
        rcvCos = dir.dotProduct(receiverElement->getFace().getNormal()) / distance;
    }
    if ( rcvCos <= 0.0 ) {
        // Sample point is behind the receiverElement
        return 0.0;
    }

    return rcvCos * receiverElement->getArea();
}

/**
Computes projected area of receiver cluster as seen from the midpoint of the source,
ignoring intra-receiver visibility
*/
double
ClusterTraversalStrategy::receiverArea(Interaction *link, ScratchVisibilityWorkspace *scratch, GalerkinState *galerkinState, double epsilon) {
    const GalerkinElement *sourceElement = link->getSourceElement();
    GalerkinElement *receiverElement = link->getReceiverElement();
    Vector3Dd samplePoint;
    double projectedArea;

    if ( !receiverElement->isCluster() || sourceElement == receiverElement ) {
        return receiverElement->getArea();
    }

    switch ( galerkinState->clusteringStrategy ) {
        case ISOTROPIC:
            return receiverElement->getArea();

        case ORIENTED: {
            samplePoint = sourceElement->midPoint();
            ProjectedAreaAccumulator leafOperation;
            ClusterTraversalStrategy::traverseAllLeafElements(
                &leafOperation,
                receiverElement,
                galerkinState,
                epsilon);
            projectedArea = leafOperation.getTotalProjectedArea();
            return projectedArea;
        }

        case Z_VISIBILITY:
            samplePoint = sourceElement->midPoint();
            if ( receiverElement->getClusterBounds().containsPointWithTolerance(samplePoint, 0.0) ) {
                return receiverElement->getArea();
            } else {
                const AxisAlignedBoundingBox boundingBox =
                    ScratchVisibilityStrategy::scratchRenderElements(receiverElement, samplePoint, scratch, galerkinState, epsilon);

                // Projected area is the number of non-background pixels over
                // the total number of pixels * area of the virtual screen
                projectedArea =
                    ((double)(ScratchVisibilityStrategy::scratchNonBackgroundPixels(scratch))) *
                    boundingBox.extent(0) * boundingBox.extent(1) /
                    ((double)(scratch->getBuffer().getViewportWidth() * scratch->getBuffer().getViewportHeight()));
                return projectedArea;
            }

        default:
            Logger::reportMessage("ClusterTraversalStrategy", Logger::FATAL_ERROR, "receiverArea", String("Invalid clustering strategy ") + String::valueOf((int)galerkinState->clusteringStrategy));
    }
    return 0.0; // Not reached: a FATAL_ERROR report throws
}

/**
Gathers radiance over the interaction, from the interaction source to
the specified receiver element. areaFactor is a correction factor
to account for the fact that the receiver cluster area/4 was used in
form factor computations instead of the true receiver area. The source
radiance is explicit given
*/
void
ClusterTraversalStrategy::isotropicGatherRadiance(
    GalerkinElement *rcv,
    double areaFactor,
    const Interaction *link,
    const ColorRgb *sourceRadiance)
{
    ColorRgb *rcvRad = rcv->getReceivedRadiance();

    if ( link->getNumOBasisFnctnORecv() == 1 && link->getNumOBasisFnctnOSrc() == 1 ) {
        rcvRad[0] = rcvRad[0].addScaled(((double)(areaFactor * link->getK()[0])), sourceRadiance[0]);
    } else {
        int a = Math::min(link->getNumOBasisFnctnORecv(), rcv->getBasisSize());
        int b = Math::min(link->getNumOBasisFnctnOSrc(), link->getSourceElement()->getBasisSize());
        for ( int alpha = 0; alpha < a; alpha++ ) {
            for ( int beta = 0; beta < b; beta++ ) {
                rcvRad[alpha] = rcvRad[alpha].addScaled(((double)(areaFactor * link->getK()[alpha * link->getNumOBasisFnctnOSrc() + beta])), sourceRadiance[beta]);
            }
        }
    }
}

/**
Distributes the source radiance to the surface elements in the
receiver cluster
*/
void
ClusterTraversalStrategy::gatherRadiance(Interaction *link, ColorRgb *srcRad, ScratchVisibilityWorkspace *scratch, GalerkinState *galerkinState, double epsilon) {
    const GalerkinElement *sourceElement = link->getSourceElement();
    GalerkinElement *receiverElement = link->getReceiverElement();

    if ( !receiverElement->isCluster() || sourceElement == receiverElement ) {
        Logger::reportMessage("ClusterTraversalStrategy", Logger::FATAL_ERROR, "gatherRadiance", "Source and receiver are the same or receiver is not a cluster");
    }

    switch ( galerkinState->clusteringStrategy ) {
        case ISOTROPIC:
            ClusterTraversalStrategy::isotropicGatherRadiance(receiverElement, 1.0, link, srcRad);
            break;
        case ORIENTED: {
            OrientedGatherer leafOperation(link, srcRad);
            ClusterTraversalStrategy::traverseAllLeafElements(
                    &leafOperation,
                    receiverElement,
                    galerkinState,
                    epsilon);
            break;
        }
        case Z_VISIBILITY: {
            double pixelArea;
            if ( ClusterTraversalStrategy::receiverSamples(link, scratch, galerkinState, &pixelArea, epsilon) ) {
                const ArrayList<ElementSamples> &visible = scratch->getVisibleElements();
                ClusterTraversalStrategy::gatherRadianceFromSamples(
                    link, srcRad, pixelArea, ArrayListStorage<ElementSamples>::data(visible), visible.size());
            } else {
                OrientedGatherer leafOperation(link, srcRad);
                ClusterTraversalStrategy::traverseAllLeafElements(
                        &leafOperation,
                        receiverElement,
                        galerkinState,
                        epsilon);
            }
            break;
        }
        default:
            Logger::reportMessage("ClusterTraversalStrategy", Logger::FATAL_ERROR, "gatherRadiance", String("Invalid clustering strategy ") + String::valueOf((int)galerkinState->clusteringStrategy));
    }
}

/**
Z-visibility clustering: when the receiver cluster of the link is seen from
outside (the midpoint of the source lies outside its bounding box), renders
its elements seen from that point and counts, in the workspace, how many
samples each one covers. Returns false, rendering nothing, otherwise.
@param pixelArea the area of the virtual screen a sample covers
*/
BOOLEAN
ClusterTraversalStrategy::receiverSamples(
    Interaction *link,
    ScratchVisibilityWorkspace *scratch,
    GalerkinState *galerkinState,
    double *pixelArea,
    double epsilon)
{
    GalerkinElement *receiverElement = link->getReceiverElement();
    Vector3Dd samplePoint = link->getSourceElement()->midPoint();
    if ( receiverElement->getClusterBounds().containsPointWithTolerance(samplePoint, 0.0) ) {
        return FALSE;
    }

    const AxisAlignedBoundingBox boundingBox =
        ScratchVisibilityStrategy::scratchRenderElements(receiverElement, samplePoint, scratch, galerkinState, epsilon);

    // Count how many pixels each element occupies in the scratch frame buffer
    ScratchVisibilityStrategy::scratchPixelsPerElement(scratch, galerkinState);

    // Area corresponding to one pixel in the scratch frame buffer (virtual screen)
    *pixelArea = ScratchVisibilityStrategy::scratchPixelArea(boundingBox, scratch);
    return TRUE;
}

/**
Gathers the radiance to each element of the receiver cluster that occupies at
least one sample of its rendering, as counted by receiverSamples. The visible
fraction of an element is estimated from its samples times pixelArea,
normalized by one quarter of the receiver area. Each element receives one
sum, so the order of the elements does not change the result: only the
visible ones are visited, not every leaf of the cluster
*/
void
ClusterTraversalStrategy::gatherRadianceFromSamples(
    Interaction *link,
    ColorRgb *srcRad,
    double pixelArea,
    const ElementSamples *visibleElements,
    long int numberOfVisibleElements)
{
    for ( long int i = 0; i < numberOfVisibleElements; i++ ) {
        const ElementSamples &visible = visibleElements[i];
        double areaFactor = pixelArea * ((double)(visible.getSamples())) / (0.25 * link->getReceiverElement()->getArea());
        ClusterTraversalStrategy::isotropicGatherRadiance(visible.getElement(), areaFactor, link, srcRad);
    }
}

ColorRgb
ClusterTraversalStrategy::maxRadiance(GalerkinElement *cluster, GalerkinState *galerkinState, double epsilon) {
    MaximumRadianceAccumulator leafOperation;
    ClusterTraversalStrategy::traverseAllLeafElements(&leafOperation, cluster, galerkinState, epsilon);
    return leafOperation.getAccumulatedRadiance();
}

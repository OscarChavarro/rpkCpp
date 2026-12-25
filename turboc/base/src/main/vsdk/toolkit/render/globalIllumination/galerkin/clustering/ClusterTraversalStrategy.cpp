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
    ClusterLeafOperation *leafOperationRef,
    GalerkinElement *parentElementRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    if ( !parentElementRef->isCluster() && leafOperationRef != NULL ) {
        leafOperationRef->apply(parentElementRef, galerkinStateRef, epsilon);
    } else {
        for ( int i = 0;
            parentElementRef->getIrregularSubElements() != NULL && i < parentElementRef->getIrregularSubElements()->size();
            i++ ) {
            /// BORROW: element of a list; valid in this function; never deleted here.
            GalerkinElement *childClusterRef = ((GalerkinElement *)(parentElementRef->getIrregularSubElements()->get(i)));
            ClusterTraversalStrategy::traverseAllLeafElements(
                leafOperationRef, childClusterRef, galerkinStateRef, epsilon);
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
    GalerkinElement *sourceElementRef,
    Vector3Dd samplePoint,
    ScratchVisibilityWorkspace *scratchRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    switch ( galerkinStateRef->getClusteringStrategy() ) {
        case ISOTROPIC:
            return sourceElementRef->getRadiance()[0];

        case ORIENTED: {
            // Accumulate the power emitted by the patches in the source cluster
            // towards the samplePoint point
            PowerAccumulator leafOperation(ColorRgb(0.0, 0.0, 0.0), samplePoint);
            ClusterTraversalStrategy::traverseAllLeafElements(
                &leafOperation,
                sourceElementRef,
                galerkinStateRef,
                epsilon);
            const ColorRgb sourceRadiance = leafOperation.getAccumulatedRadiance();

            // Divide by the source area used for computing the form factor:
            // sourceElement->area / 4.0 (average projected area)
            return sourceRadiance.multiply(4.0 / sourceElementRef->getArea());
        }

        case Z_VISIBILITY:
            if ( !sourceElementRef->isCluster() || sourceElementRef->getClusterBounds().containsPointWithTolerance(samplePoint, 0.0) ) {
                return sourceElementRef->getRadiance()[0];
            } else {
                double areaFactor;

                // Render pointers to the elements in the source cluster into the scratch frame
                // buffer, seen from the samplePoint point
                const AxisAlignedBoundingBox boundingBox =
                    ScratchVisibilityStrategy::scratchRenderElements(sourceElementRef, samplePoint, scratchRef, galerkinStateRef, epsilon);

                // Compute average radiance on the virtual screen
                const ColorRgb sourceRadiance = ScratchVisibilityStrategy::scratchRadiance(scratchRef, galerkinStateRef);

                // Area factor = area of virtual screen / source cluster area used for
                // form factor computation
                areaFactor = (boundingBox.extent(0) * boundingBox.extent(1)) / (0.25 * sourceElementRef->getArea());
                return sourceRadiance.multiply(((double)(areaFactor)));
            }

        default:
            Logger::reportMessage("ClusterTraversalStrategy", Logger::FATAL_ERROR, "clusterRadianceToSamplePoint", String("Invalid clustering strategy ") + String::valueOf((int)galerkinStateRef->getClusteringStrategy()) + "\n");
    }
    return ColorRgb(0.0, 0.0, 0.0); // Not reached: a FATAL_ERROR report throws
}

/**
Determines the average radiance or un-shot radiance (depending on
the iteration method) emitted by the source cluster towards the
receiver in the link. The source should be a cluster
*/
ColorRgb
ClusterTraversalStrategy::sourceClusterRadiance(Interaction *linkRef, ScratchVisibilityWorkspace *scratchRef, GalerkinState *galerkinStateRef, double epsilon) {
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *sourceElementRef = linkRef->getSourceElement();
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *receiverElementRef = linkRef->getReceiverElement();

    if ( !sourceElementRef->isCluster() || sourceElementRef == receiverElementRef ) {
        Logger::reportMessage("ClusterTraversalStrategy", Logger::FATAL_ERROR, "sourceClusterRadiance", "Source and receiver are the same or receiver is not a cluster");
    }

    // Take a sample point on the receiver
    return ClusterTraversalStrategy::clusterRadianceToSamplePoint(
        sourceElementRef, receiverElementRef->midPoint(), scratchRef, galerkinStateRef, epsilon);
}

/**
Computes projected area of receiver surface element towards the sample point.
Ignores intra cluster visibility
*/
double
ClusterTraversalStrategy::srfcPrjctAreaTSmplPnt(const GalerkinElement *receiverElementRef, double epsilon) {
    double rcvCos;
    double distance;
    Vector3Dd dir;
    Vector3Dd samplePoint;

    dir = samplePoint.subtract(receiverElementRef->getFace().getMidPoint());
    distance = dir.length();
    if ( distance < epsilon ) {
        rcvCos = 1.0;
    } else {
        rcvCos = dir.dotProduct(receiverElementRef->getFace().getNormal()) / distance;
    }
    if ( rcvCos <= 0.0 ) {
        // Sample point is behind the receiverElement
        return 0.0;
    }

    return rcvCos * receiverElementRef->getArea();
}

/**
Computes projected area of receiver cluster as seen from the midpoint of the source,
ignoring intra-receiver visibility
*/
double
ClusterTraversalStrategy::receiverArea(Interaction *linkRef, ScratchVisibilityWorkspace *scratchRef, GalerkinState *galerkinStateRef, double epsilon) {
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *sourceElementRef = linkRef->getSourceElement();
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *receiverElementRef = linkRef->getReceiverElement();
    Vector3Dd samplePoint;
    double projectedArea;

    if ( !receiverElementRef->isCluster() || sourceElementRef == receiverElementRef ) {
        return receiverElementRef->getArea();
    }

    switch ( galerkinStateRef->getClusteringStrategy() ) {
        case ISOTROPIC:
            return receiverElementRef->getArea();

        case ORIENTED: {
            samplePoint = sourceElementRef->midPoint();
            ProjectedAreaAccumulator leafOperation;
            ClusterTraversalStrategy::traverseAllLeafElements(
                &leafOperation,
                receiverElementRef,
                galerkinStateRef,
                epsilon);
            projectedArea = leafOperation.getTotalProjectedArea();
            return projectedArea;
        }

        case Z_VISIBILITY:
            samplePoint = sourceElementRef->midPoint();
            if ( receiverElementRef->getClusterBounds().containsPointWithTolerance(samplePoint, 0.0) ) {
                return receiverElementRef->getArea();
            } else {
                const AxisAlignedBoundingBox boundingBox =
                    ScratchVisibilityStrategy::scratchRenderElements(receiverElementRef, samplePoint, scratchRef, galerkinStateRef, epsilon);

                // Projected area is the number of non-background pixels over
                // the total number of pixels * area of the virtual screen
                projectedArea =
                    ((double)(ScratchVisibilityStrategy::scratchNonBackgroundPixels(scratchRef))) *
                    boundingBox.extent(0) * boundingBox.extent(1) /
                    ((double)(scratchRef->getBuffer().getViewportWidth() * scratchRef->getBuffer().getViewportHeight()));
                return projectedArea;
            }

        default:
            Logger::reportMessage("ClusterTraversalStrategy", Logger::FATAL_ERROR, "receiverArea", String("Invalid clustering strategy ") + String::valueOf((int)galerkinStateRef->getClusteringStrategy()));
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
    GalerkinElement *rcvRef,
    double areaFactor,
    const Interaction *linkRef,
    const ColorRgb *sourceRadianceRef)
{
    /// BORROW: result of `GalerkinElement::getReceivedRadiance`; valid in this function; never
    /// deleted here.
    ColorRgb *rcvRadRef = rcvRef->getReceivedRadiance();

    if ( linkRef->getNumOBasisFnctnORecv() == 1 && linkRef->getNumOBasisFnctnOSrc() == 1 ) {
        rcvRadRef[0] = rcvRadRef[0].addScaled(((double)(areaFactor * linkRef->getK()[0])), sourceRadianceRef[0]);
    } else {
        int a = Math::min(linkRef->getNumOBasisFnctnORecv(), rcvRef->getBasisSize());
        int b = Math::min(linkRef->getNumOBasisFnctnOSrc(), linkRef->getSourceElement()->getBasisSize());
        for ( int alpha = 0; alpha < a; alpha++ ) {
            for ( int beta = 0; beta < b; beta++ ) {
                rcvRadRef[alpha] = rcvRadRef[alpha].addScaled(((double)(areaFactor * linkRef->getK()[alpha * linkRef->getNumOBasisFnctnOSrc() + beta])), sourceRadianceRef[beta]);
            }
        }
    }
}

/**
Distributes the source radiance to the surface elements in the
receiver cluster
*/
void
ClusterTraversalStrategy::gatherRadiance(Interaction *linkRef, ColorRgb *srcRadRef, ScratchVisibilityWorkspace *scratchRef, GalerkinState *galerkinStateRef, double epsilon) {
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *sourceElementRef = linkRef->getSourceElement();
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *receiverElementRef = linkRef->getReceiverElement();

    if ( !receiverElementRef->isCluster() || sourceElementRef == receiverElementRef ) {
        Logger::reportMessage("ClusterTraversalStrategy", Logger::FATAL_ERROR, "gatherRadiance", "Source and receiver are the same or receiver is not a cluster");
    }

    switch ( galerkinStateRef->getClusteringStrategy() ) {
        case ISOTROPIC:
            ClusterTraversalStrategy::isotropicGatherRadiance(receiverElementRef, 1.0, linkRef, srcRadRef);
            break;
        case ORIENTED: {
            OrientedGatherer leafOperation(linkRef, srcRadRef);
            ClusterTraversalStrategy::traverseAllLeafElements(
                    &leafOperation,
                    receiverElementRef,
                    galerkinStateRef,
                    epsilon);
            break;
        }
        case Z_VISIBILITY: {
            double pixelArea;
            if ( ClusterTraversalStrategy::receiverSamples(linkRef, scratchRef, galerkinStateRef, &pixelArea, epsilon) ) {
                const ArrayList<ElementSamples> &visible = scratchRef->getVisibleElements();
                ClusterTraversalStrategy::gatherRadianceFromSamples(
                    linkRef, srcRadRef, pixelArea, ArrayListStorage<ElementSamples>::data(visible), visible.size());
            } else {
                OrientedGatherer leafOperation(linkRef, srcRadRef);
                ClusterTraversalStrategy::traverseAllLeafElements(
                        &leafOperation,
                        receiverElementRef,
                        galerkinStateRef,
                        epsilon);
            }
            break;
        }
        default:
            Logger::reportMessage("ClusterTraversalStrategy", Logger::FATAL_ERROR, "gatherRadiance", String("Invalid clustering strategy ") + String::valueOf((int)galerkinStateRef->getClusteringStrategy()));
    }
}

/**
Z-visibility clustering: when the receiver cluster of the link is seen from
outside (the midpoint of the source lies outside its bounding box), renders
its elements seen from that point and counts, in the workspace, how many
samples each one covers. Returns false, rendering nothing, otherwise.
@param pixelAreaRef the area of the virtual screen a sample covers
*/
BOOLEAN
ClusterTraversalStrategy::receiverSamples(
    Interaction *linkRef,
    ScratchVisibilityWorkspace *scratchRef,
    GalerkinState *galerkinStateRef,
    double *pixelAreaRef,
    double epsilon)
{
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    GalerkinElement *receiverElementRef = linkRef->getReceiverElement();
    Vector3Dd samplePoint = linkRef->getSourceElement()->midPoint();
    if ( receiverElementRef->getClusterBounds().containsPointWithTolerance(samplePoint, 0.0) ) {
        return FALSE;
    }

    const AxisAlignedBoundingBox boundingBox =
        ScratchVisibilityStrategy::scratchRenderElements(receiverElementRef, samplePoint, scratchRef, galerkinStateRef, epsilon);

    // Count how many pixels each element occupies in the scratch frame buffer
    ScratchVisibilityStrategy::scratchPixelsPerElement(scratchRef, galerkinStateRef);

    // Area corresponding to one pixel in the scratch frame buffer (virtual screen)
    *pixelAreaRef = ScratchVisibilityStrategy::scratchPixelArea(boundingBox, scratchRef);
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
    Interaction *linkRef,
    ColorRgb *srcRadRef,
    double pixelArea,
    const ElementSamples *visibleElementsRef,
    long int numberOfVisibleElements)
{
    for ( long int i = 0; i < numberOfVisibleElements; i++ ) {
        const ElementSamples &visible = visibleElementsRef[i];
        double areaFactor = pixelArea * ((double)(visible.getSamples())) / (0.25 * linkRef->getReceiverElement()->getArea());
        ClusterTraversalStrategy::isotropicGatherRadiance(visible.getElement(), areaFactor, linkRef, srcRadRef);
    }
}

ColorRgb
ClusterTraversalStrategy::maxRadiance(GalerkinElement *clusterRef, GalerkinState *galerkinStateRef, double epsilon) {
    MaximumRadianceAccumulator leafOperation;
    ClusterTraversalStrategy::traverseAllLeafElements(&leafOperation, clusterRef, galerkinStateRef, epsilon);
    return leafOperation.getAccumulatedRadiance();
}

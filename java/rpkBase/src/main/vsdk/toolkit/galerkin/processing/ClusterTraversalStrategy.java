/**
Cluster-specific operations

Reference:

[SILL1995a] Sillion & Drettakis, "Featured-based Control of Visibility Error: A Multi-resolution
Clustering Algorithm for Global Illumination", SIGGRAPH '95 p145
*/

package vsdk.toolkit.galerkin.processing;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.galerkin.GalerkinClusteringStrategy;
import vsdk.toolkit.galerkin.GalerkinElement;
import vsdk.toolkit.galerkin.GalerkinIterationMethod;
import vsdk.toolkit.galerkin.GalerkinState;
import vsdk.toolkit.galerkin.Interaction;
import vsdk.toolkit.galerkin.processing.visitors.ClusterLeafVisitor;
import vsdk.toolkit.galerkin.processing.visitors.MaximumRadianceVisitor;
import vsdk.toolkit.galerkin.processing.visitors.OrientedGathererVisitor;
import vsdk.toolkit.galerkin.processing.visitors.PowerAccumulatorVisitor;
import vsdk.toolkit.galerkin.processing.visitors.ProjectedAreaAccumulatorVisitor;

/**
The scratch workspace, used by the Z-visibility clustering strategy only (it
may be null for the others), is the one of the calling thread
*/
public class ClusterTraversalStrategy {
    /**
Executes func for every surface element in the cluster
*/
    public static void traverseAllLeafElements(
        ClusterLeafVisitor leafVisitor,
        GalerkinElement parentElement,
        GalerkinState galerkinState,
        double epsilon)
    {
        if ( !parentElement.isCluster() && leafVisitor != null ) {
            leafVisitor.visit(parentElement, galerkinState, epsilon);
        }
        else {
            for ( int i = 0;
                parentElement.getIrregularSubElements() != null && i < parentElement.getIrregularSubElements().size();
                i++ ) {
                GalerkinElement childCluster = (GalerkinElement)parentElement.getIrregularSubElements().get(i);
                traverseAllLeafElements(leafVisitor, childCluster, galerkinState, epsilon);
            }
        }
    }

    /**
Returns the radiance or un-shot radiance (depending on the
iteration method) emitted by the source element, a cluster,
towards the samplePoint point
*/
    public static ColorRgb clusterRadianceToSamplePoint(
        GalerkinElement sourceElement,
        Vector3Dd samplePoint,
        ScratchVisibilityWorkspace scratch,
        GalerkinState galerkinState,
        double epsilon)
    {
        switch ( galerkinState.clusteringStrategy ) {
            case ISOTROPIC:
                // A copy of the cells, as the C++ return by value
                return sourceElement.getRadiance()[0].toColorRgb();
            case ORIENTED: {
                // Accumulate the power emitted by the patches in the source cluster
                // towards the samplePoint point
                PowerAccumulatorVisitor leafVisitor = new PowerAccumulatorVisitor(new ColorRgb(0.0, 0.0, 0.0), samplePoint);
                traverseAllLeafElements(leafVisitor, sourceElement, galerkinState, epsilon);
                final ColorRgb sourceRadiance = leafVisitor.getAccumulatedRadiance();

                // Divide by the source area used for computing the form factor:
                // sourceElement.area / 4.0 (average projected area)
                return sourceRadiance.multiply(4.0 / sourceElement.getArea());
            }
            case Z_VISIBILITY:
                if ( !sourceElement.isCluster() || sourceElement.getGeometry().boundingBox.containsPointWithTolerance(samplePoint, 0.0) ) {
                    return sourceElement.getRadiance()[0].toColorRgb();
                } else {
                    double areaFactor;

                    // Render pointers to the elements in the source cluster into the scratch frame
                    // buffer, seen from the samplePoint point
                    final AxisAlignedBoundingBox boundingBox =
                        ScratchVisibilityStrategy.scratchRenderElements(sourceElement, samplePoint, scratch, galerkinState, epsilon);

                    // Compute average radiance on the virtual screen
                    ColorRgb sourceRadiance = ScratchVisibilityStrategy.scratchRadiance(scratch, galerkinState);

                    // Area factor = area of virtual screen / source cluster area used for
                    // form factor computation
                    areaFactor = (boundingBox.extent(0) * boundingBox.extent(1)) / (0.25 * sourceElement.getArea());
                    sourceRadiance = sourceRadiance.multiply((double)areaFactor);
                    return sourceRadiance;
                }
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "clusterRadianceToSamplePoint", String.format("Invalid clustering strategy %s\n", galerkinState.clusteringStrategy));
                return new ColorRgb(0.0, 0.0, 0.0); // Not reached: a FATAL_ERROR report throws
        }
    }

    /**
Determines the average radiance or un-shot radiance (depending on
the iteration method) emitted by the source cluster towards the
receiver in the link. The source should be a cluster
*/
    public static ColorRgb sourceClusterRadiance(Interaction link, ScratchVisibilityWorkspace scratch, GalerkinState galerkinState, double epsilon) {
        GalerkinElement sourceElement = link.getSourceElement();
        GalerkinElement receiverElement = link.getReceiverElement();
        if ( !sourceElement.isCluster() || sourceElement == receiverElement ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "sourceClusterRadiance", "Source and receiver are the same or receiver is not a cluster");
        }
        return clusterRadianceToSamplePoint(sourceElement, receiverElement.midPoint(), scratch, galerkinState, epsilon);
    }

    /**
Computes projected area of receiver surface element towards the sample point.
Ignores intra cluster visibility
*/
    public static double surfaceProjectedAreaToSamplePoint(GalerkinElement receiverElement, double epsilon) {
        double rcvCos;
        Vector3Dd dir = new Vector3Dd();
        Vector3Dd samplePoint = new Vector3Dd();

        dir = samplePoint.subtract(receiverElement.getPatch().midPoint());
        double distance = dir.length();
        if ( distance < epsilon ) {
            rcvCos = 1.0;
        }
        else {
            rcvCos = dir.dotProduct(receiverElement.getPatch().getNormal()) / distance;
        }
        if ( rcvCos <= 0.0 ) {
            // Sample point is behind the receiverElement
            return 0.0;
        }

        return rcvCos * receiverElement.getArea();
    }

    /**
Computes projected area of receiver cluster as seen from the midpoint of the source,
ignoring intra-receiver visibility
*/
    public static double receiverArea(Interaction link, ScratchVisibilityWorkspace scratch, GalerkinState galerkinState, double epsilon) {
        GalerkinElement sourceElement = link.getSourceElement();
        GalerkinElement receiverElement = link.getReceiverElement();
        if ( !receiverElement.isCluster() || sourceElement == receiverElement ) {
            return receiverElement.getArea();
        }

        switch ( galerkinState.clusteringStrategy ) {
            case ISOTROPIC:
                return receiverElement.getArea();
            case ORIENTED: {
                ProjectedAreaAccumulatorVisitor leafVisitor = new ProjectedAreaAccumulatorVisitor();
                traverseAllLeafElements(leafVisitor, receiverElement, galerkinState, epsilon);
                return leafVisitor.getTotalProjectedArea();
            }
            case Z_VISIBILITY: {
                Vector3Dd samplePoint = sourceElement.midPoint();
                if ( receiverElement.getGeometry().boundingBox.containsPointWithTolerance(samplePoint, 0.0) ) {
                    return receiverElement.getArea();
                } else {
                    final AxisAlignedBoundingBox boundingBox =
                        ScratchVisibilityStrategy.scratchRenderElements(receiverElement, samplePoint, scratch, galerkinState, epsilon);

                    // Projected area is the number of non-background pixels over
                    // the total number of pixels * area of the virtual screen
                    double projectedArea =
                        (double)ScratchVisibilityStrategy.scratchNonBackgroundPixels(scratch) *
                        boundingBox.extent(0) * boundingBox.extent(1) /
                        (double)(scratch.getBuffer().getViewportWidth() * scratch.getBuffer().getViewportHeight());
                    return projectedArea;
                }
            }
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "receiverArea", String.format("Invalid clustering strategy %s", galerkinState.clusteringStrategy));
                return 0.0; // Not reached: a FATAL_ERROR report throws
        }
    }

    /**
Gathers radiance over the interaction, from the interaction source to
the specified receiver element. areaFactor is a correction factor
to account for the fact that the receiver cluster area/4 was used in
form factor computations instead of the true receiver area. The source
radiance is explicit given
*/
    public static void isotropicGatherRadiance(
        GalerkinElement rcv,
        double areaFactor,
        Interaction link,
        ColorRgbCell[] sourceRadiance)
    {
        ColorRgbCell[] rcvRad = rcv.getReceivedRadiance();

        if ( link.getNumberOfBasisFunctionsOnReceiver() == 1 && link.getNumberOfBasisFunctionsOnSource() == 1 ) {
            rcvRad[0].set(rcvRad[0].addScaled((double)(areaFactor * link.getK(0)), sourceRadiance[0]));
        }
        else {
            int a = Math.min(link.getNumberOfBasisFunctionsOnReceiver(), rcv.getBasisSize());
            int b = Math.min(link.getNumberOfBasisFunctionsOnSource(), link.getSourceElement().getBasisSize());
            for ( int alpha = 0; alpha < a; alpha++ ) {
                for ( int beta = 0; beta < b; beta++ ) {
                    rcvRad[alpha].set(rcvRad[alpha].addScaled((double)(areaFactor * link.getK(alpha * link.getNumberOfBasisFunctionsOnSource() + beta)), sourceRadiance[beta]));
                }
            }
        }
    }

    /**
Distributes the source radiance to the surface elements in the
receiver cluster
*/
    public static void gatherRadiance(Interaction link, ColorRgbCell[] srcRad, ScratchVisibilityWorkspace scratch, GalerkinState galerkinState, double epsilon) {
        GalerkinElement sourceElement = link.getSourceElement();
        GalerkinElement receiverElement = link.getReceiverElement();
        if ( !receiverElement.isCluster() || sourceElement == receiverElement ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "gatherRadiance", "Source and receiver are the same or receiver is not a cluster");
        }

        switch ( galerkinState.clusteringStrategy ) {
            case ISOTROPIC:
                isotropicGatherRadiance(receiverElement, 1.0, link, srcRad);
                break;
            case ORIENTED: {
                OrientedGathererVisitor leafVisitor = new OrientedGathererVisitor(link, srcRad);
                traverseAllLeafElements(leafVisitor, receiverElement, galerkinState, epsilon);
                break;
            }
            case Z_VISIBILITY: {
                double[] pixelArea = new double[1];
                if ( receiverSamples(link, scratch, galerkinState, pixelArea, epsilon) ) {
                    final ArrayList<ElementSamples> visible = scratch.getVisibleElements();
                    gatherRadianceFromSamples(link, srcRad, pixelArea[0], visible, 0, visible.size());
                } else {
                    OrientedGathererVisitor leafVisitor = new OrientedGathererVisitor(link, srcRad);
                    traverseAllLeafElements(leafVisitor, receiverElement, galerkinState, epsilon);
                }
                break;
            }
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "gatherRadiance", String.format("Invalid clustering strategy %s", galerkinState.clusteringStrategy));
        }
    }

    /**
Z-visibility clustering: when the receiver cluster of the link is seen from
outside (the midpoint of the source lies outside its bounding box), renders
its elements seen from that point and counts, in the workspace, how many
samples each one covers. Returns false, rendering nothing, otherwise.
@param pixelArea out: [0] is the area of the virtual screen a sample covers
*/
    public static boolean receiverSamples(
        Interaction link,
        ScratchVisibilityWorkspace scratch,
        GalerkinState galerkinState,
        double[] pixelArea,
        double epsilon)
    {
        GalerkinElement receiverElement = link.getReceiverElement();
        Vector3Dd samplePoint = link.getSourceElement().midPoint();
        if ( receiverElement.getGeometry().boundingBox.containsPointWithTolerance(samplePoint, 0.0) ) {
            return false;
        }

        final AxisAlignedBoundingBox boundingBox =
            ScratchVisibilityStrategy.scratchRenderElements(receiverElement, samplePoint, scratch, galerkinState, epsilon);

        // Count how many pixels each element occupies in the scratch frame buffer
        ScratchVisibilityStrategy.scratchPixelsPerElement(scratch, galerkinState);

        // Area corresponding to one pixel in the scratch frame buffer (virtual screen)
        pixelArea[0] = ScratchVisibilityStrategy.scratchPixelArea(boundingBox, scratch);
        return true;
    }

    /**
Gathers the radiance to each element of the receiver cluster that occupies at
least one sample of its rendering, as counted by receiverSamples. The visible
fraction of an element is estimated from its samples times pixelArea,
normalized by one quarter of the receiver area. Each element receives one
sum, so the order of the elements does not change the result: only the
visible ones are visited, not every leaf of the cluster.
Java adaptation: the C++ port takes a pointer to the first of the elements;
here it is the list holding them and the index of the first
*/
    public static void gatherRadianceFromSamples(
        Interaction link,
        ColorRgbCell[] srcRad,
        double pixelArea,
        ArrayList<ElementSamples> visibleElements,
        int firstVisibleElement,
        int numberOfVisibleElements)
    {
        for ( int i = 0; i < numberOfVisibleElements; i++ ) {
            final ElementSamples visible = visibleElements.get(firstVisibleElement + i);
            double areaFactor = pixelArea * (double)visible.getSamples() / (0.25 * link.getReceiverElement().getArea());
            isotropicGatherRadiance(visible.getElement(), areaFactor, link, srcRad);
        }
    }

    public static ColorRgb maxRadiance(GalerkinElement cluster, GalerkinState galerkinState, double epsilon) {
        MaximumRadianceVisitor leafVisitor = new MaximumRadianceVisitor();
        traverseAllLeafElements(leafVisitor, cluster, galerkinState, epsilon);
        return leafVisitor.getAccumulatedRadiance();
    }
}

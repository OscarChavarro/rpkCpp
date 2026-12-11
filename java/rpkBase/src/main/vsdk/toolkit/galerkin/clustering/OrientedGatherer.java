package vsdk.toolkit.galerkin.clustering;

import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.galerkin.hierarchicalModel.Interaction;

public final class OrientedGatherer implements ClusterLeafOperation {
    private Interaction link;
    private ColorRgbCell[] sourceRadiance;

    public OrientedGatherer(Interaction inLink, ColorRgbCell[] inSourceRadiance) {
        link = inLink;
        sourceRadiance = inSourceRadiance;
    }

    /**
Element is a surface element belonging to the receiver cluster
in the interaction. This routines gathers radiance to this receiver
surface, taking into account the projected area of the receiver
towards the midpoint of the source, ignoring visibility in the receiver
cluster
*/
    @Override
    public void apply(
        GalerkinElement galerkinElement,
        GalerkinState galerkinState,
        double epsilon)
    {
        double areaFactor = ClusterTraversalStrategy.surfaceProjectedAreaToSamplePoint(galerkinElement, epsilon) /
                            (0.25 * link.getReceiverElement().getArea());

        ClusterTraversalStrategy.isotropicGatherRadiance(galerkinElement, areaFactor, link, sourceRadiance);
    }
}

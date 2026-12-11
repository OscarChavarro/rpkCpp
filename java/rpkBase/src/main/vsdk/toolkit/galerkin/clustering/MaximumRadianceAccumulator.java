package vsdk.toolkit.galerkin.clustering;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;

public final class MaximumRadianceAccumulator implements ClusterLeafOperation {
    private ColorRgb accumulatedRadiance;

    public MaximumRadianceAccumulator() {
        accumulatedRadiance = new ColorRgb();
        accumulatedRadiance = new ColorRgb(0.0, 0.0, 0.0);
    }

    public ColorRgb getAccumulatedRadiance() {
        return accumulatedRadiance;
    }

    @Override
    public void apply(
        GalerkinElement galerkinElement,
        GalerkinState galerkinState,
        double epsilon)
    {
        ColorRgb rad;
        if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.GAUSS_SEIDEL ||
             galerkinState.isJacobi() ) {
            rad = galerkinElement.getRadiance()[0].toColorRgb();
        }
        else {
            rad = galerkinElement.getUnShotRadiance()[0].toColorRgb();
        }
        accumulatedRadiance = accumulatedRadiance.maximum(rad);
    }
}

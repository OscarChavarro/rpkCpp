package vsdk.toolkit.galerkin.processing.visitors;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.galerkin.GalerkinElement;
import vsdk.toolkit.galerkin.GalerkinIterationMethod;
import vsdk.toolkit.galerkin.GalerkinState;

public final class MaximumRadianceVisitor implements ClusterLeafVisitor {
    private ColorRgb accumulatedRadiance;

    public MaximumRadianceVisitor() {
        accumulatedRadiance = new ColorRgb();
        accumulatedRadiance = new ColorRgb(0.0, 0.0, 0.0);
    }

    public ColorRgb getAccumulatedRadiance() {
        return accumulatedRadiance;
    }

    @Override
    public void visit(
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

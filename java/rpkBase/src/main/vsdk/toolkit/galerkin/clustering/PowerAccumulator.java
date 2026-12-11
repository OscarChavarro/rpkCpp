package vsdk.toolkit.galerkin.clustering;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;

public final class PowerAccumulator implements ClusterLeafOperation {
    private ColorRgb sourceRadiance;
    private Vector3Dd samplePoint;
    private ColorRgb accumulatedRadiance;

    public PowerAccumulator(ColorRgb inSourceRadiance, Vector3Dd inSamplePoint) {
        sourceRadiance = inSourceRadiance;
        samplePoint = inSamplePoint;
        accumulatedRadiance = new ColorRgb();
        accumulatedRadiance = new ColorRgb(0.0, 0.0, 0.0);
    }

    public ColorRgb getAccumulatedRadiance() {
        return accumulatedRadiance;
    }

    /**
Accumulates this leaf contribution towards the sample point of the operation.
The contribution is weighted by projected area (cosine term and patch area),
uses the radiance channel that matches the current Galerkin iteration mode,
and ignores intra-cluster visibility.
*/
    @Override
    public void apply(
        GalerkinElement galerkinElement,
        GalerkinState galerkinState,
        double epsilon)
    {
        Vector3Dd dir = new Vector3Dd();
        dir = samplePoint.subtract(galerkinElement.getPatch().midPoint());
        double dist = dir.length();
        double srcOs;
        if ( dist < epsilon ) {
            srcOs = 1.0;
        }
        else {
            srcOs = dir.dotProduct(galerkinElement.getPatch().getNormal()) / dist;
        }
        if ( srcOs <= 0.0 ) {
            return;
        }

        ColorRgb rad;
        if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.GAUSS_SEIDEL ||
             galerkinState.isJacobi() ) {
            rad = galerkinElement.getRadiance()[0].toColorRgb();
        }
        else {
            rad = galerkinElement.getUnShotRadiance()[0].toColorRgb();
        }

        accumulatedRadiance = sourceRadiance.addScaled(srcOs * galerkinElement.getArea(), rad);
    }
}

package vsdk.toolkit.material;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.environment.material.SurfaceShadingPoint;

/**
RenderPark's view of the self-emitted radiance distribution of a light
source material: every function answers through the VITRAL PhongMaterial,
whose emission lobe is the model (plan step 2b).

Read-only after construction; does not own the PhongMaterial.
*/
public class PhongEmittanceDistributionFunction {
    private final PhongMaterial material;

    public PhongEmittanceDistributionFunction(PhongMaterial inMaterial) {
        material = inMaterial;
    }

    /** Emittance (self-emitted radiant exitance) [W / m^2] of the components in flags */
    public ColorRgb phongEmittance(SurfaceShadingPoint point, int flags) {
        return material.emittance(flags);
    }

    /**
    Exitant radiance [W / m^2 sr] into the direction out; when
    probabilityDensityFunction is not null, the density of out under
    phongEdfSample goes there
    */
    public ColorRgb phongEdfEval(SurfaceShadingPoint point, Vector3Dd out, int flags, double[] probabilityDensityFunction) {
        return material.emissionEvaluate(point, out, flags, probabilityDensityFunction);
    }

    /**
    Samples an emitted direction; the radiance along it (into
    selfEmittedRadiance, a one-element output holder) and its density go to
    the non-null arguments
    */
    public Vector3Dd phongEdfSample(
        SurfaceShadingPoint point,
        int flags,
        double xi1,
        double xi2,
        ColorRgb[] selfEmittedRadiance,
        double[] probabilityDensityFunction)
    {
        final ColorRgb[] radiance = selfEmittedRadiance != null ? new ColorRgb[1] : null;
        final Vector3Dd direction = material.emissionSample(
            point, flags, xi1, xi2, radiance, probabilityDensityFunction);
        if ( selfEmittedRadiance != null ) {
            selfEmittedRadiance[0] = radiance[0];
        }
        return direction;
    }
}

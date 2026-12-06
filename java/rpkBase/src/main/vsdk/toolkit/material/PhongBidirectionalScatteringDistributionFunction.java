package vsdk.toolkit.material;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.environment.material.SurfaceShadingPoint;

/**
RenderPark's view of the scattering of a material (its split BSDF: the
reflection, the transmission and the texture): the evaluation, sampling and
density functions the raytracers call, with RenderPark's argument types.
Every function replaces the media with their VITRAL materials and answers
through the VITRAL PhongMaterial; the scattering model itself lives in
VITRAL (plan step 2b). Component masks are ScatteringComponent's. The
material and the media are the ones of the RpkMaterials that own these views,
so a view identifies its material.

Read-only after construction; does not own the PhongMaterial.
*/
public class PhongBidirectionalScatteringDistributionFunction {
    private final PhongMaterial material;

    private static PhongMaterial mediumOf(PhongBidirectionalScatteringDistributionFunction bsdf) {
        return bsdf != null ? bsdf.getMaterial() : null;
    }

    public PhongBidirectionalScatteringDistributionFunction(PhongMaterial inMaterial) {
        material = inMaterial;
    }

    public PhongMaterial getMaterial() {
        return material;
    }

    /**
    Scattered power (diffuse/glossy/specular reflectance and/or transmittance) according to flags
    */
    public ColorRgb splitBsdfScatteredPower(SurfaceShadingPoint point, int flags) {
        return material.scatteredPower(
            flags, point.hasTextureCoordinate() ? point.getTextureCoordinate() : null);
    }

    public boolean splitBsdfIsTextured() {
        return material.isTextured();
    }

    public RefractionIndex indexOfRefraction() {
        return new RefractionIndex(material.getRefractionIndex(), material.getRefractionIndexImaginary());
    }

    public Vector3Dd sample(
        SurfaceShadingPoint point,
        PhongBidirectionalScatteringDistributionFunction inBsdf,
        PhongBidirectionalScatteringDistributionFunction outBsdf,
        Vector3Dd in,
        int doRussianRoulette,
        int flags,
        double x1,
        double x2,
        double[] probabilityDensityFunction)
    {
        return material.scatteringSample(
            point, mediumOf(inBsdf), mediumOf(outBsdf), in,
            doRussianRoulette != 0, flags, x1, x2, probabilityDensityFunction);
    }

    public ColorRgb evaluate(
        SurfaceShadingPoint point,
        PhongBidirectionalScatteringDistributionFunction inBsdf,
        PhongBidirectionalScatteringDistributionFunction outBsdf,
        Vector3Dd in,
        Vector3Dd out,
        int flags)
    {
        return material.scatteringEvaluate(
            point, mediumOf(inBsdf), mediumOf(outBsdf),
            in, out, flags);
    }

    public void evaluateProbabilityDensityFunction(
        SurfaceShadingPoint point,
        PhongBidirectionalScatteringDistributionFunction inBsdf,
        PhongBidirectionalScatteringDistributionFunction outBsdf,
        Vector3Dd in,
        Vector3Dd out,
        int flags,
        double[] probabilityDensityFunction,
        double[] probabilityDensityFunctionRR)
    {
        material.scatteringDensity(
            point, mediumOf(inBsdf), mediumOf(outBsdf),
            in, out, flags,
            probabilityDensityFunction, probabilityDensityFunctionRR);
    }

    public ColorRgb bsdfEvalComponents(
        SurfaceShadingPoint point,
        PhongBidirectionalScatteringDistributionFunction inBsdf,
        PhongBidirectionalScatteringDistributionFunction outBsdf,
        Vector3Dd in,
        Vector3Dd out,
        int flags,
        ColorRgb[] colArray)
    {
        return material.scatteringEvaluateComponents(
            point, mediumOf(inBsdf), mediumOf(outBsdf),
            in, out, flags, colArray);
    }
}

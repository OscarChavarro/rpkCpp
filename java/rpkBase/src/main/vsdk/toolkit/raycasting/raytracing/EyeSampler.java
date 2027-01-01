/**
Just fills in the eye point in the node
*/

package vsdk.toolkit.raycasting.raytracing;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.elements.RayHitFlag;
import vsdk.toolkit.render.sampling.PathRayType;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;

public class EyeSampler extends Sampler {
    // Sample : newNode gets filled, others may change
    @Override
    public boolean
    sample(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        SimpleRaytracingPathNode prevNode,
        SimpleRaytracingPathNode thisNode,
        SimpleRaytracingPathNode newNode,
        double x1,
        double x2,
        double epsilon,
        boolean doRR,
        int flags)
    {
        if ( prevNode != null || thisNode != null ) {
            Logger.reportMessage(this, Logger.WARNING, "EyeSampler::sample", "Not first node in path ?!");
        }

        // Just fill in newNode with camera data. Appropriate pdf fields are set to 1

        newNode.setDepth(0); // We expect this to be the first node in an eye path
        newNode.setRayType(PathRayType.STOPS);

        // Choose eye : N/A
        // Choose point on eye : N/A

        // Fake a hit record
        RpkRayHit hit = newNode.hit;

        // Shading frame: X to the right of the image, Y downwards, Z the viewing direction
        final Vector3Dd eyePosition = camera.getEyePosition();
        final Vector3Dd right = camera.getLeft().multiply(-1.0);
        final Vector3Dd down = camera.getUp().multiply(-1.0);
        hit.init(null, eyePosition, camera.getFront(), null);
        hit.setNormal(camera.getFront());
        int newFlags = hit.getFlags() | RayHitFlag.NORMAL | RayHitFlag.SHADING_FRAME;
        hit.setFlags(newFlags);
        hit.setShadingFrame(right, down, camera.getFront());

        newNode.setNormal(newNode.hit.getNormal());
        newNode.setGeometricFactor(1.0);

        // outDir's not filled in
        newNode.setPdfFromPrev(1.0); // Differential eye area cancels out with computing the flux

        newNode.setPdfFromNext(0.0); // Eye cannot be hit accidentally, this pdf is never used

        newNode.useBsdf = null;
        newNode.inBsdf = null;
        newNode.outBsdf = null;

        // Component propagation
        newNode.setAccUsedComponents(0); // Eye had no accumulated comps.

        newNode.setAccumulatedRussianRouletteFactors(1.0); // No russian roulette

        return true;
    }

    @Override
    public double
    evalPDF(
        CameraRaySampler camera,
        SimpleRaytracingPathNode thisNode,
        SimpleRaytracingPathNode newNode,
        double epsilon,
        int flags,
        double[] probabilityDensityFunction,
        double[] probabilityDensityFunctionRR)
    {
        return 1.0;
    }
}

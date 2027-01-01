/**
Samples a random point on the view screen and traces the viewing ray.
*/

package vsdk.toolkit.raycasting.photonMap;

import vsdk.toolkit.common.color.ColorRgb;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.render.sampling.PathRayType;
import vsdk.toolkit.render.sampling.PathVertex;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.raycasting.raytracing.Sampler;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;

public class ScreenSampler extends Sampler {
    /**
newNode gets filled, others may change
*/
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
        Vector3Dd dir = new Vector3Dd();

        // Pre-condition2: 1. thisNode == eye 2. prevNode == nullptr 3. SetPixel called

        // Sample direction
        dir = camera.generateDirection(camera.getViewportXSize() * x1, camera.getViewportYSize() * x2);
        double distScreen2 = dir.lengthSquared();
        double distScreen = Math.sqrt(distScreen2);
        dir = dir.multiplyByInverse((double)distScreen, epsilon);

        double cosScreen = Math.abs(camera.getFront().dotProduct(dir));

        double pdfDir = ((1.0 / (camera.getViewPlaneWidth() * camera.getViewPlaneHeight())) * // 1 / Area screen
                         (distScreen2 / cosScreen));  // Spherical angle measure

        // Determine ray type
        thisNode.setRayType(PathRayType.STARTS);
        newNode.inBsdf = thisNode.outBsdf; // The camera can be placed in a medium

        // Transfer
        if ( !sampleTransfer(sceneQuery, sceneSceneQueryWorkspace, sceneBackground, thisNode, newNode, dir, pdfDir, epsilon) ) {
            thisNode.setRayType(PathRayType.STOPS);
            return false;
        }

        // "Bsdf" in thisNode

        // Potential is one for all directions through a pixel
        thisNode.setBsdfEval(new ColorRgb(1.0, 1.0, 1.0));

        // Make sure evaluation of eye components always includes the diff ref.
        thisNode.bsdfComp.Clear();
        thisNode.bsdfComp.Fill(thisNode.getBsdfEval(), ScatteringComponent.REFLECTION_DIFFUSE);

        // Component propagation
        thisNode.setUsedComponents(0); // The eye...
        newNode.setAccUsedComponents((thisNode.getAccUsedComponents() | thisNode.getUsedComponents()));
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
        double dist2;
        double dist;
        double cosA;
        double cosB;
        double pdf;
        Vector3Dd outDir = new Vector3Dd();

        // More efficient with extra params?
        outDir = newNode.hit.getPoint().subtract(thisNode.hit.getPoint());
        dist2 = outDir.lengthSquared();
        dist = Math.sqrt(dist2);
        outDir = outDir.multiplyByInverse((double)dist, epsilon);

        // probabilityDensityFunction = 1 / A_screen transformed to area measure
        cosA = thisNode.getNormal().dotProduct(outDir);

        // probabilityDensityFunction = 1/Apix * (r^2 / cos(dir, eyeNormal) * (cos(dir, patchNormal) / d^2)
        //                 |__> to spherical angle           |__> to area on patch

        // Three cosines : r^2 / cos = 1 / cos^3 since r is length
        // of viewing ray to the screen.
        pdf = 1.0 /
            (camera.getViewPlaneHeight() * camera.getViewPlaneWidth() * cosA * cosA * cosA);

        cosB = -newNode.getNormal().dotProduct(outDir);
        pdf = PathVertex.areaDensity(pdf, cosB, dist2);

        if ( probabilityDensityFunction != null && probabilityDensityFunction.length > 0 ) {
            probabilityDensityFunction[0] = pdf;
        }
        if ( probabilityDensityFunctionRR != null && probabilityDensityFunctionRR.length > 0 ) {
            probabilityDensityFunctionRR[0] = 1.0;
        }

        return pdf;
    }
}

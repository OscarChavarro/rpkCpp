/**
Generic class for samplers. Samplers operate on
path nodes and have to possible actions :
  - sample : fill in a new path node and evaluate bsdf's and pdf's
             where necessary.
  - connect : connect to sub-paths and evaluate the necessary
              bsdf's and pdf's.
*/

package vsdk.toolkit.raycasting.raytracing;

import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.elements.RayHitFlag;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.raycasting.common.PathRayType;
import vsdk.toolkit.raycasting.common.RayTools;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;

public abstract class Sampler {
    /**
    sample transfer generates a new point on a surface by ray tracing
    given a certain direction and the pdf for that direction
    The medium the ray is traveling through must be known and
    is given by newNode->inBsdf.
    The function fills in newNode: hit, normal, directions, pdf (area)
             geometry factor and depth  (rayType is un-touched)
    It returns false if no point was found when tracing a ray
    or if a shading normal anomaly occurs
    */
    protected boolean sampleTransfer(
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        SimpleRaytracingPathNode thisNode,
        SimpleRaytracingPathNode newNode,
        Vector3Dd dir,
        double pdfDir,
        double epsilon)
    {
        Ray ray = new Ray();
        ray = ray.withOrigin(thisNode.hit.getPoint());
        ray = ray.withDirection(dir);

        // Fill in depth
        newNode.depth = thisNode.depth + 1;
        newNode.rayType = PathRayType.STOPS;
        RpkRayHit hit = RayTools.findRayIntersection(
            sceneQuery,
            sceneSceneQueryWorkspace,
            ray,
            thisNode.hit.getPatch(),
            newNode.inBsdf,
            newNode.hit, epsilon);

        if ( hit == null ) {
            if ( sceneBackground != null ) {
                // Fill in path node for background
                newNode.hit.init(sceneBackground.bkgPatch, null, dir, null);
                newNode.inDirT = dir;
                newNode.inDirF = new Vector3Dd(dir.x(), dir.y(), dir.z());
                newNode.pdfFromPrev = pdfDir;
                newNode.geometricFactor = Math.abs(thisNode.hit.getNormal().dotProduct(newNode.inDirT));
                newNode.inBsdf = thisNode.outBsdf;
                newNode.useBsdf = null;
                newNode.outBsdf = null;
                newNode.rayType = PathRayType.ENVIRONMENT;
                int newFlags = newNode.hit.getFlags() | RayHitFlag.FRONT;
                newNode.hit.setFlags(newFlags);

                return true;
            } else {
                // if no background is present
                return false;
            }
        }

        if ( (hit.getFlags() & RayHitFlag.BACK) != 0 ) {
            // Back hit, invert normal (only happens when newNode->inBsdf != nullptr
            Vector3Dd normal = new Vector3Dd();
            normal = newNode.hit.getNormal().multiply(-1.0);
            newNode.hit.setNormal(normal);
        }

        newNode.inDirT = ray.getDirection();
        newNode.inDirF = newNode.inDirT.multiply(-1.0);

        // Check for shading normal vs. geometric normal errors
        if ( newNode.hit.getNormal().dotProduct(newNode.inDirF) < 0 ) {
            // Shading normal anomaly
            return false;
        }

        // Compute geometry factor cos(a)*cos(b)/r^2
        Vector3Dd tmpVec = new Vector3Dd();

        double cosA = Math.abs(thisNode.hit.getNormal().dotProduct(newNode.inDirT));
        double cosB = Math.abs(newNode.hit.getNormal().dotProduct(newNode.inDirT));
        tmpVec = newNode.hit.getPoint().subtract(thisNode.hit.getPoint());
        double dist2 = tmpVec.lengthSquared();

        if ( dist2 < epsilon ) {
            // Next node is useless, gives rise to numeric errors (Inf)
            return false;
        }

        newNode.geometricFactor = cosA * cosB / dist2; // Integrate over area !

        // Fill in probability
        newNode.pdfFromPrev = pdfDir * cosB / dist2;

        return true; // Transfer succeeded
    }

    // Sample : newNode gets filled, others may change
    //   Return true if the node was filled in, false if path Ends
    //   When path ends (absorption) the type of thisNode is adjusted to 'Ends'
    public abstract boolean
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
        int flags);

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
        double epsilon)
    {
        return sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, prevNode, thisNode, newNode, x1, x2, epsilon, false, ScatteringComponent.SCATTERING_ALL);
    }

    public abstract double
    evalPDF(
        CameraRaySampler camera,
        SimpleRaytracingPathNode thisNode,
        SimpleRaytracingPathNode newNode,
        double epsilon,
        int flags,
        double[] probabilityDensityFunction,
        double[] probabilityDensityFunctionRR);

    public double
    evalPDF(
        CameraRaySampler camera,
        SimpleRaytracingPathNode thisNode,
        SimpleRaytracingPathNode newNode,
        double epsilon)
    {
        return evalPDF(camera, thisNode, newNode, epsilon, ScatteringComponent.SCATTERING_ALL, null, null);
    }
}

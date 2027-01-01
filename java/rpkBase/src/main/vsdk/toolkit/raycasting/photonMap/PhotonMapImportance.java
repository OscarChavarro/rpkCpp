package vsdk.toolkit.raycasting.photonMap;

import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.mathCore.numericalAnalysis.pseudoRandomNumberGeneration.Rand48;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.raycasting.raytracing.Sampler;
import vsdk.toolkit.raycasting.raytracing.SamplerConfig;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;

/**
Importon tracing
*/
public class PhotonMapImportance {
    /**
Store a importon/poton. Some acceptance tests are performed first
**/
    private static boolean hasDiffuseOrGlossy(SimpleRaytracingPathNode node, double epsilon) {
        if ( node.hit.getPatch() != null && node.hit.getPatch().getMaterial() != null ) {
            PhongMaterial bsdf = node.hit.getPatch().getMaterial();
            return !PhotonMap.zeroAlbedo(bsdf, node.hit,
                ScatteringComponent.SCATTERING_DIFFUSE | ScatteringComponent.SCATTERING_GLOSSY, epsilon);
        } else {
            return false;
        }
    }

    private static boolean bounceDiffuseOrGlossy(SimpleRaytracingPathNode node) {
        int mask = ScatteringComponent.SCATTERING_DIFFUSE | ScatteringComponent.SCATTERING_GLOSSY;
        return (node.getUsedComponents() & mask) != 0;
    }

    private static boolean doImportanceStore(ImportanceMap map, SimpleRaytracingPathNode node, ColorRgb importance, double epsilon) {
        if ( PhotonMapImportance.hasDiffuseOrGlossy(node, epsilon) ) {
            double importanceF = (double)importance.average();
            double potentialF = 1.0;

            // Compute footprint
            double footprintF = 1.0;

            Importon importon = new Importon(node.hit.getPoint(), importanceF, potentialF, footprintF, node.getInDirF());

            return map.addPhoton(importon, node.hit.getNormal(), (short)0);
        } else {
            return false;
        }
    }

    // Returns whether a valid potential path was returned.
    private static boolean
    tracePotentialPath(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        PhotonMapState photonMapState,
        PhotonMapConfig photonMapConfig,
        double epsilon)
    {
        SimpleRaytracingPathNode path = photonMapConfig.biPath.eyePath;
        SamplerConfig scfg = photonMapConfig.eyeConfig;

        // Eye node
        // The C++ port passes drand48() twice as arguments and gcc evaluates
        // function arguments right to left: first draw is x2, second is x1.
        double eyeX2 = Rand48.drand48();
        double eyeX1 = Rand48.drand48();
        path = scfg.traceNode(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, path, eyeX1, eyeX2, ScatteringComponent.SCATTERING_ALL, epsilon);
        if ( path == null ) {
            return false;
        }
        photonMapConfig.biPath.eyePath = path;  // In case no nodes were present

        ColorRgb accImportance = new ColorRgb();  // Track importance along the ray
        accImportance = new ColorRgb(1.0, 1.0, 1.0);

        // Adjust importance for eye ray
        double factor = (double)(path.getGeometricFactor() / path.getPdfFromPrev());
        accImportance = accImportance.multiply(factor);

        boolean indirectImportance = false; // Can we store in the indirect importance map

        // New node
        path.ensureNext();
        SimpleRaytracingPathNode node = path.next();

        // Keep tracing nodes until sampling fails, store importons along the way

        double x1;
        double x2;

        x1 = Rand48.drand48();
        x2 = Rand48.drand48();

        int specFlags = ScatteringComponent.SCATTERING_SPECULAR;

        while ( scfg.traceNode(
            camera,
            sceneQuery,
            sceneSceneQueryWorkspace,
            sceneBackground,
            node,
            x1,
            x2,
            indirectImportance ? specFlags : ScatteringComponent.SCATTERING_ALL,
            epsilon
            ) != null ) {
            // Successful trace
            SimpleRaytracingPathNode prev = node.previous();

            // Determine scatter type
            boolean didDG = PhotonMapImportance.bounceDiffuseOrGlossy(prev);
            boolean tooClose = (node.getGeometricFactor() > photonMapState.gThreshold);

            if ( didDG && !tooClose ) {
                indirectImportance = true;
            }

            // Adjust importance
            accImportance = accImportance.multiply(prev.getBsdfEval());
            factor = (double)(node.getGeometricFactor() / node.getPdfFromPrev());
            accImportance = accImportance.multiply(factor);

            // Store in map
            ImportanceMap imap = indirectImportance ? photonMapConfig.importanceMap :
                                photonMapConfig.importanceCMap;
            if ( imap != null ) {
                PhotonMapImportance.doImportanceStore(imap, node, accImportance, epsilon);
            }

            // New node
            node.ensureNext();
            node = node.next();
            x1 = Rand48.drand48();
            x2 = Rand48.drand48();
        }

        return true;
    }

    public static void
    tracePotentialPaths(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        int numberOfPaths,
        PhotonMapState photonMapState,
        PhotonMapConfig photonMapConfig,
        double epsilon)
    {
        // Fill in config structures
        photonMapConfig.eyeConfig.maxDepth = 7; // Maximum of 4 specular bounces
        photonMapConfig.eyeConfig.minDepth = 3;

        for ( int i = 0; i < numberOfPaths; i++ ) {
            PhotonMapImportance.tracePotentialPath(
                camera,
                sceneQuery,
                sceneSceneQueryWorkspace,
                sceneBackground,
                photonMapState,
                photonMapConfig, epsilon);
        }

        photonMapConfig.eyeConfig.maxDepth = 1; // Back to NEE state
        photonMapConfig.eyeConfig.minDepth = 1;
    }
}

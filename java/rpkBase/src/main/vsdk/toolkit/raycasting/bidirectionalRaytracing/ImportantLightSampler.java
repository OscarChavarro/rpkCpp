package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.elements.RayHitFlag;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.render.sampling.PathRayType;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.raycasting.raytracing.NextEventSampler;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;

public class ImportantLightSampler extends NextEventSampler {
    private LightList lightList;

    public ImportantLightSampler(LightList inLightList) {
        lightList = inLightList;
    }

    @Override
    public boolean sample(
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
        double pdfLight;
        double pdfPoint;
        Patch light;
        Vector3Dd point = new Vector3Dd();

        // thisNode is NOT used or altered. If you want the nodes connected,
        // use the Connect method of a surface sampler and a light direction
        // sampler. Otherwise, pdf's cannot be calculated
        // Visibility is NOT determined here!
        newNode.setDepth(0);
        newNode.setRayType(PathRayType.STOPS);
        newNode.useBsdf = null;
        newNode.inBsdf = null;
        newNode.outBsdf = null;
        newNode.setGeometricFactor(1.0);

        // Choose light
        if ( lightList == null ) {
            return false;
        }

        double[] localX1 = new double[] {x1};
        double[] outPdfLight = new double[] {0.0};
        if ( (thisNode.hit.getFlags() & RayHitFlag.BACK) != 0 ) {
            if ( thisNode.outBsdf == null ) {
                Vector3Dd invNormal = new Vector3Dd();

                invNormal = thisNode.getNormal().multiply(-1.0);

                Vector3Dd position = thisNode.hit.getPoint();
                light = lightList.sampleImportant(position, invNormal, localX1, outPdfLight, epsilon);
            } else {
                // No (important) light sampling inside a material
                light = null;
            }
        } else {
            if ( thisNode.inBsdf == null ) {
                Vector3Dd position = thisNode.hit.getPoint();
                light = lightList.sampleImportant(position, thisNode.getNormal(), localX1, outPdfLight, epsilon);
            } else {
                light = null;
            }
        }

        x1 = localX1[0];
        pdfLight = outPdfLight[0];

        if ( light == null ) {
            // No light found
            return false;
        }

        // Choose point (uniform for real, sampled for background)
        if ( light.hasZeroVertices() ) {
            double[] pdf = new double[] {0.0};
            Vector3Dd dir = new Vector3Dd(0.0, 0.0, 0.0);

            if ( light.getMaterial() != null && light.getMaterial().hasEmission() ) {
                dir = light.getMaterial().emissionSample(null, flags, x1, x2, null, pdf);
            }

            point = thisNode.hit.getPoint().add(dir);   // fake hit at distance 1!

            newNode.hit.init(light, point, null, light.getMaterial());

            // fill in directions
            newNode.setInDirT(dir.multiply(-1.0));
            newNode.setInDirF(dir);
            newNode.setNormal(dir);

            pdfPoint = pdf[0]; // Every direction corresponds to 1 point
        } else {
            point = light.uniformPoint(x1, x2);

            pdfPoint = 1.0 / light.getArea();

            // Light position and value are known now

            // Fake a hit record
            newNode.hit.init(light, point, light.getNormal(), light.getMaterial());
            Vector3Dd[] normal = {new Vector3Dd()};
            newNode.hit.shadingNormal(normal, epsilon);
            newNode.hit.setNormal(normal[0]);
            newNode.setNormal(newNode.hit.getNormal());
        }

        // outDir's, geometricFactor not filled in yet (light direction sampler does this)

        newNode.setPdfFromPrev(pdfLight * pdfPoint);

        return true;
    }

    @Override
    public double evalPDF(
        CameraRaySampler camera,
        SimpleRaytracingPathNode thisNode,
        SimpleRaytracingPathNode newNode,
        double epsilon,
        int flags,
        double[] pdf,
        double[] pdfRR)
    {
        double localPdf;
        double pdfDir;

        // The light point is in NEW NODE !!
        if ( lightList == null ) {
            return 0.0;
        }
        Vector3Dd newPosition = newNode.hit.getPoint();
        Vector3Dd thisPosition = thisNode.hit.getPoint();
        localPdf = lightList.evalPdfImportant(
            newNode.hit.getPatch(),
            newPosition,
            thisPosition,
            thisNode.getNormal(), epsilon);

        // Prob for choosing this point(/direction)
        if ( newNode.hit.getPatch().hasZeroVertices() ) {
            // virtual patch has no area!
            // choosing newPosition point == choosing newPosition dir --> use pdf from evalEdf
            if ( newNode.hit.getPatch().getMaterial() == null || !newNode.hit.getPatch().getMaterial().hasEmission() ) {
                pdfDir = 0.0;
            } else {
                double[] outPdfDir = new double[] {0.0};
                newNode.hit.getPatch().getMaterial().emissionEvaluate(
                    null,
                    newNode.getInDirF(),
                    ScatteringComponent.DIFFUSE | ScatteringComponent.GLOSSY | ScatteringComponent.SPECULAR,
                    outPdfDir);
                pdfDir = outPdfDir[0];
            }

            localPdf *= pdfDir;
        } else {
            // Normal patch, choosing point uniformly
            if ( localPdf >= epsilon && newNode.hit.getPatch().getArea() > epsilon ) {
                localPdf = localPdf / newNode.hit.getPatch().getArea();
            } else {
                localPdf = 0.0;
            }
        }

        if ( pdf != null && pdf.length > 0 ) {
            pdf[0] = localPdf;
        }
        if ( pdfRR != null && pdfRR.length > 0 ) {
            pdfRR[0] = 1.0;
        }

        return localPdf;
    }
}

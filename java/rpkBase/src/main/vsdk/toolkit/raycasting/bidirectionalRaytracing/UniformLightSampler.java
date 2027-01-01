package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.environment.material.SurfaceShadingPoint;
import vsdk.toolkit.render.sampling.PathRayType;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.raycasting.raytracing.NextEventSampler;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;

public class UniformLightSampler extends NextEventSampler {
    private LightList lightList;
    private LightListIterator iterator;
    private Patch currentPatch;
    private boolean unitsActive;

    public UniformLightSampler(LightList inLightList) {
        lightList = inLightList;

        // if(gLightList)
        // iterator = new CLightList_Iter(*gLightList);
        iterator = null;
        currentPatch = null;
        unitsActive = false;
    }

    @Override
    public boolean ActivateFirstUnit() {
        if ( lightList == null ) {
            return false;
        }

        if ( iterator == null ) {
            iterator = new LightListIterator(lightList);
        }

        currentPatch = iterator.First(lightList);

        if ( currentPatch != null ) {
            unitsActive = true;
            return true;
        } else {
            return false;
        }
    }

    @Override
    public boolean ActivateNextUnit() {
        currentPatch = iterator.Next();
        return (currentPatch != null);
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
        if ( unitsActive ) {
            if ( currentPatch != null ) {
                light = currentPatch;
                pdfLight = 1.0;
            } else {
                Logger.reportMessage(this, Logger.WARNING, "sample Unit Light Node", "No valid light selected");
                return false;
            }
        } else {
            if ( lightList == null ) {
                Logger.reportMessage(this, Logger.WARNING, "FillLightNode", "No light list available");
                return false;
            }
            double[] localX1 = new double[] {x1};
            double[] outPdfLight = new double[] {0.0};
            light = lightList.sample(localX1, outPdfLight);
            x1 = localX1[0];
            pdfLight = outPdfLight[0];

            if ( light == null ) {
                Logger.reportMessage(this, Logger.WARNING, "FillLightNode", "No light found");
                return false;
            }
        }

        // Choose point (uniform for real, sampled for background)
        if ( light.hasZeroVertices() ) {
            double[] pdf = new double[] {0.0};
            Vector3Dd dir = new Vector3Dd(0.0, 0.0, 0.0);

            if ( light.getMaterial() != null && light.getMaterial().hasEmission() ) {
                boolean[] shadingPointOk = {false};
                SurfaceShadingPoint thisShadingPoint = thisNode.hit.shadingPoint(shadingPointOk, epsilon);
                if ( !shadingPointOk[0] ) {
                    return false;
                }
                dir = light.getMaterial().emissionSample(thisShadingPoint, flags, x1, x2, null, pdf);
            }

            point = thisNode.hit.getPoint().subtract(dir); // Fake hit at distance 1!

            newNode.hit.init(light, point, null, light.getMaterial());

            // Fill in directions
            newNode.setInDirT(dir.multiply(-1.0));
            newNode.setInDirF(dir);
            newNode.setNormal(dir);

            pdfPoint = pdf[0];   // every direction corresponds to 1 point
        } else {
            point = light.uniformPoint(x1, x2);
            pdfPoint = 1.0 / light.getArea();

            // Fake a hit record
            newNode.hit.init(light, point, light.getNormal(), light.getMaterial());
            Vector3Dd[] normal = {new Vector3Dd()};
            newNode.hit.shadingNormal(normal, epsilon);
            newNode.hit.setNormal(normal[0]);
            newNode.setNormal(newNode.hit.getNormal());
        }

        // inDir's not filled in
        newNode.setPdfFromPrev(pdfLight * pdfPoint);

        // Component propagation
        newNode.setAccUsedComponents(0); // Light has no accumulated comps.

        newNode.setAccumulatedRussianRouletteFactors(1.0);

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

        // The light point is in NEW NODE!
        if ( unitsActive ) {
            localPdf = 1.0;
        } else {
            if ( lightList == null ) {
                return 0.0;
            }
            Vector3Dd position = newNode.hit.getPoint();
            localPdf = lightList.evalPdf(newNode.hit.getPatch(), position, epsilon);
        }

        // Prob for choosing this point(/direction)
        if ( newNode.hit.getPatch().hasZeroVertices() ) {
            // virtual patch has no area!
            // choosing a point == choosing a dir --> use pdf from evalEdf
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

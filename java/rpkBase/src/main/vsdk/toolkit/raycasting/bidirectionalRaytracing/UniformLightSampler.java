package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.environment.material.SurfaceShadingPoint;
import vsdk.toolkit.raycasting.common.PathRayType;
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

        newNode.m_depth = 0;
        newNode.m_rayType = PathRayType.STOPS;

        newNode.m_useBsdf = null;
        newNode.m_inBsdf = null;
        newNode.m_outBsdf = null;
        newNode.m_G = 1.0;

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
                SurfaceShadingPoint thisShadingPoint = thisNode.m_hit.shadingPoint(shadingPointOk, epsilon);
                if ( !shadingPointOk[0] ) {
                    return false;
                }
                dir = light.getMaterial().emissionSample(thisShadingPoint, flags, x1, x2, null, pdf);
            }

            point = thisNode.m_hit.getPoint().subtract(dir); // Fake hit at distance 1!

            newNode.m_hit.init(light, point, null, light.getMaterial());

            // Fill in directions
            newNode.m_inDirT = dir.multiply(-1.0);
            newNode.m_inDirF = dir;
            newNode.m_normal = dir;

            pdfPoint = pdf[0];   // every direction corresponds to 1 point
        } else {
            point = light.uniformPoint(x1, x2);
            pdfPoint = 1.0 / light.getArea();

            // Fake a hit record
            newNode.m_hit.init(light, point, light.getNormal(), light.getMaterial());
            Vector3Dd[] normal = {new Vector3Dd()};
            newNode.m_hit.shadingNormal(normal, epsilon);
            newNode.m_hit.setNormal(normal[0]);
            newNode.m_normal = newNode.m_hit.getNormal();
        }

        // inDir's not filled in
        newNode.m_pdfFromPrev = pdfLight * pdfPoint;

        // Component propagation
        newNode.m_accUsedComponents = 0; // Light has no accumulated comps.

        newNode.accumulatedRussianRouletteFactors = 1.0;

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
            Vector3Dd position = newNode.m_hit.getPoint();
            localPdf = lightList.evalPdf(newNode.m_hit.getPatch(), position, epsilon);
        }

        // Prob for choosing this point(/direction)
        if ( newNode.m_hit.getPatch().hasZeroVertices() ) {
            // virtual patch has no area!
            // choosing a point == choosing a dir --> use pdf from evalEdf
            if ( newNode.m_hit.getPatch().getMaterial() == null || !newNode.m_hit.getPatch().getMaterial().hasEmission() ) {
                pdfDir = 0.0;
            } else {
                double[] outPdfDir = new double[] {0.0};
                newNode.m_hit.getPatch().getMaterial().emissionEvaluate(
                    null,
                    newNode.m_inDirF,
                    ScatteringComponent.DIFFUSE | ScatteringComponent.GLOSSY | ScatteringComponent.SPECULAR,
                    outPdfDir);
                pdfDir = outPdfDir[0];
            }

            localPdf *= pdfDir;
        } else {
            // Normal patch, choosing point uniformly
            if ( localPdf >= epsilon && newNode.m_hit.getPatch().getArea() > epsilon ) {
                localPdf = localPdf / newNode.m_hit.getPatch().getArea();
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

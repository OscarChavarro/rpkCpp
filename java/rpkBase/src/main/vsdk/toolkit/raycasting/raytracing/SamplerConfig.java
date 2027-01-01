/**
A configuration structure, that determines the sampling
procedure of a monte carlo ray tracing like algorithm
*/

package vsdk.toolkit.raycasting.raytracing;

import vsdk.toolkit.mathCore.numericalAnalysis.pseudoRandomNumberGeneration.Rand48;

import java.util.concurrent.ThreadLocalRandom;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.environment.material.SurfaceShadingPoint;
import vsdk.toolkit.render.sampling.PathRayType;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences.Niederreiter31;
import vsdk.toolkit.scene.RpkBackground;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;

public class SamplerConfig {
    public Sampler pointSampler;  // Samples first point
    public Sampler dirSampler; // Samples first direction
    public SurfaceSampler surfaceSampler; // Samples on surfaces
    public NextEventSampler neSampler; // Samples last point separately for next event

    public boolean useQMC;
    public int qmcDepth;
    public long[] qmcSeed;

    public int minDepth;
    public int maxDepth;

    public SamplerConfig() {
        clearVars();
        init();
    }

    public void clearVars() {
        pointSampler = null;
        dirSampler = null;
        surfaceSampler = null;
        neSampler = null;
        qmcSeed = null;
    }

    public void releaseVars() {
        pointSampler = null;
        dirSampler = null;
        surfaceSampler = null;
        neSampler = null;
        qmcSeed = null;
    }

    public void init() {
        init(false, 0);
    }

    public void init(boolean inUseQmc, int inQmcDepth) {
        useQMC = inUseQmc;
        qmcDepth = inQmcDepth;

        if ( useQMC ) {
            qmcSeed = new long[qmcDepth];

            for ( int i = 0; i < qmcDepth; i++ ) {
                qmcSeed[i] = ThreadLocalRandom.current().nextLong(0L, Integer.MAX_VALUE);
                System.out.printf("Seed %d\n", qmcSeed[i]);

                // Every possible path depth gets its own qmc seed to prevent correlation
            }
        } else {
            qmcSeed = null;
        }
    }

    // Generate two random numbers. Depth needed for QMC sampling
    public void getRand(int depth, double[] x1, double[] x2) {
        if ( x1 == null || x1.length == 0 || x2 == null || x2.length == 0 ) {
            return;
        }

        if ( !useQMC || depth >= qmcDepth ) {
            x1[0] = Rand48.drand48();
            x2[0] = Rand48.drand48();
        } else {
            // Niederreiter
            if ( depth == 0 || depth == 2 ) {
                x1[0] = Rand48.drand48();
                x2[0] = Rand48.drand48();
            } else if ( depth == 1 ) {
                final Niederreiter31 niederreiter = new Niederreiter31();
                final int[] nrs = new int[niederreiter.getDimension()];
                niederreiter.getPoint((int)qmcSeed[1]++, nrs);
                x1[0] = niederreiter.toUnitInterval(nrs[0]);
                x2[0] = niederreiter.toUnitInterval(nrs[1]);
            } else {
                System.out.printf("Hmmmm MD %d D%d\n", qmcDepth, depth);
                x1[0] = Rand48.drand48();
                x2[0] = Rand48.drand48();
            }
        }
    }

    /**
    Trace a new node, given two random numbers
    The correct sampler is chosen depending on the current
    path depth.
    RETURNS:
      if sampling ok: nextNode or a newly allocated node if nextNode == nullptr
      if sampling fails: nullptr
    */
    public SimpleRaytracingPathNode
    traceNode(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        SimpleRaytracingPathNode nextNode,
        double x1,
        double x2,
        int flags,
        double epsilon)
    {
        SimpleRaytracingPathNode lastNode;

        if ( nextNode == null ) {
            nextNode = new SimpleRaytracingPathNode();
        }

        lastNode = nextNode.previous();

        if ( lastNode == null ) {
            // Fill in first node
            if ( !pointSampler.sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, null, null, nextNode, x1, x2, epsilon) ) {
                Logger.reportMessage(this, Logger.WARNING, "SamplerConfig::traceNode", "Point sampler failed");
                return null;
            }
        } else if ( lastNode.getDepth() == 0 ) {
            // Fill in second node : dir sampler
            if ( (lastNode.getDepth() + 1) < maxDepth ) {
                if ( !dirSampler.sample(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, null, lastNode, nextNode, x1, x2, epsilon) ) {
                    // No point !
                    lastNode.setRayType(PathRayType.STOPS);
                    return null;
                }
            } else {
                lastNode.setRayType(PathRayType.STOPS);
                return null;
            }
        } else {
            // In the middle of a path
            if ( (lastNode.getDepth() + 1) < maxDepth ) {
                if ( !surfaceSampler.sample(
                    camera,
                    sceneQuery,
                    sceneSceneQueryWorkspace,
                    sceneBackground,
                    lastNode.previous(),
                    lastNode,
                    nextNode,
                    x1,
                    x2,
                    epsilon,
                    lastNode.getDepth() >= minDepth,
                    flags) ) {
                    lastNode.setRayType(PathRayType.STOPS);
                    return null;
                }
            } else {
                lastNode.setRayType(PathRayType.STOPS);
                return null;
            }
        }

        // We're sure that nextNode contains a new sampled point
        if ( nextNode.getDepth() > 0 ) {
            // Lights and cam reside in vacuum
            nextNode.assignBsdfAndNormal();
        }

        return nextNode;
    }

    public SimpleRaytracingPathNode
    tracePath(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        SimpleRaytracingPathNode nextNode,
        double epsilon,
        int flags)
    {
        double[] x1 = new double[1];
        double[] x2 = new double[1];

        if ( nextNode == null || nextNode.previous() == null ) {
            getRand(0, x1, x2);
        } else {
            getRand(nextNode.previous().getDepth() + 1, x1, x2);
        }

        nextNode = traceNode(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nextNode, x1[0], x2[0], flags, epsilon);

        boolean continueTrace = nextNode != null;
        if ( continueTrace && sceneBackground != null && nextNode.ends() ) {
            continueTrace = false;
        }

        if ( continueTrace ) {
            nextNode.ensureNext();

            // Recursive call
            tracePath(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nextNode.next(), epsilon, flags);
        }

        return nextNode;
    }

    public SimpleRaytracingPathNode
    tracePath(
        CameraRaySampler camera,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneSceneQueryWorkspace,
        RpkBackground sceneBackground,
        SimpleRaytracingPathNode nextNode,
        double epsilon)
    {
        return tracePath(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, nextNode, epsilon, ScatteringComponent.SCATTERING_ALL);
    }

    /**
    pathNodeConnect : this is a flexible function for connecting
    path nodes.

    IN : 2 nodes are needed. nodeE and nodeL are going to be connected
         Visibility is NOT checked !

         nodeE must be the node in an EYE sub-path
         nodeL must be the node in a LIGHT sub-path

         config determines the samplers used to generate the paths.
         These samplers are needed for pdf evaluations

         Flags determine what needs to be computed. See the flag definitions

         pDirEl, when not null, is a one-element output holder

    OUT : geometry factor is returned (not filled in cause it would overwrite
          other geometries !)
    */
    public static double
    pathNodeConnect(
        CameraRaySampler camera,
        SimpleRaytracingPathNode nodeX,
        SimpleRaytracingPathNode nodeY,
        SamplerConfig eyeConfig,
        SamplerConfig lightConfig,
        int flags,
        double epsilon,
        int bsdfFlagsE,
        int bsdfFlagsL,
        Vector3Dd[] pDirEl)
    {
        SimpleRaytracingPathNode nodeEP; // previous nodes
        SimpleRaytracingPathNode nodeLP;
        double[] pdf = new double[1];
        double[] pdfRR = new double[1];
        double dist2;
        double dist;
        double geom;
        Vector3Dd dirLE = new Vector3Dd();
        Vector3Dd dirEL = new Vector3Dd();

        dirEL = nodeY.hit.getPoint().subtract(nodeX.hit.getPoint());
        dist2 = dirEL.lengthSquared();
        dist = Math.sqrt(dist2);
        dirEL = dirEL.multiplyByInverse((double)dist, epsilon);
        dirLE = dirEL.multiply(-1.0);

        if ( pDirEl != null ) {
            pDirEl[0] = dirEL;
        }

        // Always test the FOLLOW NEXT flags!
        nodeEP = nodeX.previous();
        nodeLP = nodeY.previous();

        if ( (flags & SampleConnectionFlags.CONNECT_EL) != 0 ) {
            // pdf (E->L)

            // Determine the sampler
            if ( nodeX.getDepth() < (eyeConfig.maxDepth - 1) ) {
                if ( nodeEP == null ) {
                    // nodeE is the eye -> use the pixel sampler !
                    // -- Which pixel?
                    pdf[0] = eyeConfig.dirSampler.evalPDF(camera, nodeX, nodeY, epsilon);
                    pdfRR[0] = 1.0;
                } else {
                    eyeConfig.surfaceSampler.evalPDF(camera, nodeX, nodeY, epsilon, bsdfFlagsE, pdf, pdfRR);
                }
            } else {
                pdf[0] = 0.0;
                pdfRR[0] = 0.0; // Light point cannot be generated from eye sub-path
            }

            nodeY.setPdfFromNext(pdf[0]);
            nodeY.setRrPdfFromNext(pdfRR[0]);

            if ( ((flags & SampleConnectionFlags.FILL_OTHER_PDF) != 0) && (nodeLP != null) ) {
                if ( nodeX.getDepth() < (eyeConfig.maxDepth - 2) ) {
                    lightConfig.surfaceSampler.EvalPDFPrev(nodeX, nodeY, nodeLP,
                                                           bsdfFlagsE,
                                                           pdf, pdfRR, epsilon);
                } else {
                    // nodeLP is too many bounces from the light
                    pdf[0] = 0.0;
                    pdfRR[0] = 0.0;
                }

                nodeLP.setPdfFromNext(pdf[0]);
                nodeLP.setRrPdfFromNext(pdfRR[0]);
            }
        }

        if ( (flags & SampleConnectionFlags.CONNECT_LE) != 0 ) {
            // pdf (L->E)

            if ( nodeY.getDepth() < (lightConfig.maxDepth - 1) ) {
                // Determine the sampler

                if ( nodeLP == null ) {
                    // nodeE is the light point -> use the dir sampler!
                    pdf[0] = lightConfig.dirSampler.evalPDF(camera, nodeY, nodeX, epsilon);
                    pdfRR[0] = 1.0;
                } else {
                    lightConfig.surfaceSampler.evalPDF(camera, nodeY, nodeX, epsilon, bsdfFlagsL, pdf, pdfRR);
                }
            } else {
                pdf[0] = 0.0;
                pdfRR[0] = 0.0; // Eye point cannot be generated from light sub-path
            }

            nodeX.setPdfFromNext(pdf[0]);
            nodeX.setRrPdfFromNext(pdfRR[0]);

            if ( ((flags & SampleConnectionFlags.FILL_OTHER_PDF) != 0) && (nodeEP != null) ) {
                if ( nodeY.getDepth() < (lightConfig.maxDepth - 2) ) {
                    lightConfig.surfaceSampler.EvalPDFPrev(nodeY, nodeX, nodeEP,
                                                           bsdfFlagsL,
                                                           pdf, pdfRR, epsilon);
                } else {
                    // nodeEP is too many bounces from the light
                    pdf[0] = 0.0;
                    pdfRR[0] = 0.0;
                }

                nodeEP.setPdfFromNext(pdf[0]);
                nodeEP.setRrPdfFromNext(pdfRR[0]);
            }
        }

        // The bsdf in E and L are ALWAYS filled in

        // bsdf(EP->E->L)
        if ( nodeEP == null ) {
            // Eye
            nodeX.setBsdfEval(new ColorRgb(1.0, 1.0, 1.0));
            nodeX.bsdfComp.Clear();
            nodeX.bsdfComp.Fill(nodeX.getBsdfEval(), ScatteringComponent.REFLECTION_DIFFUSE);
        } else {
            nodeX.setBsdfEval(eyeConfig.surfaceSampler.DoBsdfEval(
                nodeX.useBsdf,
                nodeX.hit,
                nodeX.inBsdf,
                nodeX.outBsdf,
                nodeX.getInDirF(),
                dirEL,
                bsdfFlagsE,
                nodeX.bsdfComp, epsilon));
        }

        // bsdf LP->L->E reciprocity assumed!
        if ( nodeLP == null ) {
            // nodeL is  light source
            if ( nodeY.hit.getMaterial() == null || !nodeY.hit.getMaterial().hasEmission() ) {
                nodeY.setBsdfEval(new ColorRgb());
            } else {
                boolean[] shadingPointOk = {false};
                SurfaceShadingPoint lightShadingPoint = nodeY.hit.shadingPoint(shadingPointOk, epsilon);
                if ( !shadingPointOk[0] ) {
                    nodeY.setBsdfEval(new ColorRgb(0.0, 0.0, 0.0));
                } else {
                    nodeY.setBsdfEval(new ColorRgb(nodeY.hit.getMaterial().emissionEvaluate(
                        lightShadingPoint, dirLE, bsdfFlagsL, null)));
                }
            }
            nodeY.bsdfComp.Clear();
            nodeY.bsdfComp.Fill(nodeY.getBsdfEval(), ScatteringComponent.REFLECTION_DIFFUSE);
        } else {
            nodeY.setBsdfEval(lightConfig.surfaceSampler.DoBsdfEval(
                nodeY.useBsdf,
                nodeY.hit,
                nodeY.inBsdf, nodeY.outBsdf,
                nodeY.getInDirF(), dirLE,
                bsdfFlagsL,
                nodeY.bsdfComp, epsilon));
        }

        double cosA = -dirEL.dotProduct(nodeY.getNormal());
        geom = Math.abs(cosA * nodeX.getNormal().dotProduct(dirEL) / dist2);

        // Geom is always positive !  Visibility checking cannot be done
        // by checking cos signs because materials can be refractive.

        return geom;
    }

    public static double
    pathNodeConnect(
        CameraRaySampler camera,
        SimpleRaytracingPathNode nodeX,
        SimpleRaytracingPathNode nodeY,
        SamplerConfig eyeConfig,
        SamplerConfig lightConfig,
        int flags,
        Vector3Dd[] pDirEl,
        double epsilon)
    {
        return pathNodeConnect(
            camera,
            nodeX,
            nodeY,
            eyeConfig,
            lightConfig,
            flags,
            epsilon,
            ScatteringComponent.SCATTERING_ALL,
            ScatteringComponent.SCATTERING_ALL,
            pDirEl);
    }
}

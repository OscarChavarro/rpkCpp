/**
All kind of form factor computations
*/

package vsdk.toolkit.galerkin.formFactors;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.common.linealAlgebra.Matrix2x2;
import vsdk.toolkit.environment.geometry.elements.Numeric;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.statistics.RenderRayStatistics;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinBasis;
import vsdk.toolkit.galerkin.configuration.GalerkinClusteringStrategy;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinRole;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.galerkin.hierarchicalModel.Interaction;
import vsdk.toolkit.galerkin.shaftCulling.ShadowCache;
import vsdk.toolkit.galerkin.hierarchicalModel.FormFactorWorkspace;
import vsdk.toolkit.environment.geometry.elements.RayHitFlag;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureRule;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneQueryWorkspace;
import vsdk.toolkit.skin.RpkGeometry;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.geometry.elements.RayExclusionSet;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;

public class FormFactorStrategy {
    private static boolean cachedShadowTest(
        ShadowCache shadowCache,
        Ray ray,
        double shortenedDistance,
        RayExclusionSet exclusions,
        FormFactorWorkspace workspace,
        double epsilon) {
        double[] distance = workspace.getKernelDistance();
        distance[0] = shortenedDistance;
        return shadowCache.cacheHit(ray, distance, workspace.getKernelHitStore(), exclusions, workspace.getPatchWorkspace(), epsilon) != null;
    }

    private static RpkRayHit shadowTestDiscretization(
        Ray ray,
        ArrayList<RpkGeometry> geometrySceneList,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneQueryWorkspace,
        ShadowCache shadowCache,
        double minimumDistance,
        RpkRayHit hitStore,
        boolean isSceneGeometry,
        boolean isClusteredGeometry,
        RayExclusionSet exclusions,
        FormFactorWorkspace workspace,
        double epsilon)
    {
        RenderRayStatistics shadowStatistics = workspace.getShadowStatistics();
        shadowStatistics.recordShadowRay();
        double[] dist = workspace.getShadowTestDistance();
        dist[0] = minimumDistance;
        RpkRayHit hit = shadowCache.cacheHit(ray, dist, hitStore, exclusions, workspace.getPatchWorkspace(), epsilon);
        if ( hit != null ) {
            shadowStatistics.recordShadowCacheHit();
            return hit;
        }

        if ( !isClusteredGeometry && !isSceneGeometry ) {
            hit = RpkGeometry.listDiscretizationIntersect(
                geometrySceneList,
                ray,
                epsilon * dist[0],
                dist,
                RayHitFlag.FRONT | RayHitFlag.ANY,
                hitStore,
                exclusions, epsilon);
        }
        else {
            hit = sceneQuery.intersect(
                ray,
                epsilon * dist[0],
                dist,
                RayHitFlag.FRONT | RayHitFlag.ANY,
                hitStore,
                exclusions,
                sceneQueryWorkspace);
        }

        if ( hit != null ) {
            shadowCache.addToShadowCache(hit.getPatch());
        }
        return hit;
    }

    /**
Warns that two cubature nodes of an element pair are too close to interact
*/
    public static void reportNodesTooClose(GalerkinElement receiverElement, GalerkinElement sourceElement) {
        Logger.reportMessage(null, Logger.WARNING, "evaluatePointsPairKernel", String.format("Nodes too close too each other (receiver id %d, source id %d)", receiverElement.getId(), sourceElement.getId()));
    }

    /**
This routine determines the cubature rule to be used on the given element
and computes the positions on the elements patch that correspond to the nodes
of the cubature rule on the element. The role (RECEIVER or SOURCE) is only
relevant for surface elements
*/
    @SuppressWarnings("unused")
    private static void determineNodes(
        GalerkinElement element,
        GalerkinRole role,
        GalerkinState galerkinState,
        CubatureRule[] cr,
        Vector3Dd[] x)
    {
        if ( element.isCluster() ) {
            cr[0] = galerkinState.getClusterRule();
            AxisAlignedBoundingBox bb = AxisAlignedBoundingBox.empty();
            bb = element.bounds(bb);
            double dx = bb.extent(0);
            double dy = bb.extent(1);
            double dz = bb.extent(2);
            double minX = bb.getMin().x();
            double minY = bb.getMin().y();
            double minZ = bb.getMin().z();
            for ( int k = 0; k < cr[0].getNumberOfNodes(); k++ ) {
                x[k] = new Vector3Dd(minX + (double)(cr[0].getU(k) * dx), minY + (double)(cr[0].getV(k) * dy), minZ + (double)(cr[0].getT(k) * dz));
            }
            return;
        }

        switch ( element.getPatch().getNumberOfVertices() ) {
            case 3:
                cr[0] = (role == GalerkinRole.RECEIVER)
                    ? galerkinState.getReceiverTriangleCubatureRule()
                    : galerkinState.getSourceTriangleCubatureRule();
                break;
            case 4:
                cr[0] = (role == GalerkinRole.RECEIVER)
                    ? galerkinState.getReceiverQuadCubatureRule()
                    : galerkinState.getSourceQuadCubatureRule();
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "determineNodes", "Can only handle triangular and quadrilateral patches");
        }

        Matrix2x2 topTransform = element.getTransformToParent() != null ? element.topTransform() : null;
        boolean hasTopTransform = topTransform != null;

        for ( int k = 0; cr[0] != null && k < cr[0].getNumberOfNodes(); k++ ) {
            Vector2Dd node = new Vector2Dd((double)cr[0].getU(k), (double)cr[0].getV(k));
            if ( hasTopTransform ) {
                node = topTransform.transformPoint(node);
            }
            x[k] = element.getPatch().uniformPoint(node.x(), node.y());
        }
    }

    private static double evaluatePointsPairKernel(
        ShadowCache shadowCache,
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneQueryWorkspace,
        Vector3Dd x,
        Vector3Dd y,
        GalerkinElement receiverElement,
        GalerkinElement sourceElement,
        ArrayList<RpkGeometry> shadowGeometryList,
        boolean isSceneGeometry,
        boolean isClusteredGeometry,
        GalerkinState galerkinState,
        RayExclusionSet exclusions,
        FormFactorWorkspace workspace,
        double epsilon)
    {
        // Trace the ray from source to receiver (y to x) to handle one-sided surfaces correctly
        Ray ray = Ray.fromAffine(y, x.subtract(y));
        double distance = ray.getDirection().length();

        // Don't allow too nearby nodes to interact
        if ( distance < epsilon ) {
            if ( !workspace.deferNodesTooClose(receiverElement, sourceElement) ) {
                reportNodesTooClose(receiverElement, sourceElement);
            }
            return 0.0;
        }
        ray = ray.withDirection(ray.getDirection().multiplyByInverse((double)distance, epsilon));

        double cosThetaY;
        if ( sourceElement.isCluster() ) {
            cosThetaY = 0.25;
        }
        else {
            cosThetaY = ray.getDirection().dotProduct(sourceElement.getPatch().getNormal());
            if ( cosThetaY <= 0.0 ) {
                return 0.0;
            }
        }

        double cosThetaX;
        if ( receiverElement.isCluster() ) {
            cosThetaX = 0.25;
        }
        else {
            cosThetaX = -ray.getDirection().dotProduct(receiverElement.getPatch().getNormal());
            if ( cosThetaX <= 0.0 ) {
                return 0.0;
            }
        }

        double formFactorKernelTerm = cosThetaX * cosThetaY / (Math.PI * distance * distance);
        double shortenedDistance = (double)(distance * (1.0 - epsilon));

        double visibilityFactor;
        if ( shadowGeometryList == null || shadowGeometryList.isEmpty() ) {
            visibilityFactor = 1.0;
        }
        else if ( galerkinState.multiResolutionVisibility == 0 ) {
            RpkRayHit hitStore = workspace.getKernelHitStore();
            RpkRayHit h = shadowTestDiscretization(
                ray,
                shadowGeometryList,
                sceneQuery,
                sceneQueryWorkspace,
                shadowCache,
                shortenedDistance,
                hitStore,
                isSceneGeometry,
                isClusteredGeometry,
                exclusions,
                workspace, epsilon);
            visibilityFactor = (h == null) ? 1.0 : 0.0;
        }
        else if ( cachedShadowTest(shadowCache, ray, shortenedDistance, exclusions, workspace, epsilon) ) {
            visibilityFactor = 0.0;
        }
        else {
            double minimumFeatureSize = 2.0
                * (double)Math.sqrt(galerkinState.getSceneRadiometry().getTotalArea() * galerkinState.relMinElemArea / Math.PI);
            visibilityFactor = FormFactorClusteredStrategy.geomListMultiResolutionVisibility(
                shadowGeometryList,
                shadowCache,
                ray,
                shortenedDistance,
                sourceElement.getBlockerSize(),
                minimumFeatureSize,
                exclusions, epsilon);
        }

        return formFactorKernelTerm * visibilityFactor;
    }

    public static void computeAreaToAreaFormFactorVisibility(
        SceneQuery sceneQuery,
        SceneQueryWorkspace sceneQueryWorkspace,
        FormFactorWorkspace formFactorWorkspace,
        ArrayList<RpkGeometry> geometryShadowList,
        boolean isSceneGeometry,
        boolean isClusteredGeometry,
        Interaction link,
        GalerkinState galerkinState,
        double epsilon)
    {
        GalerkinElement receiverElement = link.getReceiverElement();
        GalerkinElement sourceElement = link.getSourceElement();
        if ( receiverElement.isCluster() || sourceElement.isCluster() ) {
            AxisAlignedBoundingBox sourceBoundingBox = AxisAlignedBoundingBox.empty();
            AxisAlignedBoundingBox receiverBoundingBox = AxisAlignedBoundingBox.empty();
            receiverBoundingBox = receiverElement.bounds(receiverBoundingBox);
            sourceBoundingBox = sourceElement.bounds(sourceBoundingBox);
            if ( !receiverBoundingBox.isDisjointFrom(sourceBoundingBox) ) {
                clearK(link);
                link.setDeltaK(1.0);
                link.setNumberOfReceiverCubaturePositions((byte)1);
                link.setVisibility((byte)128);
                return;
            }
        }
        else if ( receiverElement == sourceElement ) {
            clearK(link);
            link.setDeltaK(0.0);
            link.setNumberOfReceiverCubaturePositions((byte)1);
            link.setVisibility((byte)0);
            return;
        }

        // If the receiver is another one than before, determine the cubature rule to be
        // used on it and the nodes (positions on the patch); same for the source element
        // The cubature rules, nodes and kernel values of the last pair are kept
        // in the form factor workspace
        Vector3Dd[] cachedX = formFactorWorkspace.getReceiverNodes();
        Vector3Dd[] cachedY = formFactorWorkspace.getSourceNodes();
        double[][] cachedGxy = formFactorWorkspace.getKernel();
        final boolean sameReceiver = receiverElement == formFactorWorkspace.getLastReceiver();
        final boolean sameSource = sourceElement == formFactorWorkspace.getLastSource();
        if ( !sameReceiver ) {
            CubatureRule[] receiverCubatureRuleRef = new CubatureRule[] {formFactorWorkspace.getReceiverCubatureRule()};
            determineNodes(receiverElement, GalerkinRole.RECEIVER, galerkinState, receiverCubatureRuleRef, cachedX);
            formFactorWorkspace.setReceiverCubatureRule(receiverCubatureRuleRef[0]);
        }
        if ( !sameSource ) {
            CubatureRule[] sourceCubatureRuleRef = new CubatureRule[] {formFactorWorkspace.getSourceCubatureRule()};
            determineNodes(sourceElement, GalerkinRole.SOURCE, galerkinState, sourceCubatureRuleRef, cachedY);
            formFactorWorkspace.setSourceCubatureRule(sourceCubatureRuleRef[0]);
        }

        CubatureRule receiverCubatureRule = formFactorWorkspace.getReceiverCubatureRule();
        CubatureRule sourceCubatureRule = formFactorWorkspace.getSourceCubatureRule();
        // Evaluate the radiosity kernel between each pair of nodes on the source and the
        // receiver element only if at least the receiver or the source changed since last time
        if ( !sameReceiver || !sameSource ) {
            ShadowCache shadowCache = new ShadowCache();
            // Exclude the patches in order to avoid immediate self-intersections
            final RpkGeometry receiverGeometry = receiverElement.isCluster() ? receiverElement.getGeometry() : null;
            final RpkGeometry sourceGeometry = sourceElement.isCluster() ? sourceElement.getGeometry() : null;
            RayExclusionSet exclusions = new RayExclusionSet(
                receiverElement.isCluster() ? null : receiverElement.getPatch(),
                receiverElement.isCluster() ? null : receiverElement.getPatch().getTwin(),
                sourceElement.isCluster() ? null : sourceElement.getPatch(),
                sourceElement.isCluster() ? null : sourceElement.getPatch().getTwin(),
                receiverGeometry,
                receiverGeometry != null ? receiverGeometry.getFirstFaceIndex() : 0,
                receiverGeometry != null ? receiverGeometry.getLastFaceIndex() : -1,
                sourceGeometry,
                sourceGeometry != null ? sourceGeometry.getFirstFaceIndex() : 0,
                sourceGeometry != null ? sourceGeometry.getLastFaceIndex() : -1);


            double cachedMaximumKernelValue = 0.0;
            int cachedVisibilityCount = 0;
            for ( int r = 0; receiverCubatureRule != null && r < receiverCubatureRule.getNumberOfNodes(); r++ ) {
                for ( int s = 0; sourceCubatureRule != null && s < sourceCubatureRule.getNumberOfNodes(); s++ ) {
                    cachedGxy[r][s] = evaluatePointsPairKernel(
                        shadowCache,
                        sceneQuery,
                        sceneQueryWorkspace,
                        cachedX[r],
                        cachedY[s],
                        receiverElement,
                        sourceElement,
                        geometryShadowList,
                        isSceneGeometry,
                        isClusteredGeometry,
                        galerkinState,
                        exclusions,
                        formFactorWorkspace, epsilon);
                    if ( cachedGxy[r][s] > cachedMaximumKernelValue ) {
                        cachedMaximumKernelValue = cachedGxy[r][s];
                    }
                    if ( Math.abs(cachedGxy[r][s]) > epsilon ) {
                        cachedVisibilityCount++;
                    }
                }
            }

            formFactorWorkspace.setMaximumKernelValue(cachedMaximumKernelValue);
            formFactorWorkspace.setVisibilityCount(cachedVisibilityCount);
            boundPointToAreaFormFactors(receiverCubatureRule, sourceCubatureRule, sourceElement.getArea(), cachedGxy);
        }

        double maximumKernelValue = formFactorWorkspace.getMaximumKernelValue();
        double[][] Gxy = cachedGxy;
        int visibilityCount = formFactorWorkspace.getVisibilityCount();

        if ( visibilityCount != 0 ) {
            if ( link.getNumberOfBasisFunctionsOnReceiver() == 1 && link.getNumberOfBasisFunctionsOnSource() == 1 ) {
                FormFactorClusteredStrategy.doConstantAreaToAreaFormFactor(
                    link, receiverCubatureRule, sourceCubatureRule, Gxy);
            }
            else {
                doHigherOrderAreaToAreaFormFactor(
                    link, receiverCubatureRule, sourceCubatureRule, Gxy, galerkinState);
            }
        }

        formFactorWorkspace.setLastPair(receiverElement, sourceElement);

        if ( galerkinState.clusteringStrategy == GalerkinClusteringStrategy.ISOTROPIC
            && (receiverElement.isCluster() || sourceElement.isCluster()) ) {
            link.setDeltaK((double)(maximumKernelValue * sourceElement.getArea()));
        }

        if ( sourceCubatureRule != null && receiverCubatureRule != null ) {
            link.setVisibility((byte)(int)(255.0 * (double)visibilityCount /
                (double)(receiverCubatureRule.getNumberOfNodes() * sourceCubatureRule.getNumberOfNodes())));
        }

        if ( galerkinState.exactVisibility != 0 && geometryShadowList != null && (link.getVisibility() & 0xFF) == 255 ) {
            link.setVisibility((byte)254);
        }
    }

    /** Clears the coefficients of the link, as the early returns of C++ do */
    private static void clearK(Interaction link) {
        if ( link.getNumberOfBasisFunctionsOnReceiver() == 1 && link.getNumberOfBasisFunctionsOnSource() == 1 ) {
            link.setK(0, 0.0);
        } else {
            for ( int i = 0;
                  i < link.getNumberOfBasisFunctionsOnReceiver() * link.getNumberOfBasisFunctionsOnSource();
                  i++ ) {
                link.setK(i, 0.0);
            }
        }
    }

    /**
    Bounds the point-to-area form factor at every receiver node by 1. The form
    factor from a point x_k to the source, G(x_k) = A_s sum_l w_l G(x_k, y_l), is
    the fraction of the hemisphere over x_k that the source covers, so it never
    exceeds 1: summed over all sources it is at most 1, the bound [BEKA1996]
    section 4.1 states after its equation (11). The cubature estimate is the
    imprecise numerical integration of [BEKA1996] section 7, and it exceeds it when
    nodes of two elements nearly touch (elements meeting at an edge or a corner),
    where 1 / (pi r^2) explodes. With elements already at the minimum area the
    refinement cannot remove such a link, and a link with G > 1 and its reciprocal
    form a feedback loop of gain above 1 that makes the solution diverge (a tiny
    element turns into a bright emitter). The kernel values of a receiver node
    whose estimate exceeds 1 are scaled by the same factor, so that the node's
    estimate is 1 and its shape over the source (the higher order coefficients
    and the error estimate) is kept. Legitimate estimates are below 1 and stay
    untouched. With nodes on cluster bounding boxes (0.25 cosine terms) the same
    bound holds
    */
    static void boundPointToAreaFormFactors(
        CubatureRule receiverCubatureRule,
        CubatureRule sourceCubatureRule,
        double sourceArea,
        double[][] Gxy)
    {
        for ( int k = 0; receiverCubatureRule != null && sourceCubatureRule != null && k < receiverCubatureRule.getNumberOfNodes(); k++ ) {
            double g = 0.0;
            for ( int l = 0; l < sourceCubatureRule.getNumberOfNodes(); l++ ) {
                g += sourceCubatureRule.getWeight(l) * Gxy[k][l];
            }
            g *= sourceArea;
            if ( g > 1.0 ) {
                final double scale = 1.0 / g;
                for ( int l = 0; l < sourceCubatureRule.getNumberOfNodes(); l++ ) {
                    Gxy[k][l] *= scale;
                }
            }
        }
    }

    @SuppressWarnings("unused")
    private static void doHigherOrderAreaToAreaFormFactor(
        Interaction twoPatchesInteraction,
        CubatureRule receiverCubatureRule,
        CubatureRule sourceCubatureRule,
        double[][] Gxy,
        GalerkinState galerkinState)
    {
        GalerkinElement receiverElement = twoPatchesInteraction.getReceiverElement();
        GalerkinElement sourceElement = twoPatchesInteraction.getSourceElement();

        GalerkinBasis receiverBasis = receiverElement.isCluster()
            ? null
            : GalerkinBasis.basisForVertexCount(receiverElement.getPatch().getNumberOfVertices());
        GalerkinBasis sourceBasis = sourceElement.isCluster()
            ? null
            : GalerkinBasis.basisForVertexCount(sourceElement.getPatch().getNumberOfVertices());

        ColorRgbCell[] sourceRadiance = (galerkinState.galerkinIterationMethod == vsdk.toolkit.galerkin.configuration.GalerkinIterationMethod.SOUTH_WELL)
            ? sourceElement.getUnShotRadiance()
            : sourceElement.getRadiance();

        ColorRgb[] deltaRadiance = new ColorRgb[FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
        for ( int i = 0; i < deltaRadiance.length; i++ ) {
            deltaRadiance[i] = new ColorRgb();
        }
        double[] gMin = new double[] {Numeric.HUGE_DOUBLE_VALUE};
        double[] gMax = new double[] {-Numeric.HUGE_DOUBLE_VALUE};

        computeInteractionFormFactor(
            receiverCubatureRule,
            sourceCubatureRule,
            Gxy,
            sourceElement,
            receiverElement,
            sourceBasis,
            receiverBasis,
            sourceRadiance,
            gMin,
            gMax,
            deltaRadiance,
            twoPatchesInteraction);

        computeInteractionError(
            receiverCubatureRule,
            receiverElement,
            gMin[0],
            gMax[0],
            sourceRadiance,
            deltaRadiance,
            twoPatchesInteraction);
    }

    @SuppressWarnings("unused")
    private static void computeInteractionError(
        CubatureRule receiverCubatureRule,
        GalerkinElement receiverElement,
        double gMin,
        double gMax,
        ColorRgbCell[] sourceRadiance,
        ColorRgb[] deltaRadiance,
        Interaction link)
    {
        if ( sourceRadiance[0].isBlack() ) {
            double gAverage = link.getK(0) / receiverElement.getArea();
            link.setDeltaK((double)(gMax - gAverage));
            if ( gAverage - gMin > link.getDeltaK() ) {
                link.setDeltaK((double)(gAverage - gMin));
            }
        }
        else {
            link.setDeltaK(0.0);
            for ( int k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++ ) {
                deltaRadiance[k] = deltaRadiance[k].divide(sourceRadiance[0].toColorRgb());
                double delta = Math.abs(deltaRadiance[k].maximumComponent());
                if ( delta > link.getDeltaK() ) {
                    link.setDeltaK((double)delta);
                }
            }
        }
        link.setNumberOfReceiverCubaturePositions((byte)1);
    }

    @SuppressWarnings("unused")
    private static void computeInteractionFormFactor(
        CubatureRule receiverCubatureRule,
        CubatureRule sourceCubatureRule,
        double[][] Gxy,
        GalerkinElement sourceElement,
        GalerkinElement receiverElement,
        vsdk.toolkit.galerkin.hierarchicalModel.GalerkinBasis sourceBasis,
        vsdk.toolkit.galerkin.hierarchicalModel.GalerkinBasis receiverBasis,
        ColorRgbCell[] sourceRadiance,
        double[] gMin,
        double[] gMax,
        ColorRgb[] deltaRadiance,
        Interaction twoPatchesInteraction)
    {
        double[][] receiverPhi = new double[GalerkinBasis.MAX_BASIS_SIZE][FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
        for ( int k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++ ) {
            if ( receiverElement.isCluster() ) {
                if ( twoPatchesInteraction.getNumberOfBasisFunctionsOnReceiver() != 1 ) {
                    Logger.reportMessage(null, Logger.FATAL_ERROR, "doHigherOrderAreaToAreaFormFactor", "non-constant approximation on receiver cluster is not possible");
                }
                receiverPhi[0][k] = 1.0;
            }
            else {
                for ( int alpha = 0; alpha < twoPatchesInteraction.getNumberOfBasisFunctionsOnReceiver() && receiverBasis != null; alpha++ ) {
                    receiverPhi[alpha][k] = receiverBasis.function[alpha].evaluate(receiverCubatureRule.getU(k), receiverCubatureRule.getV(k));
                }
            }
        }

        double[] sourcePhi = new double[FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
        for ( int k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++ ) {
            deltaRadiance[k] = new ColorRgb(0.0, 0.0, 0.0);
        }

        for ( int beta = 0; beta < twoPatchesInteraction.getNumberOfBasisFunctionsOnSource(); beta++ ) {
            if ( sourceElement.isCluster() ) {
                if ( beta > 0 ) {
                    Logger.reportMessage(null, Logger.FATAL_ERROR, "doHigherOrderAreaToAreaFormFactor", "non-constant approximation on source cluster is not possible");
                }
                for ( int l = 0; l < sourceCubatureRule.getNumberOfNodes(); l++ ) {
                    sourcePhi[l] = 1.0;
                }
            }
            else {
                for ( int l = 0; l < sourceCubatureRule.getNumberOfNodes() && sourceBasis != null; l++ ) {
                    sourcePhi[l] = sourceBasis.function[beta].evaluate(sourceCubatureRule.getU(l), sourceCubatureRule.getV(l));
                }
            }

            double[] gBeta = new double[FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
            double[] deltaBeta = new double[FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
            for ( int k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++ ) {
                gBeta[k] = 0.0;
                for ( int l = 0; l < sourceCubatureRule.getNumberOfNodes(); l++ ) {
                    gBeta[k] += sourceCubatureRule.getWeight(l) * Gxy[k][l] * sourcePhi[l];
                }
                gBeta[k] *= sourceElement.getArea();
                deltaBeta[k] = -gBeta[k];
            }

            for ( int alpha = 0; alpha < twoPatchesInteraction.getNumberOfBasisFunctionsOnReceiver(); alpha++ ) {
                double gAlphaBeta = 0.0;
                for ( int k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++ ) {
                    gAlphaBeta += receiverCubatureRule.getWeight(k) * receiverPhi[alpha][k] * gBeta[k];
                }
                twoPatchesInteraction.setK(alpha * twoPatchesInteraction.getNumberOfBasisFunctionsOnSource() + beta, (double)(receiverElement.getArea() * gAlphaBeta));
                for ( int k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++ ) {
                    deltaBeta[k] += gAlphaBeta * receiverPhi[alpha][k];
                }
            }

            for ( int k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++ ) {
                deltaRadiance[k] = deltaRadiance[k].addScaled((double)deltaBeta[k], sourceRadiance[beta].toColorRgb());
            }

            if ( beta == 0 ) {
                for ( int k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++ ) {
                    if ( gBeta[k] < gMin[0] ) {
                        gMin[0] = gBeta[k];
                    }
                    if ( gBeta[k] > gMax[0] ) {
                        gMax[0] = gBeta[k];
                    }
                }
            }
        }
    }
}

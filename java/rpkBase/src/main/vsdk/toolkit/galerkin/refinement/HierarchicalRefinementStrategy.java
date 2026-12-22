package vsdk.toolkit.galerkin.refinement;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.concurrent.atomic.AtomicLong;
import java.util.concurrent.atomic.AtomicReference;
import java.util.concurrent.locks.ReentrantLock;
import java.util.function.IntConsumer;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.statistics.RenderRayStatistics;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.configuration.GalerkinClusteringStrategy;
import vsdk.toolkit.galerkin.configuration.GalerkinErrorNorm;
import vsdk.toolkit.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.galerkin.shaftCulling.GalerkinShaftCullMode;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.galerkin.hierarchicalModel.Interaction;
import vsdk.toolkit.galerkin.shaftCulling.Shaft;
import vsdk.toolkit.galerkin.shaftCulling.ShaftCullStrategy;
import vsdk.toolkit.galerkin.clustering.ClusterTransportPlan;
import vsdk.toolkit.galerkin.clustering.ClusterTraversalStrategy;
import vsdk.toolkit.galerkin.formFactors.FormFactorStrategy;
import vsdk.toolkit.galerkin.hierarchicalModel.ElementSamples;
import vsdk.toolkit.galerkin.hierarchicalModel.FormFactorWorkspace;
import vsdk.toolkit.galerkin.hierarchicalModel.ScratchVisibilityWorkspace;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.scene.SceneQuery;
import vsdk.toolkit.scene.SceneRadiometry;
import vsdk.toolkit.scene.SceneQueryWorkspace;
import vsdk.toolkit.scene.ConvexPolygon;
import vsdk.toolkit.environment.geometry.elements.RpkElement;
import vsdk.toolkit.environment.geometry.elements.ElementFlags;
import vsdk.toolkit.skin.RpkGeometry;
import vsdk.toolkit.environment.geometry.elements.Patch;

/**
Shaft culling stuff for hierarchical refinement
*/
public class HierarchicalRefinementStrategy {
    private static void prepareRefinementIterationState(GalerkinState galerkinState) {
        SceneRadiometry radiometry = galerkinState.getSceneRadiometry();
        galerkinState.refinementMinimumArea =
            radiometry.getTotalArea() * galerkinState.relMinElemArea;
        galerkinState.refinementRadianceErrorThreshold =
            hierarchicRefinementColorToError(radiometry.getMaxSelfEmittedRadiance())
            * galerkinState.relLinkErrorThreshold;
        galerkinState.refinementPowerErrorThresholdNumerator =
            hierarchicRefinementColorToError(radiometry.getMaxSelfEmittedPower())
            * galerkinState.relLinkErrorThreshold;
        galerkinState.refinementMaxDirectPotential =
            galerkinState.getDirectPotentials().getMaximumPotential();
    }

    private static void hierarchicRefinementCull(
        Scene scene,
        ArrayList<RpkGeometry>[] candidatesList,
        Interaction interaction,
        boolean isClusteredGeometry,
        GalerkinState galerkinState,
        double epsilon)
    {
        if ( candidatesList[0] == null ) {
            return;
        }

        if ( galerkinState.shaftCullMode == vsdk.toolkit.galerkin.shaftCulling.GalerkinShaftCullMode.DO_SHAFT_CULLING_FOR_REFINEMENT
            || galerkinState.shaftCullMode == vsdk.toolkit.galerkin.shaftCulling.GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING ) {
            Shaft shaft = new Shaft(scene.getFaceBounds());
            ConvexPolygon rcvPolygon = new ConvexPolygon();
            ConvexPolygon srcPolygon = new ConvexPolygon();
            AxisAlignedBoundingBox srcBounds = AxisAlignedBoundingBox.empty();
            AxisAlignedBoundingBox rcvBounds = AxisAlignedBoundingBox.empty();

            if ( galerkinState.exactVisibility != 0
                && !interaction.getReceiverElement().isCluster()
                && !interaction.getSourceElement().isCluster() ) {
                interaction.getReceiverElement().initPolygon(rcvPolygon);
                interaction.getSourceElement().initPolygon(srcPolygon);
                shaft.constructFromPolygonToPolygon(rcvPolygon, srcPolygon, epsilon);
            }
            else {
                shaft.constructFromBoundingBoxes( interaction.getReceiverElement().bounds(rcvBounds), interaction.getSourceElement().bounds(srcBounds), epsilon);
            }

            if ( interaction.getReceiverElement().isCluster() ) {
                shaft.setShaftDontOpen(interaction.getReceiverElement().getGeometry());
            }
            else {
                shaft.setShaftOmit(interaction.getReceiverElement().getPatch());
            }

            if ( interaction.getSourceElement().isCluster() ) {
                shaft.setShaftDontOpen(interaction.getSourceElement().getGeometry());
            }
            else {
                shaft.setShaftOmit(interaction.getSourceElement().getPatch());
            }

            ArrayList<RpkGeometry> arr = new ArrayList<>();
            if ( isClusteredGeometry ) {
                shaft.cullGeometry(scene.clusteredRootGeometry, arr, galerkinState.shaftCullStrategy, epsilon);
            }
            else {
                shaft.doCulling(candidatesList[0], arr, galerkinState.shaftCullStrategy, epsilon);
            }
            candidatesList[0] = arr;
        }
    }

    private static void hierarchicRefinementUnCull(
        ArrayList<RpkGeometry>[] candidatesList,
        GalerkinState galerkinState)
    {
        if ( galerkinState.shaftCullMode == vsdk.toolkit.galerkin.shaftCulling.GalerkinShaftCullMode.DO_SHAFT_CULLING_FOR_REFINEMENT
            || galerkinState.shaftCullMode == vsdk.toolkit.galerkin.shaftCulling.GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING ) {
            Shaft.freeCandidateList(candidatesList[0]);
        }
    }

    private static double hierarchicRefinementColorToError(ColorRgb radiance) {
        return radiance.maximumComponent();
    }

    private static double hierarchicRefinementLinkErrorThreshold(
        Interaction interaction,
        double receiverArea,
        GalerkinState galerkinState)
    {
        double threshold = 0.0;
        switch ( galerkinState.errorNorm ) {
            case RADIANCE_ERROR:
                threshold = galerkinState.refinementRadianceErrorThreshold;
                break;
            case POWER_ERROR:
                threshold = galerkinState.refinementPowerErrorThresholdNumerator / (Math.PI * receiverArea);
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "hierarchicRefinementEvaluateInteraction", "Invalid error norm");
        }

        if ( galerkinState.importanceDriven != 0
            && (galerkinState.isJacobi()
                || galerkinState.galerkinIterationMethod == GalerkinIterationMethod.GAUSS_SEIDEL) ) {
            threshold /= 2.0 * interaction.getReceiverElement().getPotential() / galerkinState.refinementMaxDirectPotential;
        }
        return threshold;
    }

    private static double hierarchicRefinementApproximationError(
        Interaction interaction,
        ColorRgb srcRho,
        ColorRgb rcvRho,
        ScratchVisibilityWorkspace scratch,
        GalerkinState galerkinState,
        double epsilon)
    {
        ColorRgb error = new ColorRgb(0.0, 0.0, 0.0);
        ColorRgb srcRad = new ColorRgb(0.0, 0.0, 0.0);
        double approxError = 0.0;
        double approxError2;

        switch ( galerkinState.galerkinIterationMethod ) {
            case GAUSS_SEIDEL:
            case JACOBI:
            case PARALLEL_JACOBI:
                if ( interaction.getSourceElement().isCluster()
                    && interaction.getSourceElement() != interaction.getReceiverElement() ) {
                    srcRad = ClusterTraversalStrategy.maxRadiance(interaction.getSourceElement(), galerkinState, epsilon);
                }
                else {
                    srcRad = interaction.getSourceElement().getRadiance()[0].toColorRgb();
                }
                error = rcvRho.multiply(interaction.getDeltaK()).multiply(srcRad);
                error = error.absolute();
                approxError = hierarchicRefinementColorToError(error);
                break;
            case SOUTH_WELL:
                if ( interaction.getSourceElement().isCluster()
                    && interaction.getSourceElement() != interaction.getReceiverElement() ) {
                    srcRad = ClusterTraversalStrategy.sourceClusterRadiance(interaction, scratch, galerkinState, epsilon);
                }
                else {
                    srcRad = interaction.getSourceElement().getUnShotRadiance()[0].toColorRgb();
                }
                error = rcvRho.multiply(interaction.getDeltaK()).multiply(srcRad);
                error = error.absolute();
                approxError = hierarchicRefinementColorToError(error);

                if ( galerkinState.importanceDriven != 0 && interaction.getReceiverElement().isCluster() ) {
                    approxError2 = (hierarchicRefinementColorToError(srcRho)
                                    * interaction.getDeltaK() * interaction.getSourceElement().getUnShotPotential());
                    switch ( galerkinState.errorNorm ) {
                        case RADIANCE_ERROR:
                            approxError2 = approxError2 * (hierarchicRefinementColorToError(
                                galerkinState.getSceneRadiometry().getMaxSelfEmittedRadiance()) / galerkinState.getDirectPotentials().getMaximumPotential());
                            break;
                        case POWER_ERROR:
                            approxError2 = approxError2 * (hierarchicRefinementColorToError(
                                galerkinState.getSceneRadiometry().getMaxSelfEmittedPower()) / Math.PI / galerkinState.getDirectPotentials().getMaximumImportance());
                            break;
                        default:
                            break;
                    }
                    if ( approxError2 > approxError ) {
                        approxError = approxError2;
                    }
                }
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "hierarchicRefinementApproximationError", "Invalid iteration method");
        }
        return approxError;
    }

    private static double sourceClusterRadianceVariationError(
        Interaction interaction,
        ColorRgb rcvRho,
        double receiverArea,
        ScratchVisibilityWorkspace scratch,
        GalerkinState galerkinState,
        double epsilon)
    {
        double K = interaction.getK(0);
        if ( K == 0.0 || rcvRho.isBlack() || interaction.getSourceElement().getRadiance()[0].isBlack() ) {
            return 0.0;
        }

        Vector3Dd[] rcVertices = new Vector3Dd[] {
            new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(),
            new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()
        };
        int numberOfReceiverVertices = interaction.getReceiverElement().vertices(rcVertices);

        ColorRgb minimumSourceRadiance = new ColorRgb();
        ColorRgb maximumSourceRadiance = new ColorRgb();
        ColorRgb error = new ColorRgb();
        minimumSourceRadiance = new ColorRgb(Double.MAX_VALUE, Double.MAX_VALUE, Double.MAX_VALUE);
        maximumSourceRadiance = new ColorRgb(-Double.MAX_VALUE, -Double.MAX_VALUE, -Double.MAX_VALUE);
        for ( int i = 0; i < numberOfReceiverVertices; i++ ) {
            ColorRgb radiance = ClusterTraversalStrategy.clusterRadianceToSamplePoint(
                interaction.getSourceElement(), rcVertices[i], scratch, galerkinState, epsilon);
            minimumSourceRadiance = minimumSourceRadiance.minimum(radiance);
            maximumSourceRadiance = maximumSourceRadiance.maximum(radiance);
        }
        error = maximumSourceRadiance.subtract(minimumSourceRadiance);
        error = rcvRho.multiply((double)(K / receiverArea)).multiply(error);
        error = error.absolute();
        return hierarchicRefinementColorToError(error);
    }

    private static InteractionEvaluationCode hierarchicRefinementEvaluateInteraction(
        Interaction interaction,
        ScratchVisibilityWorkspace scratch,
        GalerkinState galerkinState,
        double epsilon)
    {
        if ( !galerkinState.hierarchical ) {
            return InteractionEvaluationCode.ACCURATE_ENOUGH;
        }

        double receiveArea;
        ColorRgb rcvRho = new ColorRgb();
        if ( interaction.getReceiverElement().isCluster() ) {
            rcvRho = new ColorRgb(1.0, 1.0, 1.0);
            receiveArea = ClusterTraversalStrategy.receiverArea(interaction, scratch, galerkinState, epsilon);
        }
        else {
            rcvRho = interaction.getReceiverElement().getGalerkinState().topLevelElement(interaction.getReceiverElement().getPatch()).getRd().toColorRgb();
            receiveArea = interaction.getReceiverElement().getArea();
        }

        ColorRgb srcRho = new ColorRgb();
        if ( interaction.getSourceElement().isCluster() ) {
            srcRho = new ColorRgb(1.0, 1.0, 1.0);
        }
        else {
            srcRho = interaction.getSourceElement().getGalerkinState().topLevelElement(interaction.getSourceElement().getPatch()).getRd().toColorRgb();
        }

        double threshold = hierarchicRefinementLinkErrorThreshold(interaction, receiveArea, galerkinState);
        double error = hierarchicRefinementApproximationError(interaction, srcRho, rcvRho, scratch, galerkinState, epsilon);

        if ( interaction.getSourceElement().isCluster()
            && error < threshold
            && galerkinState.clusteringStrategy != GalerkinClusteringStrategy.ISOTROPIC ) {
            error += sourceClusterRadianceVariationError(interaction, rcvRho, receiveArea, scratch, galerkinState, epsilon);
        }

        double minimumArea = galerkinState.refinementMinimumArea;

        InteractionEvaluationCode code = InteractionEvaluationCode.ACCURATE_ENOUGH;
        if ( error > threshold ) {
            if ( (!(interaction.getSourceElement().isCluster()
                    && (interaction.getSourceElement().getFlags() & ElementFlags.IS_LIGHT_SOURCE_MASK) != 0))
                && (receiveArea > interaction.getSourceElement().getArea()) ) {
                if ( receiveArea > minimumArea ) {
                    if ( interaction.getReceiverElement().isCluster() ) {
                        code = InteractionEvaluationCode.SUBDIVIDE_RECEIVER_CLUSTER;
                    }
                    else {
                        code = InteractionEvaluationCode.REGULAR_SUBDIVIDE_RECEIVER;
                    }
                }
            }
            else {
                if ( interaction.getSourceElement().isCluster() ) {
                    code = InteractionEvaluationCode.SUBDIVIDE_SOURCE_CLUSTER;
                }
                else if ( interaction.getSourceElement().getArea() > minimumArea ) {
                    code = InteractionEvaluationCode.REGULAR_SUBDIVIDE_SOURCE;
                }
            }
        }
        return code;
    }


    private static void hierarchicRefinementComputeLightTransport(
        Interaction interaction,
        ScratchVisibilityWorkspace scratch,
        GalerkinState galerkinState,
        double epsilon)
    {
        receiverLightTransport(interaction, scratch, null, null, galerkinState, epsilon);
        sourceLightTransport(interaction, galerkinState);
    }

    /**
    The part of light transport that writes the receiver: the number of
    effectively used radiance coefficients and the received radiance. It reads
    only the source radiance (frozen during gathering). What the plan, when given,
    holds is used instead of computing it (see planClusterTransport)
    */
    private static void receiverLightTransport(
        Interaction interaction,
        ScratchVisibilityWorkspace scratch,
        ClusterTransportPlan plan,
        ArrayList<ArrayList<ElementSamples>> samplePools,
        GalerkinState galerkinState,
        double epsilon)
    {
        int a = Math.min(interaction.getNumberOfBasisFunctionsOnReceiver(), interaction.getReceiverElement().getBasisSize());
        int b = Math.min(interaction.getNumberOfBasisFunctionsOnSource(), interaction.getSourceElement().getBasisSize());
        if ( a > interaction.getReceiverElement().getBasisUsed() ) {
            interaction.getReceiverElement().setBasisUsed((byte)a);
        }

        ColorRgbCell[] srcRad;
        if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.SOUTH_WELL ) {
            srcRad = interaction.getSourceElement().getUnShotRadiance();
        }
        else {
            srcRad = interaction.getSourceElement().getRadiance();
        }

        ColorRgb linkClusterRad = new ColorRgb();
        if ( interaction.getSourceElement().isCluster() && interaction.getSourceElement() != interaction.getReceiverElement() ) {
            if ( plan != null && plan.hasSourceRadiance() ) {
                linkClusterRad = plan.getSourceRadiance();
            }
            else {
                linkClusterRad = ClusterTraversalStrategy.sourceClusterRadiance(interaction, scratch, galerkinState, epsilon);
            }
            // C++ points srcRad at the local linkClusterRad
            srcRad = ColorRgbCell.newArray(1);
            srcRad[0].set(linkClusterRad);
        }

        if ( interaction.getReceiverElement().isCluster() && interaction.getSourceElement() != interaction.getReceiverElement() ) {
            if ( plan != null && plan.hasReceiverSamples() ) {
                ClusterTraversalStrategy.gatherRadianceFromSamples(
                    interaction, srcRad, plan.getPixelArea(),
                    samplePools.get(plan.getPool()), plan.getFirstSample(), plan.getNumberOfSamples());
            }
            else {
                ClusterTraversalStrategy.gatherRadiance(interaction, srcRad, scratch, galerkinState, epsilon);
            }
        }
        else {
            ColorRgbCell[] rcvRad = interaction.getReceiverElement().getReceivedRadiance();
            if ( interaction.getNumberOfBasisFunctionsOnReceiver() == 1
                && interaction.getNumberOfBasisFunctionsOnSource() == 1 ) {
                rcvRad[0].set(rcvRad[0].addScaled(interaction.getK(0), srcRad[0]));
            }
            else {
                for ( int alpha = 0; alpha < a; alpha++ ) {
                    for ( int beta = 0; beta < b; beta++ ) {
                        rcvRad[alpha].set(rcvRad[alpha].addScaled(interaction.getK(alpha * interaction.getNumberOfBasisFunctionsOnSource() + beta), srcRad[beta]));
                    }
                }
            }
        }

        if ( galerkinState.importanceDriven != 0
             && galerkinState.galerkinIterationMethod == GalerkinIterationMethod.SOUTH_WELL ) {
            double K = interaction.getK(0);
            ColorRgb srcRho = new ColorRgb();
            if ( interaction.getSourceElement().isCluster() ) {
                srcRho = new ColorRgb(1.0, 1.0, 1.0);
            }
            else {
                srcRho = interaction.getSourceElement().getGalerkinState().topLevelElement(interaction.getSourceElement().getPatch()).getRd().toColorRgb();
            }
            GalerkinElement potentialReceiver = interaction.getReceiverElement();
            potentialReceiver.setReceivedPotential(potentialReceiver.getReceivedPotential() +
                (K * hierarchicRefinementColorToError(srcRho) * interaction.getSourceElement().getUnShotPotential()));
        }
    }

    /**
    The part of light transport that writes the source: the number of effectively
    used radiance coefficients and, for importance-driven gathering, the received
    potential. It reads only the receiver potential (frozen during gathering)
    */
    private static void sourceLightTransport(
        Interaction interaction,
        GalerkinState galerkinState)
    {
        int b = Math.min(interaction.getNumberOfBasisFunctionsOnSource(), interaction.getSourceElement().getBasisSize());
        if ( b > interaction.getSourceElement().getBasisUsed() ) {
            interaction.getSourceElement().setBasisUsed((byte)b);
        }

        if ( galerkinState.importanceDriven != 0 ) {
            if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.GAUSS_SEIDEL
                 || galerkinState.isJacobi() ) {
                double K = interaction.getK(0);
                ColorRgb rcvRho = new ColorRgb();
                if ( interaction.getReceiverElement().isCluster() ) {
                    rcvRho = new ColorRgb(1.0, 1.0, 1.0);
                }
                else {
                    rcvRho = interaction.getReceiverElement().getGalerkinState().topLevelElement(interaction.getReceiverElement().getPatch()).getRd().toColorRgb();
                }
                GalerkinElement potentialReceiver = interaction.getSourceElement();
                potentialReceiver.setReceivedPotential(potentialReceiver.getReceivedPotential() +
                    (K * hierarchicRefinementColorToError(rcvRho) * interaction.getReceiverElement().getPotential()));
            }
            else if ( galerkinState.galerkinIterationMethod != GalerkinIterationMethod.SOUTH_WELL ) {
                Logger.reportMessage(null, Logger.FATAL_ERROR, "hierarchicRefinementComputeLightTransport", "Did you introduce a new iteration method or so??");
            }
        }
    }

    private static int hierarchicRefinementCreateSubdivisionLink(
        Scene scene,
        ArrayList<RpkGeometry> candidatesList,
        GalerkinElement receiverElement,
        GalerkinElement sourceElement,
        Interaction interaction,
        GalerkinState galerkinState,
        RefinementWorkspace workspace,
        double epsilon)
    {
        interaction.setReceiverElement(receiverElement);
        interaction.setSourceElement(sourceElement);

        if ( interaction.getReceiverElement().isCluster() ) {
            interaction.setNumberOfBasisFunctionsOnReceiver((byte)1);
        } else {
            interaction.setNumberOfBasisFunctionsOnReceiver(receiverElement.getBasisSize());
        }

        if ( interaction.getSourceElement().isCluster() ) {
            interaction.setNumberOfBasisFunctionsOnSource((byte)1);
        } else {
            interaction.setNumberOfBasisFunctionsOnSource(sourceElement.getBasisSize());
        }

        boolean isSceneGeometry = (candidatesList == scene.geometryList);
        boolean isClusteredGeometry = (candidatesList == scene.clusteredGeometryList);
        FormFactorStrategy.computeAreaToAreaFormFactorVisibility( scene.getSceneQuery(), workspace.getSceneQueryWorkspace(), workspace.getFormFactorWorkspace(), candidatesList, isSceneGeometry, isClusteredGeometry, interaction, galerkinState, epsilon);

        // Warnings kept by a parallel worker become events, in their order
        RefinementRecord record = workspace.getRecord();
        if ( record != null ) {
            ArrayList<GalerkinElement> pairs = record.getNodesTooClose();
            for ( int i = 0; i + 1 < pairs.size(); i += 2 ) {
                record.getEvents().add(RefinementEvent.nodesTooClose(pairs.get(i), pairs.get(i + 1)));
            }
            pairs.clear();
        }

        return interaction.getVisibility() != 0 ? 1 : 0;
    }

    private static void hierarchicRefinementStoreInteraction(
        Interaction interaction,
        GalerkinState galerkinState,
        RefinementWorkspace workspace)
    {
        RefinementRecord record = workspace.getRecord();
        if ( record != null ) {
            // Parallel Jacobi: counted, stored and transported over when committed
            record.getEvents().add(RefinementEvent.newLink(Interaction.uncountedDuplicate(interaction)));
            return;
        }

        Interaction newInteraction = Interaction.interactionDuplicate(interaction);
        if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.SOUTH_WELL ) {
            interaction.getSourceElement().addInteraction(newInteraction);
        } else {
            interaction.getReceiverElement().addInteraction(newInteraction);
        }
    }

    /**
    Regular subdivision of a surface element. Parallel Jacobi workers take the
    shared lock (subdivision is idempotent, and the children only depend on the
    frozen state of the parent) and record the event: the ids of new children are
    0 until the commit gives them the ids of the serial order
    */
    private static void regularSubDivide(GalerkinElement element, RefinementWorkspace workspace, double epsilon) {
        ReentrantLock lock = workspace.getSubdivisionLock();
        if ( lock == null ) {
            element.regularSubDivide(epsilon);
            return;
        }

        lock.lock();
        try {
            if ( element.getRegularSubElements() == null ) {
                element.regularSubDivide(epsilon);
                for ( int i = 0; i < 4; i++ ) {
                    element.getRegularSubElements()[i].setId(0);
                }
            }
        }
        finally {
            lock.unlock();
        }
        workspace.getRecord().getEvents().add(RefinementEvent.subdivision(element));
    }

    /**
    Creates the interaction between the receiver and the source (sub-elements of
    a refined interaction), refines it and, if it needs no further refinement,
    stores it. A parallel Jacobi worker may instead leave it to another worker as
    a new task: the FORK event keeps its place in the serial order
    */
    private static void refineOrForkSubInteraction(
        Scene scene,
        ArrayList<RpkGeometry> candidatesList,
        GalerkinElement receiverElement,
        GalerkinElement sourceElement,
        GalerkinState galerkinState,
        RefinementWorkspace workspace,
        double epsilon)
    {
        RefinementScheduler scheduler = workspace.getScheduler();
        if ( scheduler != null && scheduler.wantsMoreTasks() ) {
            final long task = scheduler.fork(new RefinementTask(receiverElement, sourceElement, candidatesList));
            workspace.getRecord().getEvents().add(RefinementEvent.fork(task));
            return;
        }
        refineSubInteraction(scene, candidatesList, receiverElement, sourceElement, galerkinState, workspace, epsilon);
    }

    private static void refineSubInteraction(
        Scene scene,
        ArrayList<RpkGeometry> candidatesList,
        GalerkinElement receiverElement,
        GalerkinElement sourceElement,
        GalerkinState galerkinState,
        RefinementWorkspace workspace,
        double epsilon)
    {
        Interaction subInteraction = Interaction.createWork(galerkinState);

        @SuppressWarnings("unchecked")
        ArrayList<RpkGeometry>[] candidates = new ArrayList[] {candidatesList};
        if ( hierarchicRefinementCreateSubdivisionLink(
                scene,
                candidates[0],
                receiverElement,
                sourceElement,
                subInteraction,
                galerkinState,
                workspace, epsilon) != 0
            && !refineRecursive(scene, candidates, subInteraction, galerkinState, workspace, epsilon) ) {
            hierarchicRefinementStoreInteraction(subInteraction, galerkinState, workspace);
        }

        Interaction.releaseWork(subInteraction);
    }

    private static void hierarchicRefinementRegularSubdivideSource(
        Scene scene,
        ArrayList<RpkGeometry>[] candidatesList,
        Interaction interaction,
        boolean isClusteredGeometry,
        GalerkinState galerkinState,
        RefinementWorkspace workspace,
        double epsilon)
    {
        ArrayList<RpkGeometry> backup = candidatesList[0];
        hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
        GalerkinElement sourceElement = interaction.getSourceElement();
        GalerkinElement receiverElement = interaction.getReceiverElement();

        regularSubDivide(sourceElement, workspace, epsilon);
        for ( int i = 0; i < 4; i++ ) {
            GalerkinElement child = (GalerkinElement)sourceElement.getRegularSubElements()[i];
            refineOrForkSubInteraction(scene, candidatesList[0], receiverElement, child, galerkinState, workspace, epsilon);
        }
        hierarchicRefinementUnCull(candidatesList, galerkinState);
        candidatesList[0] = backup;
    }

    private static void hierarchicRefinementRegularSubdivideReceiver(
        Scene scene,
        ArrayList<RpkGeometry>[] candidatesList,
        Interaction interaction,
        boolean isClusteredGeometry,
        GalerkinState galerkinState,
        RefinementWorkspace workspace,
        double epsilon)
    {
        ArrayList<RpkGeometry> backup = candidatesList[0];
        hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
        GalerkinElement sourceElement = interaction.getSourceElement();
        GalerkinElement receiverElement = interaction.getReceiverElement();

        regularSubDivide(receiverElement, workspace, epsilon);
        for ( int i = 0; i < 4; i++ ) {
            GalerkinElement child = (GalerkinElement)receiverElement.getRegularSubElements()[i];
            refineOrForkSubInteraction(scene, candidatesList[0], child, sourceElement, galerkinState, workspace, epsilon);
        }
        hierarchicRefinementUnCull(candidatesList, galerkinState);
        candidatesList[0] = backup;
    }

    private static void hierarchicRefinementSubdivideSourceCluster(
        Scene scene,
        ArrayList<RpkGeometry>[] candidatesList,
        Interaction interaction,
        boolean isClusteredGeometry,
        GalerkinState galerkinState,
        RefinementWorkspace workspace,
        double epsilon)
    {
        ArrayList<RpkGeometry> backup = candidatesList[0];
        hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
        GalerkinElement sourceElement = interaction.getSourceElement();
        GalerkinElement receiverElement = interaction.getReceiverElement();

        for ( int i = 0;
              sourceElement.getIrregularSubElements() != null && i < sourceElement.getIrregularSubElements().size();
              i++ ) {
            GalerkinElement childElement = (GalerkinElement)sourceElement.getIrregularSubElements().get(i);
            if ( !childElement.isCluster() ) {
                Patch patch = childElement.getPatch();
                if ( (receiverElement.isCluster()
                        && receiverElement.getGeometry().getBoundingBox().isBehindPlane(patch.getNormal(), patch.getPlaneConstant()))
                    || (!receiverElement.isCluster() && !receiverElement.getPatch().facing(patch)) ) {
                    continue;
                }
            }
            refineOrForkSubInteraction(scene, candidatesList[0], receiverElement, childElement, galerkinState, workspace, epsilon);
        }
        hierarchicRefinementUnCull(candidatesList, galerkinState);
        candidatesList[0] = backup;
    }

    private static void hierarchicRefinementSubdivideReceiverCluster(
        Scene scene,
        ArrayList<RpkGeometry>[] candidatesList,
        Interaction interaction,
        boolean isClusteredGeometry,
        GalerkinState galerkinState,
        RefinementWorkspace workspace,
        double epsilon)
    {
        ArrayList<RpkGeometry> backup = candidatesList[0];
        hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
        GalerkinElement sourceElement = interaction.getSourceElement();
        GalerkinElement receiverElement = interaction.getReceiverElement();

        for ( int i = 0;
              receiverElement.getIrregularSubElements() != null && i < receiverElement.getIrregularSubElements().size();
              i++ ) {
            GalerkinElement child = (GalerkinElement)receiverElement.getIrregularSubElements().get(i);
            if ( !child.isCluster() ) {
                Patch patch = child.getPatch();
                if ( (sourceElement.isCluster()
                        && sourceElement.getGeometry().getBoundingBox().isBehindPlane(patch.getNormal(), patch.getPlaneConstant()))
                    || (!sourceElement.isCluster() && !sourceElement.getPatch().facing(patch)) ) {
                    continue;
                }
            }
            refineOrForkSubInteraction(scene, candidatesList[0], child, sourceElement, galerkinState, workspace, epsilon);
        }
        hierarchicRefinementUnCull(candidatesList, galerkinState);
        candidatesList[0] = backup;
    }

    private static boolean refineRecursive(
        Scene scene,
        ArrayList<RpkGeometry>[] candidatesList,
        Interaction interaction,
        GalerkinState galerkinState,
        RefinementWorkspace workspace,
        double epsilon)
    {
        boolean refined = false;

        boolean isClusteredGeometry = (candidatesList[0] == scene.clusteredGeometryList);
        switch ( hierarchicRefinementEvaluateInteraction(interaction, workspace.getScratchVisibilityWorkspace(), galerkinState, epsilon) ) {
            case ACCURATE_ENOUGH:
                // A parallel Jacobi worker leaves light transport to the commit
                if ( workspace.getRecord() == null ) {
                    hierarchicRefinementComputeLightTransport(interaction, workspace.getScratchVisibilityWorkspace(), galerkinState, epsilon);
                }
                refined = false;
                break;
            case REGULAR_SUBDIVIDE_SOURCE:
                hierarchicRefinementRegularSubdivideSource(
                    scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon);
                refined = true;
                break;
            case REGULAR_SUBDIVIDE_RECEIVER:
                hierarchicRefinementRegularSubdivideReceiver(
                    scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon);
                refined = true;
                break;
            case SUBDIVIDE_SOURCE_CLUSTER:
                hierarchicRefinementSubdivideSourceCluster(
                    scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon);
                refined = true;
                break;
            case SUBDIVIDE_RECEIVER_CLUSTER:
                hierarchicRefinementSubdivideReceiverCluster(
                    scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon);
                refined = true;
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "refineRecursive", "Invalid result from hierarchicRefinementEvaluateInteraction()");
        }

        return refined;
    }

    private static boolean refineInteraction(
        Scene scene,
        Interaction interaction,
        GalerkinState galerkinState,
        RefinementWorkspace workspace,
        double epsilon)
    {
        ArrayList<RpkGeometry> candidateOccluderList = scene.clusteredGeometryList;

        if ( galerkinState.exactVisibility != 0 && interaction.getVisibility() == (byte)255 ) {
            candidateOccluderList = null;
        }

        @SuppressWarnings("unchecked")
        ArrayList<RpkGeometry>[] arr = new ArrayList[] {candidateOccluderList};
        return refineRecursive(scene, arr, interaction, galerkinState, workspace, epsilon);
    }

    public static void refineInteractions(
        Scene scene,
        GalerkinElement parentElement,
        GalerkinState galerkinState,
        double epsilon)
    {
        prepareRefinementIterationState(galerkinState);
        RefinementWorkspace workspace = new RefinementWorkspace(
            scene.getSceneQueryWorkspace(),
            galerkinState.formFactorWorkspace,
            galerkinState.scratchVisibilityWorkspace,
            null,
            null,
            null);
        refineInteractionsRecursive(scene, parentElement, galerkinState, workspace, epsilon);
    }

    private static void refineInteractionsRecursive(
        Scene scene,
        GalerkinElement parentElement,
        GalerkinState galerkinState,
        RefinementWorkspace workspace,
        double epsilon)
    {
        for ( int i = 0;
              parentElement.getIrregularSubElements() != null && i < parentElement.getIrregularSubElements().size();
              i++ ) {
            refineInteractionsRecursive(
                scene,
                (GalerkinElement)parentElement.getIrregularSubElements().get(i),
                galerkinState,
                workspace, epsilon);
        }

        if ( parentElement.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                refineInteractionsRecursive(
                    scene,
                    (GalerkinElement)parentElement.getRegularSubElements()[i],
                    galerkinState,
                    workspace, epsilon);
            }
        }

        // Refined interactions are removed with order-preserving in-place compaction
        // to avoid one temporary list plus O(n) remove(Object) scans per element.
        // Only the interactions present when the loop starts are refined: the links
        // that their refinement stores in this same list (the receiver kept, the
        // source subdivided) already had their light transport when created. The
        // original RenderPark prepends them (InteractionListAdd), out of the
        // iteration's way; this list appends them, so they are kept but not
        // visited, or their light would be transported twice in the iteration
        final int numberOfInteractions = parentElement.getNumberOfInteractions();
        int writeIndex = 0;
        for ( int readIndex = 0; readIndex < parentElement.getNumberOfInteractions(); readIndex++ ) {
            Interaction interaction = parentElement.getInteraction(readIndex);
            if ( readIndex < numberOfInteractions && refineInteraction(scene, interaction, galerkinState, workspace, epsilon) ) {
                Interaction.interactionDestroy(interaction);
            } else {
                if ( writeIndex != readIndex ) {
                    parentElement.setInteraction(writeIndex, interaction);
                }
                writeIndex++;
            }
        }
        parentElement.truncateInteractions(writeIndex);
    }

    /*
    Parallel Jacobi refinement.
    With Jacobi iterations, refinement only reads state frozen during the
    iteration (radiance, potential, reflectivity, error thresholds), so the
    refinement of each interaction is independent of the others, except for what
    it changes: received radiance and potential (light transport), interaction
    lists (new links), the regular subdivision of elements and their ids, the
    shadow ray counters and the warnings. The workers refine and compute form
    factors with their own scratch and record those changes; the commit then does
    them in the order of the serial refinement (refineInteractionsRecursive), so
    that every floating point sum and every list is the serial one.
    Interactions are those of the element lists when the iteration starts, in the
    serial post-order. Neither the serial refinement nor the commit visits the links
    that an element's own refinement appends to its list (receiver kept, source
    subdivided): their light transport was done when they were created.
    Threads are java.lang.Thread (the C++ port uses VITRAL's java::Thread mirror).
    */

    private static boolean parallelRefinementSupported(GalerkinState galerkinState) {
        return (galerkinState.clusteringStrategy == GalerkinClusteringStrategy.ISOTROPIC
                || galerkinState.clusteringStrategy == GalerkinClusteringStrategy.Z_VISIBILITY)
            && galerkinState.shaftCullMode == GalerkinShaftCullMode.NEVER_DO_SHAFT_CULLING
            && galerkinState.multiResolutionVisibility == 0;
    }

    private static int numberOfRefinementThreads(GalerkinState galerkinState) {
        int threads = galerkinState.numberOfThreads;
        if ( threads <= 0 ) {
            threads = Runtime.getRuntime().availableProcessors();
        }
        return threads < 1 ? 1 : threads;
    }

    /**
    Collects, in the order of refineInteractionsRecursive, the elements having
    interactions and their interactions
    */
    private static void collectRefinementItems(
        GalerkinElement parentElement,
        ArrayList<RefinementGroup> groups,
        ArrayList<Interaction> items)
    {
        for ( int i = 0;
              parentElement.getIrregularSubElements() != null && i < parentElement.getIrregularSubElements().size();
              i++ ) {
            collectRefinementItems(
                (GalerkinElement)parentElement.getIrregularSubElements().get(i), groups, items);
        }

        if ( parentElement.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                collectRefinementItems(
                    (GalerkinElement)parentElement.getRegularSubElements()[i], groups, items);
            }
        }

        final int numberOfInteractions = parentElement.getNumberOfInteractions();
        if ( numberOfInteractions > 0 ) {
            groups.add(new RefinementGroup(parentElement, items.size(), numberOfInteractions));
            for ( int i = 0; i < numberOfInteractions; i++ ) {
                items.add(parentElement.getInteraction(i));
            }
        }
    }

    /**
    Runs body(w) for w = 0 .. numberOfThreads - 1, each in its own thread, and
    waits for all
    */
    private static void runWorkers(int numberOfThreads, IntConsumer body) {
        final Thread[] threads = new Thread[numberOfThreads];
        final AtomicReference<Throwable> failure = new AtomicReference<>(null);
        for ( int w = 0; w < numberOfThreads; w++ ) {
            final int worker = w;
            threads[w] = new Thread(() -> {
                try {
                    body.accept(worker);
                }
                catch ( Throwable error ) {
                    failure.compareAndSet(null, error);
                }
            });
        }
        for ( int w = 0; w < numberOfThreads; w++ ) {
            threads[w].start();
        }
        for ( int w = 0; w < numberOfThreads; w++ ) {
            boolean joined = false;
            while ( !joined ) {
                try {
                    threads[w].join();
                    joined = true;
                }
                catch ( InterruptedException interruption ) {
                    // Keep waiting: the workers use shared state until they end
                }
            }
        }
        if ( failure.get() != null ) {
            failure.get().printStackTrace();
            Logger.reportMessage(null, Logger.FATAL_ERROR, "runWorkers", "A parallel Jacobi worker failed: " + failure.get());
        }
    }

    /**
    Worker owning the light transport writes of an element. The C++ port hashes
    the element's address; Java hashes its id (unique once the commit is done)
    */
    private static int ownerOf(GalerkinElement element, int numberOfThreads) {
        long x = ((long)element.getId() & 0xFFFFFFFFL) * 0x9E3779B97F4A7C15L;
        return (int)((x >>> 32) % numberOfThreads);
    }

    /**
    Java adaptation: a growable list of int, as the C++ ArrayList<int> (without
    boxing every index of the light transport partitions)
    */
    private static final class IntList {
        private int[] values = new int[16];
        private int size = 0;

        void add(int value) {
            if ( size == values.length ) {
                values = Arrays.copyOf(values, 2 * size);
            }
            values[size++] = value;
        }

        int size() {
            return size;
        }

        int get(int index) {
            return values[index];
        }
    }

    /**
    Light transport over the interactions, as if done one after the other in
    their order. Each element gets its sums in that order: the interactions are
    partitioned by the element written (receiver, then in a second pass source),
    keeping their order inside each part, and each part goes to one worker.
    With a clustering strategy other than isotropic, light transport to a receiver
    cluster writes the surface elements in it, which other receivers (the clusters
    containing it, or contained in it) write too, so it is done serially, with the
    solver's scratch visibility workspace; with Z-visibility, its renderings are
    made ahead in parallel (applyClusterLightTransports).
    */
    private static void applyLightTransports(
        ArrayList<Interaction> transports,
        GalerkinState galerkinState,
        int numberOfThreads,
        double epsilon)
    {
        final int n = transports.size();
        if ( numberOfThreads > 1 && galerkinState.clusteringStrategy == GalerkinClusteringStrategy.Z_VISIBILITY ) {
            applyClusterLightTransports(transports, galerkinState, numberOfThreads, epsilon);
            return;
        }
        if ( numberOfThreads <= 1 || n < 4096 || galerkinState.clusteringStrategy != GalerkinClusteringStrategy.ISOTROPIC ) {
            for ( int i = 0; i < n; i++ ) {
                hierarchicRefinementComputeLightTransport(transports.get(i), galerkinState.scratchVisibilityWorkspace, galerkinState, epsilon);
            }
            return;
        }

        // parts[slice * W + owner]: indices of the slice's interactions, in order
        final int W = numberOfThreads;
        final IntList[] receiverParts = new IntList[W * W];
        final IntList[] sourceParts = new IntList[W * W];
        for ( int i = 0; i < W * W; i++ ) {
            receiverParts[i] = new IntList();
            sourceParts[i] = new IntList();
        }
        final int sliceSize = (n + W - 1) / W;
        runWorkers(W, slice -> {
            final int first = slice * sliceSize;
            final int end = Math.min(first + sliceSize, n);
            for ( int i = first; i < end; i++ ) {
                Interaction interaction = transports.get(i);
                receiverParts[slice * W + ownerOf(interaction.getReceiverElement(), W)].add(i);
                sourceParts[slice * W + ownerOf(interaction.getSourceElement(), W)].add(i);
            }
        });
        runWorkers(W, owner -> {
            for ( int slice = 0; slice < W; slice++ ) {
                IntList part = receiverParts[slice * W + owner];
                for ( int k = 0; k < part.size(); k++ ) {
                    receiverLightTransport(transports.get(part.get(k)), null, null, null, galerkinState, epsilon);
                }
            }
        });
        runWorkers(W, owner -> {
            for ( int slice = 0; slice < W; slice++ ) {
                IntList part = sourceParts[slice * W + owner];
                for ( int k = 0; k < part.size(); k++ ) {
                    sourceLightTransport(transports.get(part.get(k)), galerkinState);
                }
            }
        });
    }

    /**
    Computes ahead, in the plan, what the light transport over the interaction
    takes from the scratch visibility renderer (Z-visibility clustering): the
    radiance of a source cluster and the samples of a receiver cluster seen from
    outside. It reads only state frozen during the iteration.
    Java adaptation: pixelArea is the worker's out-parameter scratch for
    ClusterTraversalStrategy.receiverSamples
    */
    private static void planClusterTransport(
        Interaction interaction,
        ScratchVisibilityWorkspace scratch,
        GalerkinState galerkinState,
        int pool,
        ArrayList<ElementSamples> samplePool,
        double[] pixelArea,
        ClusterTransportPlan plan,
        double epsilon)
    {
        if ( interaction.getSourceElement() == interaction.getReceiverElement() ) {
            return;
        }
        if ( interaction.getSourceElement().isCluster() ) {
            plan.setSourceRadiance(ClusterTraversalStrategy.sourceClusterRadiance(interaction, scratch, galerkinState, epsilon));
        }
        if ( interaction.getReceiverElement().isCluster()
          && ClusterTraversalStrategy.receiverSamples(interaction, scratch, galerkinState, pixelArea, epsilon) ) {
            final ArrayList<ElementSamples> visible = scratch.getVisibleElements();
            plan.setReceiverSamples(pixelArea[0], pool, samplePool.size(), visible.size());
            for ( int i = 0; i < visible.size(); i++ ) {
                samplePool.add(visible.get(i));
            }
        }
    }

    /**
    Light transport over the interactions with Z-visibility clustering, as if
    done one after the other in their order. In batches, the workers first render
    what each interaction needs into their own scratch visibility workspaces
    (planClusterTransport); then the transport sums are done serially, in order,
    from those plans.
    Java adaptation: the plans of one batch are reused (reset) by the next,
    where the C++ port allocates them per batch
    */
    private static void applyClusterLightTransports(
        ArrayList<Interaction> transports,
        GalerkinState galerkinState,
        int numberOfThreads,
        double epsilon)
    {
        final int n = transports.size();
        final int batchSize = 16384;
        final ScratchVisibilityWorkspace[] workspaces = new ScratchVisibilityWorkspace[numberOfThreads];
        // The samples the plans of each worker count; cleared, keeping their
        // storage, from one batch to the next
        final ArrayList<ArrayList<ElementSamples>> samplePools = new ArrayList<>(numberOfThreads);
        for ( int w = 0; w < numberOfThreads; w++ ) {
            workspaces[w] = new ScratchVisibilityWorkspace(galerkinState.scratchFrameBufferSize);
            samplePools.add(new ArrayList<>());
        }
        final ClusterTransportPlan[] plans = new ClusterTransportPlan[Math.min(batchSize, n)];
        for ( int i = 0; i < plans.length; i++ ) {
            plans[i] = new ClusterTransportPlan();
        }
        for ( int batchFirst = 0; batchFirst < n; batchFirst += batchSize ) {
            final int first = batchFirst;
            final int end = Math.min(first + batchSize, n);
            for ( int i = first; i < end; i++ ) {
                plans[i - first].reset();
            }
            final AtomicLong next = new AtomicLong(first);
            runWorkers(numberOfThreads, w -> {
                final ArrayList<ElementSamples> samplePool = samplePools.get(w);
                final double[] pixelArea = new double[1];
                samplePool.clear();
                for ( long i = next.getAndAdd(1); i < end; i = next.getAndAdd(1) ) {
                    planClusterTransport(
                        transports.get((int)i), workspaces[w], galerkinState, w, samplePool, pixelArea, plans[(int)i - first], epsilon);
                }
            });
            for ( int i = first; i < end; i++ ) {
                receiverLightTransport(
                    transports.get(i), galerkinState.scratchVisibilityWorkspace, plans[i - first], samplePools, galerkinState, epsilon);
                sourceLightTransport(transports.get(i), galerkinState);
            }
        }
    }

    /**
    Does what the refinement task recorded, in its order: ids for new children,
    warnings, counting and storing each new link with its receiver, and the events
    of the tasks it forked, where it forked them. The interactions to transport
    light over (new links, and the interaction itself when it was not refined)
    are appended to transports, in the serial order.
    @return true when the task was a top-level interaction that was refined, so
    that it is to be destroyed
    */
    private static boolean commitRefinementTask(
        RefinementScheduler scheduler,
        RefinementTask task,
        RefinementRecord[] records,
        ArrayList<Interaction> transports,
        int[] nextElementId)
    {
        ArrayList<RefinementEvent> events = records[task.getWorker()].getEvents();

        for ( long i = task.getFirstEvent(); i < task.getEndEvent(); i++ ) {
            RefinementEvent event = events.get((int)i);
            switch ( event.getKind() ) {
                case SUBDIVISION: {
                    RpkElement[] children = event.getReceiver().getRegularSubElements();
                    for ( int j = 0; j < 4; j++ ) {
                        if ( children[j].getId() == 0 ) {
                            children[j].setId(nextElementId[0]++);
                        }
                    }
                    break;
                }
                case NODES_TOO_CLOSE:
                    FormFactorStrategy.reportNodesTooClose(event.getReceiver(), event.getSource());
                    break;
                case LINK: {
                    Interaction link = event.getLink();
                    Interaction.countCreated(link);
                    transports.add(link);
                    link.getReceiverElement().addInteraction(link);
                    break;
                }
                case FORK:
                    commitRefinementTask(scheduler, scheduler.getForked(event.getTask()), records, transports, nextElementId);
                    break;
                default:
                    break;
            }
        }

        if ( task.getInteraction() != null && !task.isRefined() ) {
            transports.add(task.getInteraction());
        }
        return task.isRefined();
    }

    /**
    Same result as refineInteractions with Jacobi iterations, bit for bit, but
    the refinement and form factors of the interactions are computed by
    GalerkinState.numberOfThreads workers, and what they change (light
    transport, new interactions, element ids, warnings) is then committed in
    the serial order. Configurations whose refinement reads or writes shared
    scratch (non isotropic clustering, shaft culling, multi-resolution
    visibility) are refined serially
    */
    public static void refineInteractionsInParallel(
        Scene scene,
        GalerkinElement parentElement,
        GalerkinState galerkinState,
        double epsilon)
    {
        if ( !parallelRefinementSupported(galerkinState) ) {
            if ( galerkinState.iterationNumber <= 1 ) {
                Logger.reportMessage(null, Logger.WARNING, "refineInteractionsInParallel", "Parallel Jacobi needs isotropic or Z-visibility clustering, no shaft culling " + "and no multi-resolution visibility: refining serially");
            }
            refineInteractions(scene, parentElement, galerkinState, epsilon);
            return;
        }
        prepareRefinementIterationState(galerkinState);

        // The interactions of the element lists are the items, in the serial order
        final int numberOfThreads = numberOfRefinementThreads(galerkinState);
        ArrayList<RefinementGroup> groups = new ArrayList<>();
        ArrayList<Interaction> items = new ArrayList<>();
        collectRefinementItems(parentElement, groups, items);
        ArrayList<RefinementTask> itemTasks = new ArrayList<>(items.size());
        for ( int i = 0; i < items.size(); i++ ) {
            itemTasks.add(new RefinementTask(items.get(i)));
        }
        final long chunk = Math.max(1L, Math.min(64L, items.size() / (8L * numberOfThreads)));
        final RefinementScheduler scheduler = new RefinementScheduler(itemTasks, chunk, 4L * numberOfThreads);

        // Phase 1: workers refine the items, and the sub-interactions subdivisions fork
        final int firstNewElementId = GalerkinElement.getNumberOfElements() + 1;
        final ReentrantLock subdivisionLock = new ReentrantLock();
        final RefinementRecord[] records = new RefinementRecord[numberOfThreads];
        final RenderRayStatistics[] shadowStatistics = new RenderRayStatistics[numberOfThreads];
        for ( int w = 0; w < numberOfThreads; w++ ) {
            records[w] = new RefinementRecord();
            shadowStatistics[w] = new RenderRayStatistics();
        }
        final SceneQuery sceneQuery = scene.getSceneQuery();
        runWorkers(numberOfThreads, w -> {
            SceneQueryWorkspace sceneQueryWorkspace = new SceneQueryWorkspace(sceneQuery);
            FormFactorWorkspace formFactorWorkspace = new FormFactorWorkspace(shadowStatistics[w]);
            formFactorWorkspace.setDeferredNodesTooClose(records[w].getNodesTooClose());
            ScratchVisibilityWorkspace scratchVisibilityWorkspace = null;
            if ( galerkinState.clusteringStrategy == GalerkinClusteringStrategy.Z_VISIBILITY ) {
                scratchVisibilityWorkspace = new ScratchVisibilityWorkspace(galerkinState.scratchFrameBufferSize);
            }
            RefinementWorkspace workspace = new RefinementWorkspace(
                sceneQueryWorkspace,
                formFactorWorkspace,
                scratchVisibilityWorkspace,
                records[w],
                subdivisionLock,
                scheduler);
            ArrayList<RefinementEvent> events = records[w].getEvents();
            try {
                long[] range = new long[2];
                scheduler.startItems();
                while ( scheduler.takeItems(range) ) {
                    for ( long i = range[0]; i < range[1]; i++ ) {
                        RefinementTask task = scheduler.getItem(i);
                        final long firstEvent = events.size();
                        final boolean refined = refineInteraction(scene, task.getInteraction(), galerkinState, workspace, epsilon);
                        task.setResult(w, firstEvent, events.size(), refined);
                    }
                }
                scheduler.done();
                for ( RefinementTask task = scheduler.takeForked(); task != null; task = scheduler.takeForked() ) {
                    final long firstEvent = events.size();
                    refineSubInteraction(
                        scene,
                        task.getCandidatesList(),
                        task.getReceiver(),
                        task.getSource(),
                        galerkinState,
                        workspace, epsilon);
                    task.setResult(w, firstEvent, events.size(), false);
                    scheduler.done();
                }
            }
            catch ( Throwable error ) {
                error.printStackTrace();
                scheduler.fail();
            }
        });
        for ( int w = 0; w < numberOfThreads; w++ ) {
            galerkinState.getShadowStatistics().add(shadowStatistics[w]);
        }
        if ( scheduler.hasFailed() ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "refineInteractionsInParallel", "A refinement worker failed");
        }

        // Phase 2: commit in the serial order; light transport is collected, in
        // that order, and done at the end (in parallel, keeping each element's order)
        ArrayList<Interaction> transports = new ArrayList<>();
        int[] nextElementId = new int[] {firstNewElementId};
        for ( int g = 0; g < groups.size(); g++ ) {
            RefinementGroup group = groups.get(g);
            GalerkinElement element = group.getElement();
            int writeIndex = 0;
            for ( int readIndex = 0; readIndex < element.getNumberOfInteractions(); readIndex++ ) {
                Interaction interaction = element.getInteraction(readIndex);
                // A link appended by this element's refinement (readIndex beyond the
                // items) is kept: its light transport was collected when committed
                boolean refined = false;
                if ( readIndex < group.getNumberOfItems() ) {
                    refined = commitRefinementTask(
                        scheduler, scheduler.getItem(group.getFirstItem() + readIndex), records, transports, nextElementId);
                }
                if ( refined ) {
                    Interaction.interactionDestroy(interaction);
                }
                else {
                    if ( writeIndex != readIndex ) {
                        element.setInteraction(writeIndex, interaction);
                    }
                    writeIndex++;
                }
            }
            element.truncateInteractions(writeIndex);
        }
        applyLightTransports(transports, galerkinState, numberOfThreads, epsilon);

        if ( nextElementId[0] != GalerkinElement.getNumberOfElements() + 1 ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "refineInteractionsInParallel", "Element ids out of the serial order");
        }
    }
}

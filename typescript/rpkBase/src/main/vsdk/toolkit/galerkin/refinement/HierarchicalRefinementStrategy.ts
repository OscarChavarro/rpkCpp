import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { RenderRayStatistics } from "@vitral/base/vsdk/toolkit/common/statistics/RenderRayStatistics";
import { GalerkinBasis } from "../hierarchicalModel/GalerkinBasis";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import { GalerkinClusteringStrategy } from "../configuration/GalerkinClusteringStrategy";
import { GalerkinErrorNorm } from "../configuration/GalerkinErrorNorm";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod";
import { GalerkinShaftCullMode } from "../shaftCulling/GalerkinShaftCullMode";
import { GalerkinState } from "../hierarchicalModel/GalerkinState";
import { Interaction } from "../hierarchicalModel/Interaction";
import { Shaft } from "../shaftCulling/Shaft";
import { Scene } from "../../scene/Scene";
import { ConvexPolygon } from "../../scene/ConvexPolygon";
import { ElementFlags } from "../../environment/geometry/elements/ElementFlags";
import { AxisAlignedBoundingBox } from "@vitral/base/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox";
import { RpkGeometry } from "../../skin/RpkGeometry";
import { Patch } from "../../environment/geometry/elements/Patch";
import { ClusterTransportPlan } from "../clustering/ClusterTransportPlan";
import { ClusterTraversalStrategy } from "../clustering/ClusterTraversalStrategy";
import { ElementSamples } from "../hierarchicalModel/ElementSamples";
import { FormFactorStrategy } from "../formFactors/FormFactorStrategy";
import { FormFactorWorkspace } from "../hierarchicalModel/FormFactorWorkspace";
import { InteractionEvaluationCode } from "./InteractionEvaluationCode";
import { RefinementWorkers } from "./RefinementWorkers";
import { RefinementWorkerInput, type RefinementWorkerInputData } from "./RefinementWorkerInput";
import type { GalerkinElementTable } from "../hierarchicalModel/GalerkinElementTable";
import { ScratchVisibilityWorkspace } from "../hierarchicalModel/ScratchVisibilityWorkspace";
import {
  RefinementEvent,
  RefinementGroup,
  RefinementRecord,
  RefinementScheduler,
  RefinementTask,
  RefinementWorkspace,
} from "./RefinementWorkspace";
import { Double } from "@vitral/base/java/lang/Double";

export class HierarchicalRefinementStrategy {
  private static prepareRefinementIterationState(galerkinState: GalerkinState): void {
    const radiometry = galerkinState.getSceneRadiometry()!;
    galerkinState.refinementMinimumArea =
      radiometry.getTotalArea() * galerkinState.relMinElemArea;
    galerkinState.refinementRadianceErrorThreshold =
      HierarchicalRefinementStrategy.hierarchicRefinementColorToError(radiometry.getMaxSelfEmittedRadiance())
      * galerkinState.relLinkErrorThreshold;
    galerkinState.refinementPowerErrorThresholdNumerator =
      HierarchicalRefinementStrategy.hierarchicRefinementColorToError(radiometry.getMaxSelfEmittedPower())
      * galerkinState.relLinkErrorThreshold;
    galerkinState.refinementMaxDirectPotential =
      galerkinState.getDirectPotentials()!.getMaximumPotential();
  }

  private static refineTreeDepth = 0;

  private static hierarchicRefinementCull(
    scene: Scene,
    candidatesList: Array<RpkGeometry[] | null>,
    interaction: Interaction,
    isClusteredGeometry: boolean,
    galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    if (candidatesList[0] === null) {
      return;
    }

    if (galerkinState.shaftCullMode === GalerkinShaftCullMode.DO_SHAFT_CULLING_FOR_REFINEMENT
      || galerkinState.shaftCullMode === GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING) {
      const shaft = new Shaft(scene.getFaceBounds()!);
      const rcvPolygon = new ConvexPolygon();
      const srcPolygon = new ConvexPolygon();

      if (galerkinState.exactVisibility !== 0
        && !interaction.getReceiverElement().isCluster()
        && !interaction.getSourceElement().isCluster()) {
        interaction.getReceiverElement().initPolygon(rcvPolygon);
        interaction.getSourceElement().initPolygon(srcPolygon);
        shaft.constructFromPolygonToPolygon(rcvPolygon, srcPolygon, epsilon);
      }
      else {
        shaft.constructFromBoundingBoxes(
          interaction.getReceiverElement().bounds(AxisAlignedBoundingBox.empty()),
          interaction.getSourceElement().bounds(AxisAlignedBoundingBox.empty()), epsilon
        );
      }

      if (interaction.getReceiverElement().isCluster()) {
        shaft.setShaftDontOpen(interaction.getReceiverElement().getGeometry());
      }
      else {
        shaft.setShaftOmit(interaction.getReceiverElement().getPatch());
      }

      if (interaction.getSourceElement().isCluster()) {
        shaft.setShaftDontOpen(interaction.getSourceElement().getGeometry());
      }
      else {
        shaft.setShaftOmit(interaction.getSourceElement().getPatch());
      }

      const arr: RpkGeometry[] = [];
      if (isClusteredGeometry) {
        shaft.cullGeometry(scene.clusteredRootGeometry, arr, galerkinState.shaftCullStrategy, epsilon);
      }
      else {
        shaft.doCulling(candidatesList[0] ?? null, arr, galerkinState.shaftCullStrategy, epsilon);
      }
      candidatesList[0] = arr;
    }
  }

  private static hierarchicRefinementUnCull(
    candidatesList: Array<RpkGeometry[] | null>,
    galerkinState: GalerkinState,
  ): void {
    if (galerkinState.shaftCullMode === GalerkinShaftCullMode.DO_SHAFT_CULLING_FOR_REFINEMENT
      || galerkinState.shaftCullMode === GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING) {
      Shaft.freeCandidateList(candidatesList[0] ?? null);
    }
  }

  private static hierarchicRefinementColorToError(radiance: ColorRgbMutable): number {
    return radiance !== null ? radiance.maximumComponent() : 0.0;
  }

  private static hierarchicRefinementLinkErrorThreshold(
    interaction: Interaction,
    receiverArea: number,
    galerkinState: GalerkinState,
  ): number {
    let threshold: number;
    switch (galerkinState.errorNorm) {
      case GalerkinErrorNorm.RADIANCE_ERROR:
        threshold = galerkinState.refinementRadianceErrorThreshold;
        break;
      case GalerkinErrorNorm.POWER_ERROR:
        threshold = galerkinState.refinementPowerErrorThresholdNumerator / (globalThis.Math.PI * receiverArea);
        break;
      default:
        threshold = galerkinState.relLinkErrorThreshold;
        break;
    }

    if (galerkinState.importanceDriven !== 0
      && (galerkinState.isJacobi()
        || galerkinState.galerkinIterationMethod === GalerkinIterationMethod.GAUSS_SEIDEL)) {
      threshold /= 2.0 * interaction.getReceiverElement().getPotential() / galerkinState.refinementMaxDirectPotential;
    }
    return threshold;
  }

  private static hierarchicRefinementApproximationError(
    interaction: Interaction,
    srcRho: ColorRgbMutable,
    rcvRho: ColorRgbMutable,
    scratch: ScratchVisibilityWorkspace | null,
    galerkinState: GalerkinState,
    epsilon: number,
  ): number {
    const error = new ColorRgbMutable();
    let srcRad: ColorRgbMutable;

    if (galerkinState.galerkinIterationMethod === GalerkinIterationMethod.GAUSS_SEIDEL
      || galerkinState.isJacobi()) {
      if (interaction.getSourceElement().isCluster()
        && interaction.getSourceElement() !== interaction.getReceiverElement()) {
        srcRad = ClusterTraversalStrategy.maxRadiance(interaction.getSourceElement(), galerkinState, epsilon);
      }
      else {
        srcRad = (interaction.getSourceElement().getRadiance() as ColorRgbMutable[])[0]!;
      }
    }
    else {
      if (interaction.getSourceElement().isCluster()
        && interaction.getSourceElement() !== interaction.getReceiverElement()) {
        srcRad = ClusterTraversalStrategy.sourceClusterRadiance(interaction, scratch, galerkinState, epsilon);
      }
      else {
        srcRad = (interaction.getSourceElement().getUnShotRadiance() as ColorRgbMutable[])[0]!;
      }
    }

    error.scalarProductScaled(rcvRho, interaction.getDeltaK(), srcRad);
    error.abs();
    let approxError = HierarchicalRefinementStrategy.hierarchicRefinementColorToError(error);

    if (galerkinState.galerkinIterationMethod === GalerkinIterationMethod.SOUTH_WELL
      && galerkinState.importanceDriven !== 0 && interaction.getReceiverElement().isCluster()) {
      // Make sure the interaction is also suited for transport of un-shot
      // potential from source to receiver. Note that it makes no sense to
      // subdivide receiver patches (potential is only used to help choosing
      // a radiance shooting patch)
      let approxError2 = HierarchicalRefinementStrategy.hierarchicRefinementColorToError(srcRho)
        * interaction.getDeltaK() * interaction.getSourceElement().getUnShotPotential();

      // Compare potential error w.r.t. maximum direct potential or importance
      // instead of self-emitted radiance or power
      switch (galerkinState.errorNorm) {
        case GalerkinErrorNorm.RADIANCE_ERROR:
          approxError2 *= HierarchicalRefinementStrategy.hierarchicRefinementColorToError(
            galerkinState.getSceneRadiometry()!.getMaxSelfEmittedRadiance()) / galerkinState.getDirectPotentials()!.getMaximumPotential();
          break;
        case GalerkinErrorNorm.POWER_ERROR:
          approxError2 *= HierarchicalRefinementStrategy.hierarchicRefinementColorToError(
            galerkinState.getSceneRadiometry()!.getMaxSelfEmittedPower()) / globalThis.Math.PI / galerkinState.getDirectPotentials()!.getMaximumImportance();
          break;
        default:
          break;
      }
      if (approxError2 > approxError) {
        approxError = approxError2;
      }
    }
    return approxError;
  }

  private static sourceClusterRadianceVariationError(
    interaction: Interaction,
    rcvRho: ColorRgbMutable,
    receiverArea: number,
    scratch: ScratchVisibilityWorkspace | null,
    galerkinState: GalerkinState,
    epsilon: number,
  ): number {
    const K = interaction.getK()[0]!;
    if (K === 0.0 || rcvRho.isBlack() || (interaction.getSourceElement().getRadiance() as ColorRgbMutable[])[0]!.isBlack()) {
      return 0.0;
    }

    const rcVertices: Vector3Dd[] = [
      new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(),
      new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(),
    ];
    const numberOfReceiverVertices = interaction.getReceiverElement().vertices(rcVertices);

    const minimumSourceRadiance = new ColorRgbMutable();
    const maximumSourceRadiance = new ColorRgbMutable();
    const error = new ColorRgbMutable();
    minimumSourceRadiance.setMonochrome(Double.MAX_VALUE);
    maximumSourceRadiance.setMonochrome(-Double.MAX_VALUE);

    for (let i = 0; i < numberOfReceiverVertices; i++) {
      const radiance = ClusterTraversalStrategy.clusterRadianceToSamplePoint(
        interaction.getSourceElement(),
        rcVertices[i]!,
        scratch,
        galerkinState, epsilon
      );
      minimumSourceRadiance.minimum(minimumSourceRadiance, radiance);
      maximumSourceRadiance.maximum(maximumSourceRadiance, radiance);
    }
    error.subtract(maximumSourceRadiance, minimumSourceRadiance);
    error.scalarProductScaled(rcvRho, K / receiverArea, error);
    error.abs();
    return HierarchicalRefinementStrategy.hierarchicRefinementColorToError(error);
  }

  private static hierarchicRefinementEvaluateInteraction(
    interaction: Interaction,
    scratch: ScratchVisibilityWorkspace | null,
    galerkinState: GalerkinState,
    epsilon: number,
  ): InteractionEvaluationCode {
    if (!galerkinState.hierarchical) {
      return InteractionEvaluationCode.ACCURATE_ENOUGH;
    }

    let receiverArea: number;
    const rcvRho = new ColorRgbMutable();
    if (interaction.getReceiverElement().isCluster()) {
      rcvRho.setMonochrome(1.0);
      receiverArea = ClusterTraversalStrategy.receiverArea(interaction, scratch, galerkinState, epsilon);
    }
    else {
      rcvRho.set(
        galerkinState.topLevelElement(interaction.getReceiverElement().getPatch()!).getRd().r,
        galerkinState.topLevelElement(interaction.getReceiverElement().getPatch()!).getRd().g,
        galerkinState.topLevelElement(interaction.getReceiverElement().getPatch()!).getRd().b,
      );
      receiverArea = interaction.getReceiverElement().getArea();
    }

    const srcRho = new ColorRgbMutable();
    if (interaction.getSourceElement().isCluster()) {
      srcRho.setMonochrome(1.0);
    }
    else {
      srcRho.set(
        galerkinState.topLevelElement(interaction.getSourceElement().getPatch()!).getRd().r,
        galerkinState.topLevelElement(interaction.getSourceElement().getPatch()!).getRd().g,
        galerkinState.topLevelElement(interaction.getSourceElement().getPatch()!).getRd().b,
      );
    }

    const threshold = HierarchicalRefinementStrategy.hierarchicRefinementLinkErrorThreshold(
      interaction,
      receiverArea,
      galerkinState,
    );
    let error = HierarchicalRefinementStrategy.hierarchicRefinementApproximationError(
      interaction,
      srcRho,
      rcvRho,
      scratch,
      galerkinState, epsilon
    );

    if (interaction.getSourceElement().isCluster()
      && error < threshold
      && galerkinState.clusteringStrategy !== GalerkinClusteringStrategy.ISOTROPIC) {
      error += HierarchicalRefinementStrategy.sourceClusterRadianceVariationError(
        interaction,
        rcvRho,
        receiverArea,
        scratch,
        galerkinState, epsilon
      );
    }

    const minimumArea = galerkinState.refinementMinimumArea;

    if (error <= threshold) {
      return InteractionEvaluationCode.ACCURATE_ENOUGH;
    }

    if ((!(interaction.getSourceElement().isCluster()
      && (interaction.getSourceElement().getFlags() & ElementFlags.IS_LIGHT_SOURCE_MASK) !== 0))
      && (receiverArea > interaction.getSourceElement().getArea())) {
      if (receiverArea > minimumArea) {
        if (interaction.getReceiverElement().isCluster()) {
          return InteractionEvaluationCode.SUBDIVIDE_RECEIVER_CLUSTER;
        }
        return InteractionEvaluationCode.REGULAR_SUBDIVIDE_RECEIVER;
      }
    }
    else {
      if (interaction.getSourceElement().isCluster()) {
        return InteractionEvaluationCode.SUBDIVIDE_SOURCE_CLUSTER;
      }
      else if (interaction.getSourceElement().getArea() > minimumArea) {
        return InteractionEvaluationCode.REGULAR_SUBDIVIDE_SOURCE;
      }
    }

    return InteractionEvaluationCode.ACCURATE_ENOUGH;
  }


  private static hierarchicRefinementComputeLightTransport(
    interaction: Interaction,
    scratch: ScratchVisibilityWorkspace | null,
    galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    HierarchicalRefinementStrategy.receiverLightTransport(interaction, scratch, null, null, galerkinState, epsilon);
    HierarchicalRefinementStrategy.sourceLightTransport(interaction, galerkinState);
  }

  /**
  The part of light transport that writes the receiver: the number of
  effectively used radiance coefficients and the received radiance. It reads
  only the source radiance (frozen during gathering). What the plan, when given,
  holds is used instead of computing it (see planClusterTransport)
  */
  private static receiverLightTransport(
    interaction: Interaction,
    scratch: ScratchVisibilityWorkspace | null,
    plan: ClusterTransportPlan | null,
    samplePools: ElementSamples[][] | null,
    galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    const a = globalThis.Math.min(interaction.getNumberOfBasisFunctionsOnReceiver(), interaction.getReceiverElement().getBasisSize());
    const b = globalThis.Math.min(interaction.getNumberOfBasisFunctionsOnSource(), interaction.getSourceElement().getBasisSize());
    if (a > interaction.getReceiverElement().getBasisUsed()) {
      interaction.getReceiverElement().setBasisUsed(a);
    }

    let srcRad: ColorRgbMutable[];
    if (galerkinState.galerkinIterationMethod === GalerkinIterationMethod.SOUTH_WELL) {
      srcRad = interaction.getSourceElement().getUnShotRadiance() as ColorRgbMutable[];
    }
    else {
      srcRad = interaction.getSourceElement().getRadiance() as ColorRgbMutable[];
    }

    if (interaction.getSourceElement().isCluster() && interaction.getSourceElement() !== interaction.getReceiverElement()) {
      let linkClusterRad: ColorRgbMutable;
      if (plan !== null && plan.hasSourceRadiance()) {
        linkClusterRad = plan.getSourceRadiance();
      }
      else {
        linkClusterRad = ClusterTraversalStrategy.sourceClusterRadiance(interaction, scratch, galerkinState, epsilon);
      }
      srcRad = [linkClusterRad];
    }

    if (interaction.getReceiverElement().isCluster() && interaction.getSourceElement() !== interaction.getReceiverElement()) {
      if (plan !== null && plan.hasReceiverSamples()) {
        ClusterTraversalStrategy.gatherRadianceFromSamples(
          interaction, srcRad, plan.getPixelArea(),
          samplePools![plan.getPool()]!, plan.getFirstSample(), plan.getNumberOfSamples());
      }
      else {
        ClusterTraversalStrategy.gatherRadiance(interaction, srcRad, scratch, galerkinState, epsilon);
      }
    }
    else {
      const rcvRad = interaction.getReceiverElement().getReceivedRadiance() as ColorRgbMutable[];
      if (interaction.getNumberOfBasisFunctionsOnReceiver() === 1
        && interaction.getNumberOfBasisFunctionsOnSource() === 1) {
        rcvRad[0]!.addScaled(rcvRad[0]!, interaction.getK()[0]!, srcRad[0]!);
      }
      else {
        for (let alpha = 0; alpha < a; alpha++) {
          for (let beta = 0; beta < b; beta++) {
            rcvRad[alpha]!.addScaled(
              rcvRad[alpha]!,
              interaction.getK()[alpha * interaction.getNumberOfBasisFunctionsOnSource() + beta]!,
              srcRad[beta]!,
            );
          }
        }
      }
    }

    if (galerkinState.importanceDriven !== 0
      && galerkinState.galerkinIterationMethod === GalerkinIterationMethod.SOUTH_WELL) {
      const K = interaction.getK()[0]!;
      const srcRho = new ColorRgbMutable();
      if (interaction.getSourceElement().isCluster()) {
        srcRho.setMonochrome(1.0);
      }
      else {
        srcRho.set(
          galerkinState.topLevelElement(interaction.getSourceElement().getPatch()!).getRd().r,
          galerkinState.topLevelElement(interaction.getSourceElement().getPatch()!).getRd().g,
          galerkinState.topLevelElement(interaction.getSourceElement().getPatch()!).getRd().b,
        );
      }
      interaction.getReceiverElement().setReceivedPotential(interaction.getReceiverElement().getReceivedPotential() + (K * HierarchicalRefinementStrategy.hierarchicRefinementColorToError(srcRho) * interaction.getSourceElement().getUnShotPotential()));
    }
  }

  /**
  The part of light transport that writes the source: the number of effectively
  used radiance coefficients and, for importance-driven gathering, the received
  potential. It reads only the receiver potential (frozen during gathering)
  */
  private static sourceLightTransport(
    interaction: Interaction,
    galerkinState: GalerkinState,
  ): void {
    const b = globalThis.Math.min(interaction.getNumberOfBasisFunctionsOnSource(), interaction.getSourceElement().getBasisSize());
    if (b > interaction.getSourceElement().getBasisUsed()) {
      interaction.getSourceElement().setBasisUsed(b);
    }

    if (galerkinState.importanceDriven !== 0) {
      if (galerkinState.galerkinIterationMethod === GalerkinIterationMethod.GAUSS_SEIDEL
        || galerkinState.isJacobi()) {
        const K = interaction.getK()[0]!;
        const rcvRho = new ColorRgbMutable();
        if (interaction.getReceiverElement().isCluster()) {
          rcvRho.setMonochrome(1.0);
        }
        else {
          rcvRho.set(
            galerkinState.topLevelElement(interaction.getReceiverElement().getPatch()!).getRd().r,
            galerkinState.topLevelElement(interaction.getReceiverElement().getPatch()!).getRd().g,
            galerkinState.topLevelElement(interaction.getReceiverElement().getPatch()!).getRd().b,
          );
        }
        interaction.getSourceElement().setReceivedPotential(interaction.getSourceElement().getReceivedPotential() + (K * HierarchicalRefinementStrategy.hierarchicRefinementColorToError(rcvRho) * interaction.getReceiverElement().getPotential()));
      }
    }
  }

  private static hierarchicRefinementCreateSubdivisionLink(
    scene: Scene,
    candidatesList: RpkGeometry[] | null,
    receiverElement: GalerkinElement,
    sourceElement: GalerkinElement,
    interaction: Interaction,
    galerkinState: GalerkinState,
    workspace: RefinementWorkspace,
    epsilon: number,
  ): number {
    interaction.setReceiverElement(receiverElement);
    interaction.setSourceElement(sourceElement);

    if (interaction.getReceiverElement().isCluster()) {
      interaction.setNumberOfBasisFunctionsOnReceiver(1);
    }
    else {
      interaction.setNumberOfBasisFunctionsOnReceiver(receiverElement.getBasisSize());
    }

    if (interaction.getSourceElement().isCluster()) {
      interaction.setNumberOfBasisFunctionsOnSource(1);
    }
    else {
      interaction.setNumberOfBasisFunctionsOnSource(sourceElement.getBasisSize());
    }

    const isSceneGeometry = (candidatesList === scene.geometryList);
    const isClusteredGeometry = (candidatesList === scene.clusteredGeometryList);
    FormFactorStrategy.computeAreaToAreaFormFactorVisibility(
      scene.getSceneQuery(),
      workspace.getSceneQueryWorkspace(),
      workspace.getFormFactorWorkspace(),
      candidatesList,
      isSceneGeometry,
      isClusteredGeometry,
      interaction,
      galerkinState, epsilon
    );
    return interaction.getVisibility() !== 0 ? 1 : 0;
  }

  private static hierarchicRefinementStoreInteraction(
    interaction: Interaction,
    galerkinState: GalerkinState,
    workspace: RefinementWorkspace,
  ): void {
    const record = workspace.getRecord();
    if (record !== null) {
      // Parallel Jacobi: counted, stored and transported over when committed
      record.addLink(interaction);
      return;
    }

    const newInteraction = Interaction.interactionDuplicate(interaction);
    if (newInteraction === null) {
      return;
    }
    if (galerkinState.galerkinIterationMethod === GalerkinIterationMethod.SOUTH_WELL) {
      interaction.getSourceElement().addInteraction(newInteraction);
    }
    else {
      interaction.getReceiverElement().addInteraction(newInteraction);
    }
  }

  /**
  Regular subdivision of a surface element. Parallel Jacobi threads record the
  event (subdivision is idempotent, and the children only depend on the frozen
  state of the parent). TypeScript: in the meantime the thread works with
  uncommitted children of its own (RefinementWorkspace.subdivideUncommitted);
  the commit makes the committed ones, with the numbers and ids of the serial
  order
  */
  private static regularSubDivide(element: GalerkinElement, workspace: RefinementWorkspace, epsilon: number): void {
    const record = workspace.getRecord();
    if (record === null) {
      element.regularSubDivide(epsilon);
      return;
    }
    workspace.subdivideUncommitted(element, epsilon);
    if (element.getRegularSubElements() === null) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "HierarchicalRefinementStrategy::regularSubDivide", "Element that can not be subdivided in a parallel Jacobi iteration");
    }
    record.addSubdivision(element);
  }

  /**
  Creates the interaction between the receiver and the source (sub-elements of
  a refined interaction), refines it and, if it needs no further refinement,
  stores it. A parallel Jacobi worker may instead leave it to another worker as
  a new task: the FORK event keeps its place in the serial order
  */
  private static refineOrForkSubInteraction(
    scene: Scene,
    candidatesList: RpkGeometry[] | null,
    receiverElement: GalerkinElement,
    sourceElement: GalerkinElement,
    galerkinState: GalerkinState,
    workspace: RefinementWorkspace,
    epsilon: number,
  ): void {
    const scheduler = workspace.getScheduler();
    if (scheduler !== null && scheduler.wantsMoreTasks()) {
      const task = scheduler.fork(receiverElement, sourceElement, candidatesList);
      workspace.getRecord()!.addFork(task);
      return;
    }
    HierarchicalRefinementStrategy.refineSubInteraction(
      scene, candidatesList, receiverElement, sourceElement, galerkinState, workspace, epsilon
    );
  }

  private static refineSubInteraction(
    scene: Scene,
    candidatesList: RpkGeometry[] | null,
    receiverElement: GalerkinElement,
    sourceElement: GalerkinElement,
    galerkinState: GalerkinState,
    workspace: RefinementWorkspace,
    epsilon: number,
  ): void {
    const subInteraction = workspace.createWorkLink(galerkinState);

    const candidates: Array<RpkGeometry[] | null> = [candidatesList];
    if (HierarchicalRefinementStrategy.hierarchicRefinementCreateSubdivisionLink(
      scene,
      candidates[0] ?? null,
      receiverElement,
      sourceElement,
      subInteraction,
      galerkinState,
      workspace, epsilon
    ) !== 0
      && !HierarchicalRefinementStrategy.refineRecursive(scene, candidates, subInteraction, galerkinState, workspace, epsilon)) {
      HierarchicalRefinementStrategy.hierarchicRefinementStoreInteraction(subInteraction, galerkinState, workspace);
    }

    Interaction.releaseWork(subInteraction);
  }

  /**
  An element that could not be regularly subdivided: light transport is done
  over the interaction instead (TypeScript safeguard, not expected)
  */
  private static unsubdividedLightTransport(
    interaction: Interaction,
    galerkinState: GalerkinState,
    workspace: RefinementWorkspace,
    epsilon: number,
  ): void {
    if (workspace.getRecord() !== null) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "HierarchicalRefinementStrategy::unsubdividedLightTransport", "Element that can not be subdivided in a parallel Jacobi iteration");
    }
    HierarchicalRefinementStrategy.hierarchicRefinementComputeLightTransport(
      interaction, workspace.getScratchVisibilityWorkspace(), galerkinState, epsilon);
  }

  private static hierarchicRefinementRegularSubdivideSource(
    scene: Scene,
    candidatesList: Array<RpkGeometry[] | null>,
    interaction: Interaction,
    isClusteredGeometry: boolean,
    galerkinState: GalerkinState,
    workspace: RefinementWorkspace,
    epsilon: number,
  ): void {
    const backup = candidatesList[0];
    HierarchicalRefinementStrategy.hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
    const sourceElement = interaction.getSourceElement();
    const receiverElement = interaction.getReceiverElement();

    HierarchicalRefinementStrategy.regularSubDivide(sourceElement, workspace, epsilon);
    if (sourceElement.getRegularSubElements() === null) {
      HierarchicalRefinementStrategy.unsubdividedLightTransport(interaction, galerkinState, workspace, epsilon);
      return;
    }

    for (let i = 0; i < 4; i++) {
      if (!(sourceElement.getRegularSubElements()![i] instanceof GalerkinElement)) {
        continue;
      }
      const child = sourceElement.getRegularSubElements()![i] as GalerkinElement;
      HierarchicalRefinementStrategy.refineOrForkSubInteraction(
        scene, candidatesList[0] ?? null, receiverElement, child, galerkinState, workspace, epsilon
      );
    }
    HierarchicalRefinementStrategy.hierarchicRefinementUnCull(candidatesList, galerkinState);
    candidatesList[0] = backup ?? null;
  }

  private static hierarchicRefinementRegularSubdivideReceiver(
    scene: Scene,
    candidatesList: Array<RpkGeometry[] | null>,
    interaction: Interaction,
    isClusteredGeometry: boolean,
    galerkinState: GalerkinState,
    workspace: RefinementWorkspace,
    epsilon: number,
  ): void {
    const backup = candidatesList[0];
    HierarchicalRefinementStrategy.hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
    const sourceElement = interaction.getSourceElement();
    const receiverElement = interaction.getReceiverElement();

    HierarchicalRefinementStrategy.regularSubDivide(receiverElement, workspace, epsilon);
    if (receiverElement.getRegularSubElements() === null) {
      HierarchicalRefinementStrategy.unsubdividedLightTransport(interaction, galerkinState, workspace, epsilon);
      return;
    }

    for (let i = 0; i < 4; i++) {
      if (!(receiverElement.getRegularSubElements()![i] instanceof GalerkinElement)) {
        continue;
      }
      const child = receiverElement.getRegularSubElements()![i] as GalerkinElement;
      HierarchicalRefinementStrategy.refineOrForkSubInteraction(
        scene, candidatesList[0] ?? null, child, sourceElement, galerkinState, workspace, epsilon
      );
    }
    HierarchicalRefinementStrategy.hierarchicRefinementUnCull(candidatesList, galerkinState);
    candidatesList[0] = backup ?? null;
  }

  private static hierarchicRefinementSubdivideSourceCluster(
    scene: Scene,
    candidatesList: Array<RpkGeometry[] | null>,
    interaction: Interaction,
    isClusteredGeometry: boolean,
    galerkinState: GalerkinState,
    workspace: RefinementWorkspace,
    epsilon: number,
  ): void {
    const backup = candidatesList[0];
    HierarchicalRefinementStrategy.hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
    const sourceElement = interaction.getSourceElement();
    const receiverElement = interaction.getReceiverElement();

    for (let i = 0;
      sourceElement.getIrregularSubElements() !== null && i < sourceElement.getIrregularSubElements()!.length;
      i++) {
      if (!(sourceElement.getIrregularSubElements()![i] instanceof GalerkinElement)) {
        continue;
      }
      const childElement = sourceElement.getIrregularSubElements()![i] as GalerkinElement;
      if (!childElement.isCluster()) {
        const patch = childElement.getPatch();
        if (patch !== null && (
          (receiverElement.isCluster() && receiverElement.getGeometry() !== null
            && receiverElement.getGeometry()!.getBoundingBox().isBehindPlane(patch.getNormal(), patch.getPlaneConstant()))
          || (!receiverElement.isCluster() && receiverElement.getPatch() !== null
            && !receiverElement.getPatch()!.facing(patch))
        )) {
          continue;
        }
      }
      HierarchicalRefinementStrategy.refineOrForkSubInteraction(
        scene, candidatesList[0] ?? null, receiverElement, childElement, galerkinState, workspace, epsilon
      );
    }
    HierarchicalRefinementStrategy.hierarchicRefinementUnCull(candidatesList, galerkinState);
    candidatesList[0] = backup ?? null;
  }

  private static hierarchicRefinementSubdivideReceiverCluster(
    scene: Scene,
    candidatesList: Array<RpkGeometry[] | null>,
    interaction: Interaction,
    isClusteredGeometry: boolean,
    galerkinState: GalerkinState,
    workspace: RefinementWorkspace,
    epsilon: number,
  ): void {
    const backup = candidatesList[0];
    HierarchicalRefinementStrategy.hierarchicRefinementCull(scene, candidatesList, interaction, isClusteredGeometry, galerkinState, epsilon);
    const sourceElement = interaction.getSourceElement();
    const receiverElement = interaction.getReceiverElement();

    for (let i = 0;
      receiverElement.getIrregularSubElements() !== null && i < receiverElement.getIrregularSubElements()!.length;
      i++) {
      if (!(receiverElement.getIrregularSubElements()![i] instanceof GalerkinElement)) {
        continue;
      }
      const child = receiverElement.getIrregularSubElements()![i] as GalerkinElement;
      if (!child.isCluster()) {
        const patch = child.getPatch();
        if (patch !== null && (
          (sourceElement.isCluster() && sourceElement.getGeometry() !== null
            && sourceElement.getGeometry()!.getBoundingBox().isBehindPlane(patch.getNormal(), patch.getPlaneConstant()))
          || (!sourceElement.isCluster() && sourceElement.getPatch() !== null
            && !sourceElement.getPatch()!.facing(patch))
        )) {
          continue;
        }
      }
      HierarchicalRefinementStrategy.refineOrForkSubInteraction(
        scene, candidatesList[0] ?? null, child, sourceElement, galerkinState, workspace, epsilon
      );
    }
    HierarchicalRefinementStrategy.hierarchicRefinementUnCull(candidatesList, galerkinState);
    candidatesList[0] = backup ?? null;
  }

  private static refineRecursive(
    scene: Scene,
    candidatesList: Array<RpkGeometry[] | null>,
    interaction: Interaction,
    galerkinState: GalerkinState,
    workspace: RefinementWorkspace,
    epsilon: number,
  ): boolean {
    let refined: boolean;

    const isClusteredGeometry = (candidatesList[0] === scene.clusteredGeometryList);
    switch (HierarchicalRefinementStrategy.hierarchicRefinementEvaluateInteraction(
      interaction, workspace.getScratchVisibilityWorkspace(), galerkinState, epsilon)) {
      case InteractionEvaluationCode.ACCURATE_ENOUGH:
        // A parallel Jacobi worker leaves light transport to the commit
        if (workspace.getRecord() === null) {
          HierarchicalRefinementStrategy.hierarchicRefinementComputeLightTransport(
            interaction, workspace.getScratchVisibilityWorkspace(), galerkinState, epsilon);
        }
        refined = false;
        break;
      case InteractionEvaluationCode.REGULAR_SUBDIVIDE_SOURCE:
        HierarchicalRefinementStrategy.hierarchicRefinementRegularSubdivideSource(
          scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon
        );
        refined = true;
        break;
      case InteractionEvaluationCode.REGULAR_SUBDIVIDE_RECEIVER:
        HierarchicalRefinementStrategy.hierarchicRefinementRegularSubdivideReceiver(
          scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon
        );
        refined = true;
        break;
      case InteractionEvaluationCode.SUBDIVIDE_SOURCE_CLUSTER:
        HierarchicalRefinementStrategy.hierarchicRefinementSubdivideSourceCluster(
          scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon
        );
        refined = true;
        break;
      case InteractionEvaluationCode.SUBDIVIDE_RECEIVER_CLUSTER:
        HierarchicalRefinementStrategy.hierarchicRefinementSubdivideReceiverCluster(
          scene, candidatesList, interaction, isClusteredGeometry, galerkinState, workspace, epsilon
        );
        refined = true;
        break;
      default:
        refined = false;
        break;
    }

    return refined;
  }

  private static refineInteraction(
    scene: Scene,
    interaction: Interaction,
    galerkinState: GalerkinState,
    workspace: RefinementWorkspace,
    epsilon: number,
  ): boolean {
    let candidateOccluderList: RpkGeometry[] | null = scene.clusteredGeometryList;

    if (galerkinState.exactVisibility !== 0 && interaction.getVisibility() === 255) {
      candidateOccluderList = null;
    }

    const arr: Array<RpkGeometry[] | null> = [candidateOccluderList];
    return HierarchicalRefinementStrategy.refineRecursive(scene, arr, interaction, galerkinState, workspace, epsilon);
  }

  public static refineInteractions(
    scene: Scene,
    parentElement: GalerkinElement,
    galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    HierarchicalRefinementStrategy.prepareRefinementIterationState(galerkinState);
    const workspace = new RefinementWorkspace(
      scene.getSceneQueryWorkspace(),
      galerkinState.formFactorWorkspace,
      galerkinState.scratchVisibilityWorkspace,
      null,
      null,
      null,
      epsilon,
    );
    const activePath = new Set<number>();
    HierarchicalRefinementStrategy.refineInteractionsInternal(scene, parentElement, galerkinState, activePath, workspace, epsilon);
  }

  private static refineInteractionsInternal(
    scene: Scene,
    parentElement: GalerkinElement,
    galerkinState: GalerkinState,
    activePath: Set<number>,
    workspace: RefinementWorkspace,
    epsilon: number,
  ): void {
    if (parentElement === null) {
      return;
    }

    const treeDepth = HierarchicalRefinementStrategy.refineTreeDepth;

    if (activePath.has(parentElement.getId())) {
      return;
    }

    activePath.add(parentElement.getId());
    HierarchicalRefinementStrategy.refineTreeDepth = treeDepth + 1;
    try {
      for (let i = 0;
        parentElement.getIrregularSubElements() !== null && i < parentElement.getIrregularSubElements()!.length;
        i++) {
        if (parentElement.getIrregularSubElements()![i] instanceof GalerkinElement) {
          HierarchicalRefinementStrategy.refineInteractionsInternal(
            scene,
            parentElement.getIrregularSubElements()![i] as GalerkinElement,
            galerkinState,
            activePath,
            workspace, epsilon
          );
        }
      }

      if (parentElement.getRegularSubElements() !== null) {
        for (let i = 0; i < 4; i++) {
          if (parentElement.getRegularSubElements()![i] instanceof GalerkinElement) {
            HierarchicalRefinementStrategy.refineInteractionsInternal(
              scene,
              parentElement.getRegularSubElements()![i] as GalerkinElement,
              galerkinState,
              activePath,
              workspace, epsilon
            );
          }
        }
      }

      // Refined interactions are removed with order-preserving in-place compaction
      // to avoid one temporary list plus O(n) indexOf/splice scans per element.
      // Only the interactions present when the loop starts are refined: the links
      // that their refinement stores in this same list (the receiver kept, the
      // source subdivided) already had their light transport when created. The
      // original RenderPark prepends them (InteractionListAdd), out of the
      // iteration's way; this list appends them, so they are kept but not
      // visited, or their light would be transported twice in the iteration
      const numberOfInteractions = parentElement.getNumberOfInteractions();
      let writeIndex = 0;
      for (let readIndex = 0; readIndex < parentElement.getNumberOfInteractions(); readIndex++) {
        const interaction = parentElement.getInteraction(readIndex);
        if (readIndex < numberOfInteractions
          && HierarchicalRefinementStrategy.refineInteraction(scene, interaction, galerkinState, workspace, epsilon)) {
          Interaction.interactionDestroy(interaction);
        }
        else {
          if (writeIndex !== readIndex) {
            parentElement.setInteraction(writeIndex, interaction);
          }
          writeIndex++;
        }
      }
      parentElement.truncateInteractions(writeIndex);
    }
    finally {
      activePath.delete(parentElement.getId());
      HierarchicalRefinementStrategy.refineTreeDepth = treeDepth;
    }
  }

  /**
  Parallel Jacobi refinement.
  With Jacobi iterations, refinement only reads state frozen during the
  iteration (radiance, potential, reflectivity, error thresholds), so the
  refinement of each interaction is independent of the others, except for what
  it changes: received radiance and potential (light transport), interaction
  lists (new links), the regular subdivision of elements and their ids and the
  shadow ray counters. The workers refine and compute form factors with their
  own scratch and record those changes; the commit then does them in the order
  of the serial refinement (refineInteractionsInternal), so that every floating
  point sum and every list is the serial one.
  Interactions are those of the element lists when the iteration starts, in the
  serial post-order. Neither the serial refinement nor the commit visits the links
  that an element's own refinement appends to its list (receiver kept, source
  subdivided): their light transport was done when they were created.
  TypeScript: the workers attach the main thread's shared tables and write
  only their records (see RefinementWorkers); the main thread alone commits.
  */
  private static parallelRefinementSupported(galerkinState: GalerkinState): boolean {
    return (galerkinState.clusteringStrategy === GalerkinClusteringStrategy.ISOTROPIC
      || galerkinState.clusteringStrategy === GalerkinClusteringStrategy.Z_VISIBILITY)
      && galerkinState.shaftCullMode === GalerkinShaftCullMode.NEVER_DO_SHAFT_CULLING
      && galerkinState.multiResolutionVisibility === 0;
  }

  private static numberOfRefinementThreads(galerkinState: GalerkinState): number {
    let threads = galerkinState.numberOfThreads;
    if (threads <= 0) {
      // As VITRAL's ParallelRaytracer.availableProcessors
      const count: number | undefined = typeof navigator !== "undefined" ? navigator.hardwareConcurrency : undefined;
      threads = count !== undefined && count > 0 ? count : 1;
    }
    return threads < 1 ? 1 : globalThis.Math.trunc(threads);
  }

  /**
  Collects, in the order of refineInteractionsInternal, the elements having
  interactions and their interactions
  */
  private static collectRefinementItems(
    parentElement: GalerkinElement,
    groups: RefinementGroup[],
    items: number[],
    activePath: Set<number>,
  ): void {
    if (activePath.has(parentElement.getId())) {
      return;
    }
    activePath.add(parentElement.getId());
    for (let i = 0;
      parentElement.getIrregularSubElements() !== null && i < parentElement.getIrregularSubElements()!.length;
      i++) {
      if (parentElement.getIrregularSubElements()![i] instanceof GalerkinElement) {
        HierarchicalRefinementStrategy.collectRefinementItems(
          parentElement.getIrregularSubElements()![i] as GalerkinElement, groups, items, activePath,
        );
      }
    }

    if (parentElement.getRegularSubElements() !== null) {
      for (let i = 0; i < 4; i++) {
        if (parentElement.getRegularSubElements()![i] instanceof GalerkinElement) {
          HierarchicalRefinementStrategy.collectRefinementItems(
            parentElement.getRegularSubElements()![i] as GalerkinElement, groups, items, activePath,
          );
        }
      }
    }
    activePath.delete(parentElement.getId());

    const numberOfInteractions = parentElement.getNumberOfInteractions();
    if (numberOfInteractions > 0) {
      groups.push(new RefinementGroup(parentElement, items.length, numberOfInteractions));
      for (let i = 0; i < numberOfInteractions; i++) {
        items.push(parentElement.getInteraction(i).getRow());
      }
    }
  }

  /**
  Light transport over the interactions, as if done one after the other in
  their order.
  With a clustering strategy other than isotropic, light transport to a receiver
  cluster writes the surface elements in it, which other receivers (the clusters
  containing it, or contained in it) write too, so it is done serially, with the
  solver's scratch visibility workspace; with Z-visibility, its renderings are
  made ahead (applyClusterLightTransports).
  TypeScript: in the main thread, the only one that writes the shared state
  (see RefinementWorkers); C++ splits it among its threads by the element
  written
  */
  private static applyLightTransports(
    transports: Interaction[],
    galerkinState: GalerkinState,
    numberOfThreads: number,
    epsilon: number,
  ): void {
    if (numberOfThreads > 1 && galerkinState.clusteringStrategy === GalerkinClusteringStrategy.Z_VISIBILITY) {
      HierarchicalRefinementStrategy.applyClusterLightTransports(transports, galerkinState, numberOfThreads, epsilon);
      return;
    }
    const n = transports.length;
    for (let i = 0; i < n; i++) {
      HierarchicalRefinementStrategy.hierarchicRefinementComputeLightTransport(
        transports[i]!, galerkinState.scratchVisibilityWorkspace, galerkinState, epsilon);
    }
  }

  /**
  Computes ahead, in the plan, what the light transport over the interaction
  takes from the scratch visibility renderer (Z-visibility clustering): the
  radiance of a source cluster and the samples of a receiver cluster seen from
  outside. It reads only state frozen during the iteration
  */
  private static planClusterTransport(
    interaction: Interaction,
    scratch: ScratchVisibilityWorkspace,
    galerkinState: GalerkinState,
    pool: number,
    samplePool: ElementSamples[],
    plan: ClusterTransportPlan,
    epsilon: number,
  ): void {
    if (interaction.getSourceElement() === interaction.getReceiverElement()) {
      return;
    }
    if (interaction.getSourceElement().isCluster()) {
      plan.setSourceRadiance(ClusterTraversalStrategy.sourceClusterRadiance(interaction, scratch, galerkinState, epsilon));
    }
    const pixelArea = HierarchicalRefinementStrategy.planPixelArea;
    if (interaction.getReceiverElement().isCluster()
      && ClusterTraversalStrategy.receiverSamples(interaction, scratch, galerkinState, pixelArea, epsilon)) {
      const visible = scratch.getVisibleElements();
      plan.setReceiverSamples(pixelArea[0]!, pool, samplePool.length, visible.length);
      for (let i = 0; i < visible.length; i++) {
        samplePool.push(visible[i]!);
      }
    }
  }

  // Out parameter of receiverSamples in planClusterTransport, reused
  private static readonly planPixelArea: number[] = [0.0];

  /**
  Light transport over the interactions with Z-visibility clustering, as if
  done one after the other in their order. In batches, the workers first render
  what each interaction needs into their own scratch visibility workspaces
  (planClusterTransport); then the transport sums are done serially, in order,
  from those plans.
  TypeScript: the planning of a batch is done in the main thread too, with
  one workspace and one sample pool (the workers take part only in the
  refinement phase, see RefinementWorkers), and the plans are reused from one
  batch to the next; the result is the same as C++'s, which plans with its
  numberOfThreads workers
  */
  private static applyClusterLightTransports(
    transports: Interaction[],
    galerkinState: GalerkinState,
    _numberOfThreads: number,
    epsilon: number,
  ): void {
    const n = transports.length;
    const batchSize = 16384;
    const workspace = new ScratchVisibilityWorkspace(galerkinState.scratchFrameBufferSize);
    // The samples the plans count; cleared, keeping their storage, from one
    // batch to the next
    const samplePools: ElementSamples[][] = [[]];
    const samplePool = samplePools[0]!;
    const plans: ClusterTransportPlan[] = new Array<ClusterTransportPlan>(globalThis.Math.min(batchSize, n));
    for (let i = 0; i < plans.length; i++) {
      plans[i] = new ClusterTransportPlan();
    }
    for (let first = 0; first < n; first += batchSize) {
      const end = globalThis.Math.min(first + batchSize, n);
      samplePool.length = 0;
      for (let i = first; i < end; i++) {
        const plan = plans[i - first]!;
        plan.clear();
        HierarchicalRefinementStrategy.planClusterTransport(transports[i]!, workspace, galerkinState, 0, samplePool, plan, epsilon);
      }
      for (let i = first; i < end; i++) {
        HierarchicalRefinementStrategy.receiverLightTransport(
          transports[i]!, galerkinState.scratchVisibilityWorkspace, plans[i - first]!, samplePools, galerkinState, epsilon);
        HierarchicalRefinementStrategy.sourceLightTransport(transports[i]!, galerkinState);
      }
    }
  }

  /**
  Does what the refinement task recorded, in its order: ids for new children,
  counting and storing each new link with its receiver, and the events of the
  tasks it forked, where it forked them. The interactions to transport light
  over (new links, and the interaction itself when it was not refined) are
  appended to transports, in the serial order.
  @return true when the task was a top-level interaction that was refined, so
  that it is to be destroyed
  */
  private static commitRefinementTask(
    scheduler: RefinementScheduler,
    workers: RefinementWorkers,
    task: RefinementTask,
    elements: GalerkinElementTable,
    transports: Interaction[],
    epsilon: number,
  ): boolean {
    const events = workers.getRecordEvents(task.getWorker());
    const event = new RefinementEvent();
    // The commit subdivides in the shared tables (the element is not subdivided
    // yet, or already is: then nothing is done)
    const subdivider = (element: GalerkinElement): void => {
      if (element.getRegularSubElements() === null) {
        element.regularSubDivide(epsilon);
      }
    };

    let offset = task.getFirstEvent();
    const end = task.getEndEvent();
    while (offset < end) {
      offset = event.read(events, offset, elements, subdivider);
      switch (event.getKind()) {
        case RefinementEvent.SUBDIVISION:
          // The committed subdivision, in the serial order (reserve(4) gives
          // the numbers, the constructor the ids, of the serial run)
          subdivider(event.getReceiver());
          break;
        case RefinementEvent.LINK: {
          const link = event.getLink();
          Interaction.countCreated(link);
          transports.push(link);
          link.getReceiverElement().addInteraction(link);
          break;
        }
        case RefinementEvent.FORK:
          HierarchicalRefinementStrategy.commitRefinementTask(
            scheduler, workers, scheduler.getForked(event.getTask()), elements, transports, epsilon
          );
          break;
        default:
          break;
      }
    }

    const interaction = task.getInteraction();
    if (interaction instanceof Interaction && !task.isRefined()) {
      transports.push(interaction);
    }
    return task.isRefined();
  }

  /**
  The refinement phase of a parallel Jacobi iteration, in every thread (the
  workers run it from RefinementWorkerRuntime): takes items and forked tasks
  and refines them, writing the thread's record
  */
  public static refinementPhase(
    scene: Scene,
    galerkinState: GalerkinState,
    workers: RefinementWorkers,
    numberOfThreads: number,
    epsilon: number,
  ): RefinementWorkspace {
    const numberOfItems = workers.getNumberOfItems();
    const chunk = globalThis.Math.max(1, globalThis.Math.min(64, globalThis.Math.trunc(numberOfItems / (8 * numberOfThreads))));
    const scheduler = new RefinementScheduler(workers, chunk, 4 * numberOfThreads, scene, galerkinState);
    const w = workers.getWorker();
    const record = new RefinementRecord(workers.getRecordEvents(w));
    const shadowStatistics = new RenderRayStatistics();
    let scratchVisibilityWorkspace: ScratchVisibilityWorkspace | null = null;
    if (galerkinState.clusteringStrategy === GalerkinClusteringStrategy.Z_VISIBILITY) {
      scratchVisibilityWorkspace = new ScratchVisibilityWorkspace(galerkinState.scratchFrameBufferSize);
    }
    const workspace = new RefinementWorkspace(
      scene.getSceneQueryWorkspace(),
      new FormFactorWorkspace(shadowStatistics),
      scratchVisibilityWorkspace,
      record,
      scheduler,
      galerkinState,
      epsilon,
    );
    let failure: unknown = null;
    try {
      const range = [0, 0];
      scheduler.startItems();
      while (scheduler.takeItems(range)) {
        for (let i = range[0]!; i < range[1]!; i++) {
          const task = scheduler.getItem(i);
          const firstEvent = record.getSize();
          const interaction = task.getInteraction();
          const refined = interaction instanceof Interaction
            && HierarchicalRefinementStrategy.refineInteraction(scene, interaction, galerkinState, workspace, epsilon);
          scheduler.setResult(task, w, firstEvent, record.getSize(), refined);
        }
      }
      scheduler.done();
      for (let task = scheduler.takeForked(workspace.getSubdivider()); task !== null;
        task = scheduler.takeForked(workspace.getSubdivider())) {
        const firstEvent = record.getSize();
        HierarchicalRefinementStrategy.refineSubInteraction(
          scene,
          task.getCandidatesList(),
          task.getReceiver(),
          task.getSource(),
          galerkinState,
          workspace, epsilon
        );
        scheduler.setResult(task, w, firstEvent, record.getSize(), false);
        scheduler.done();
      }
    }
    catch (error: unknown) {
      failure = error;
      scheduler.fail();
    }
    if (failure !== null || scheduler.hasFailed()) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "refineInteractionsInParallel",
        "A refinement worker failed" + (failure instanceof Error ? ": " + failure.message : ""));
    }
    workers.endRefinement(record.getSize(), shadowStatistics);
    // The phase is over: this thread's uncommitted sub-elements are forgotten
    workspace.dropUncommitted();
    return workspace;
  }

  /**
  Same result as refineInteractions with Jacobi iterations, bit for bit, but
  the refinement and form factors of the interactions are computed by
  GalerkinState.numberOfThreads workers, and what they change (light
  transport, new interactions, element ids) is then committed in the serial
  order. Configurations whose refinement reads or writes shared scratch
  (oriented clustering, shaft culling, multi-resolution visibility) are refined
  serially; with Z-visibility clustering each worker renders into its own
  scratch visibility workspace
  */
  public static refineInteractionsInParallel(
    scene: Scene,
    parentElement: GalerkinElement,
    galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    if (!HierarchicalRefinementStrategy.parallelRefinementSupported(galerkinState)) {
      if (galerkinState.iterationNumber <= 1) {
        VsdkLogger.reportMessage(null, VsdkLogger.WARNING, "refineInteractionsInParallel",
          "Parallel Jacobi needs isotropic or Z-visibility clustering, no shaft culling "
          + "and no multi-resolution visibility: refining serially");
      }
      HierarchicalRefinementStrategy.refineInteractions(scene, parentElement, galerkinState, epsilon);
      return;
    }

    const numberOfThreads = HierarchicalRefinementStrategy.numberOfRefinementThreads(galerkinState);

    HierarchicalRefinementStrategy.prepareRefinementIterationState(galerkinState);

    // The interactions of the element lists are the items, in the serial order
    const groups: RefinementGroup[] = [];
    const itemRows: number[] = [];
    HierarchicalRefinementStrategy.collectRefinementItems(parentElement, groups, itemRows, new Set<number>());
    const workers = RefinementWorkers.forThreads(numberOfThreads, galerkinState);
    workers.startIteration(itemRows, parentElement, galerkinState,
      (): RefinementWorkerInputData => RefinementWorkerInput.capture(scene, galerkinState, epsilon));

    // Phase 1: all the threads refine the items, and the sub-interactions subdivisions fork
    HierarchicalRefinementStrategy.refinementPhase(scene, galerkinState, workers, numberOfThreads, epsilon);
    workers.addShadowStatistics(galerkinState.getShadowStatistics());

    // Phase 2: commit in the serial order; light transport is collected, in
    // that order, and done at the end
    const scheduler = new RefinementScheduler(workers, 1, 0, scene, galerkinState);
    const elements = galerkinState.getElements();
    const transports: Interaction[] = [];
    for (let g = 0; g < groups.length; g++) {
      const group = groups[g]!;
      const groupElement = group.getElement();
      let writeIndex = 0;
      for (let readIndex = 0; readIndex < groupElement.getNumberOfInteractions(); readIndex++) {
        const o = groupElement.getInteraction(readIndex);
        // A link appended by this element's refinement (readIndex beyond the
        // items) is kept: its light transport was collected when committed
        let refined = false;
        if (readIndex < group.getNumberOfItems()) {
          refined = HierarchicalRefinementStrategy.commitRefinementTask(
            scheduler,
            workers,
            scheduler.getItemWithResult(group.getFirstItem() + readIndex),
            elements,
            transports, epsilon
          );
        }
        if (refined) {
          Interaction.interactionDestroy(o);
        }
        else {
          if (writeIndex !== readIndex) {
            groupElement.setInteraction(writeIndex, o);
          }
          writeIndex++;
        }
      }
      groupElement.truncateInteractions(writeIndex);
    }
    HierarchicalRefinementStrategy.applyLightTransports(transports, galerkinState, numberOfThreads, epsilon);
  }
}

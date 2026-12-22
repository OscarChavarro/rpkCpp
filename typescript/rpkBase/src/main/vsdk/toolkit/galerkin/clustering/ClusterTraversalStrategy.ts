import { String as JavaString } from "@vitral/base/java/lang/String";
import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { GalerkinClusteringStrategy } from "../configuration/GalerkinClusteringStrategy";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod";
import { GalerkinState } from "../hierarchicalModel/GalerkinState";
import { Interaction } from "../hierarchicalModel/Interaction";
import { ClusterLeafOperation } from "./ClusterLeafOperation";
import { MaximumRadianceAccumulator } from "./MaximumRadianceAccumulator";
import { OrientedGatherer } from "./OrientedGatherer";
import { PowerAccumulator } from "./PowerAccumulator";
import { ProjectedAreaAccumulator } from "./ProjectedAreaAccumulator";
import { ElementSamples } from "../hierarchicalModel/ElementSamples";
import { ScratchVisibilityStrategy } from "./ScratchVisibilityStrategy";
import type { ScratchVisibilityWorkspace } from "../hierarchicalModel/ScratchVisibilityWorkspace";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";

/**
The scratch workspace, used by the Z-visibility clustering strategy only (it
may be null for the others), is the one of the calling thread
*/
export class ClusterTraversalStrategy {
  public static traverseAllLeafElements(
    leafOperation: ClusterLeafOperation,
    parentElement: GalerkinElement,
    galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    if (parentElement === null) {
      return;
    }
    if (!parentElement.isCluster()) {
      leafOperation.apply(parentElement, galerkinState, epsilon);
    }
    else {
      for (let i = 0;
        parentElement.getIrregularSubElements() !== null && i < parentElement.getIrregularSubElements()!.length;
        i++) {
        if (parentElement.getIrregularSubElements()![i] instanceof GalerkinElement) {
          const childCluster = parentElement.getIrregularSubElements()![i] as GalerkinElement;
          ClusterTraversalStrategy.traverseAllLeafElements(leafOperation, childCluster, galerkinState, epsilon);
        }
      }
    }
  }

  public static clusterRadianceToSamplePoint(
    sourceElement: GalerkinElement,
    samplePoint: Vector3Dd,
    scratch: ScratchVisibilityWorkspace | null,
    galerkinState: GalerkinState,
    epsilon: number,
  ): ColorRgbMutable {
    if (sourceElement === null || galerkinState === null) {
      return new ColorRgbMutable();
    }
    switch (galerkinState.clusteringStrategy) {
      case GalerkinClusteringStrategy.ISOTROPIC:
        return new ColorRgbMutable((sourceElement.getRadiance() as ColorRgbMutable[])[0]!); // C++ returns the value
      case GalerkinClusteringStrategy.ORIENTED: {
        let sourceRadiance = new ColorRgbMutable();
        sourceRadiance.clear();
        const leafOperation = new PowerAccumulator(sourceRadiance, samplePoint);
        ClusterTraversalStrategy.traverseAllLeafElements(leafOperation, sourceElement, galerkinState, epsilon);
        sourceRadiance = leafOperation.getAccumulatedRadiance();
        sourceRadiance.scale(4.0 / sourceElement.getArea());
        return sourceRadiance;
      }
      case GalerkinClusteringStrategy.Z_VISIBILITY:
        if (!sourceElement.isCluster() || sourceElement.getGeometry()!.boundingBox.containsPointWithTolerance(samplePoint, 0.0)) {
          return new ColorRgbMutable((sourceElement.getRadiance() as ColorRgbMutable[])[0]!); // C++ returns the value
        }
        else {
          // Render pointers to the elements in the source cluster into the scratch frame
          // buffer, seen from the samplePoint point
          const boundingBox = ScratchVisibilityStrategy.scratchRenderElements(
            sourceElement, samplePoint, scratch!, galerkinState, epsilon);

          // Compute average radiance on the virtual screen
          const sourceRadiance = ScratchVisibilityStrategy.scratchRadiance(scratch!, galerkinState);

          // Area factor = area of virtual screen / source cluster area used for
          // form factor computation
          const areaFactor = (boundingBox.extent(0) * boundingBox.extent(1)) / (0.25 * sourceElement.getArea());
          sourceRadiance.scale(areaFactor);
          return sourceRadiance;
        }
      default:
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "clusterRadianceToSamplePoint", JavaString.format("Invalid clustering strategy %s\n", galerkinState.clusteringStrategy).toString());
        return new ColorRgbMutable();
    }
  }

  public static sourceClusterRadiance(
    link: Interaction,
    scratch: ScratchVisibilityWorkspace | null,
    galerkinState: GalerkinState,
    epsilon: number,
  ): ColorRgbMutable {
    const sourceElement = link.getSourceElement();
    const receiverElement = link.getReceiverElement();
    if (sourceElement === null || receiverElement === null || !sourceElement.isCluster() || sourceElement === receiverElement) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "sourceClusterRadiance", "Source and receiver are the same or receiver is not a cluster");
    }
    return ClusterTraversalStrategy.clusterRadianceToSamplePoint(sourceElement, receiverElement.midPoint(), scratch, galerkinState, epsilon);
  }

  public static surfaceProjectedAreaToSamplePoint(receiverElement: GalerkinElement, epsilon: number): number {
    if (receiverElement === null || receiverElement.getPatch() === null) {
      return 0.0;
    }
    let rcvCos: number;
    let dir = new Vector3Dd();
    const samplePoint = new Vector3Dd();

    dir = samplePoint.subtract(receiverElement.getPatch()!.midPoint());
    const distance = dir.length();
    if (distance < epsilon) {
      rcvCos = 1.0;
    }
    else {
      rcvCos = dir.dotProduct(receiverElement.getPatch()!.getNormal()) / distance;
    }
    if (rcvCos <= 0.0) {
      return 0.0;
    }
    return rcvCos * receiverElement.getArea();
  }

  public static receiverArea(
    link: Interaction,
    scratch: ScratchVisibilityWorkspace | null,
    galerkinState: GalerkinState,
    epsilon: number,
  ): number {
    const sourceElement = link.getSourceElement();
    const receiverElement = link.getReceiverElement();
    if (receiverElement === null || sourceElement === null) {
      return 0.0;
    }
    if (!receiverElement.isCluster() || sourceElement === receiverElement) {
      return receiverElement.getArea();
    }

    switch (galerkinState.clusteringStrategy) {
      case GalerkinClusteringStrategy.ISOTROPIC:
        return receiverElement.getArea();
      case GalerkinClusteringStrategy.ORIENTED: {
        const leafOperation = new ProjectedAreaAccumulator();
        ClusterTraversalStrategy.traverseAllLeafElements(leafOperation, receiverElement, galerkinState, epsilon);
        return leafOperation.getTotalProjectedArea();
      }
      case GalerkinClusteringStrategy.Z_VISIBILITY: {
        const samplePoint = sourceElement.midPoint();
        if (receiverElement.getGeometry()!.boundingBox.containsPointWithTolerance(samplePoint, 0.0)) {
          return receiverElement.getArea();
        }
        else {
          const boundingBox = ScratchVisibilityStrategy.scratchRenderElements(
            receiverElement, samplePoint, scratch!, galerkinState, epsilon);

          // Projected area is the number of non-background pixels over
          // the total number of pixels * area of the virtual screen
          const projectedArea =
            ScratchVisibilityStrategy.scratchNonBackgroundPixels(scratch!)
            * boundingBox.extent(0) * boundingBox.extent(1)
            / (scratch!.getBuffer().getViewportWidth() * scratch!.getBuffer().getViewportHeight());
          return projectedArea;
        }
      }
      default:
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "receiverArea", JavaString.format("Invalid clustering strategy %s", galerkinState.clusteringStrategy).toString());
        return receiverElement.getArea();
    }
  }

  public static isotropicGatherRadiance(
    rcv: GalerkinElement,
    areaFactor: number,
    link: Interaction,
    sourceRadiance: ColorRgbMutable[],
  ): void {
    const rcvRad = rcv.getReceivedRadiance() as ColorRgbMutable[];

    if (link.getNumberOfBasisFunctionsOnReceiver() === 1 && link.getNumberOfBasisFunctionsOnSource() === 1) {
      rcvRad[0]!.addScaled(rcvRad[0]!, areaFactor * link.getK()[0]!, sourceRadiance[0]!);
    }
    else {
      const a = globalThis.Math.min(link.getNumberOfBasisFunctionsOnReceiver(), rcv.getBasisSize());
      const b = globalThis.Math.min(link.getNumberOfBasisFunctionsOnSource(), link.getSourceElement().getBasisSize());
      for (let alpha = 0; alpha < a; alpha++) {
        for (let beta = 0; beta < b; beta++) {
          rcvRad[alpha]!.addScaled(
            rcvRad[alpha]!,
            areaFactor * link.getK()[alpha * link.getNumberOfBasisFunctionsOnSource() + beta]!,
            sourceRadiance[beta]!,
          );
        }
      }
    }
  }

  public static gatherRadiance(
    link: Interaction,
    srcRad: ColorRgbMutable[],
    scratch: ScratchVisibilityWorkspace | null,
    galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    const sourceElement = link.getSourceElement();
    const receiverElement = link.getReceiverElement();
    if (!receiverElement.isCluster() || sourceElement === receiverElement) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "gatherRadiance", "Source and receiver are the same or receiver is not a cluster");
    }

    switch (galerkinState.clusteringStrategy) {
      case GalerkinClusteringStrategy.ISOTROPIC:
        ClusterTraversalStrategy.isotropicGatherRadiance(receiverElement, 1.0, link, srcRad);
        break;
      case GalerkinClusteringStrategy.ORIENTED: {
        const leafOperation = new OrientedGatherer(link, srcRad);
        ClusterTraversalStrategy.traverseAllLeafElements(leafOperation, receiverElement, galerkinState, epsilon);
        break;
      }
      case GalerkinClusteringStrategy.Z_VISIBILITY: {
        const pixelArea = [0.0];
        if (ClusterTraversalStrategy.receiverSamples(link, scratch!, galerkinState, pixelArea, epsilon)) {
          const visible = scratch!.getVisibleElements();
          ClusterTraversalStrategy.gatherRadianceFromSamples(
            link, srcRad, pixelArea[0]!, visible, 0, visible.length);
        }
        else {
          const leafOperation = new OrientedGatherer(link, srcRad);
          ClusterTraversalStrategy.traverseAllLeafElements(leafOperation, receiverElement, galerkinState, epsilon);
        }
        break;
      }
      default:
        VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "gatherRadiance", JavaString.format("Invalid clustering strategy %s", galerkinState.clusteringStrategy).toString());
    }
  }

  /**
  Z-visibility clustering: when the receiver cluster of the link is seen from
  outside (the midpoint of the source lies outside its bounding box), renders
  its elements seen from that point and counts, in the workspace, how many
  samples each one covers. Returns false, rendering nothing, otherwise.
  @param pixelArea out: [0] is the area of the virtual screen a sample covers
  */
  public static receiverSamples(
    link: Interaction,
    scratch: ScratchVisibilityWorkspace,
    galerkinState: GalerkinState,
    pixelArea: number[],
    epsilon: number,
  ): boolean {
    const receiverElement = link.getReceiverElement();
    const samplePoint = link.getSourceElement().midPoint();
    if (receiverElement.getGeometry()!.boundingBox.containsPointWithTolerance(samplePoint, 0.0)) {
      return false;
    }

    const boundingBox = ScratchVisibilityStrategy.scratchRenderElements(receiverElement, samplePoint, scratch, galerkinState, epsilon);

    // Count how many pixels each element occupies in the scratch frame buffer
    ScratchVisibilityStrategy.scratchPixelsPerElement(scratch, galerkinState);

    // Area corresponding to one pixel in the scratch frame buffer (virtual screen)
    pixelArea[0] = ScratchVisibilityStrategy.scratchPixelArea(boundingBox, scratch);
    return true;
  }

  /**
  Gathers the radiance to each element of the receiver cluster that occupies at
  least one sample of its rendering, as counted by receiverSamples. The visible
  fraction of an element is estimated from its samples times pixelArea,
  normalized by one quarter of the receiver area. Each element receives one
  sum, so the order of the elements does not change the result: only the
  visible ones are visited, not every leaf of the cluster.
  TypeScript: the elements are numberOfVisibleElements of visibleElements from
  firstVisibleElement on (C++ takes a pointer to the first)
  */
  public static gatherRadianceFromSamples(
    link: Interaction,
    srcRad: ColorRgbMutable[],
    pixelArea: number,
    visibleElements: readonly ElementSamples[],
    firstVisibleElement: number,
    numberOfVisibleElements: number,
  ): void {
    for (let i = 0; i < numberOfVisibleElements; i++) {
      const visible = visibleElements[firstVisibleElement + i]!;
      const areaFactor = pixelArea * visible.getSamples() / (0.25 * link.getReceiverElement().getArea());
      ClusterTraversalStrategy.isotropicGatherRadiance(visible.getElement(), areaFactor, link, srcRad);
    }
  }

  public static maxRadiance(cluster: GalerkinElement, galerkinState: GalerkinState, epsilon: number): ColorRgbMutable {
    const leafOperation = new MaximumRadianceAccumulator();
    ClusterTraversalStrategy.traverseAllLeafElements(leafOperation, cluster, galerkinState, epsilon);
    return leafOperation.getAccumulatedRadiance();
  }
}

import { ColorRgbMutable } from "../../common/color/ColorRgbMutable";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import { Vector2Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector2Dd";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { GalerkinBasis } from "../hierarchicalModel/GalerkinBasis";
import { GalerkinClusteringStrategy } from "../configuration/GalerkinClusteringStrategy";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod";
import { GalerkinRole } from "../hierarchicalModel/GalerkinRole";
import { GalerkinState } from "../hierarchicalModel/GalerkinState";
import { Interaction } from "../hierarchicalModel/Interaction";
import { ShadowCache } from "../shaftCulling/ShadowCache";
import { RayHitFlag } from "../../environment/geometry/elements/RayHitFlag";
import type { CubatureRule } from "@vitral/base/vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule";
import { SceneQuery } from "../../scene/SceneQuery";
import type { SceneQueryWorkspace } from "../../scene/SceneQuery";
import { AxisAlignedBoundingBox } from "@vitral/base/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox";
import { RpkGeometry } from "../../skin/RpkGeometry";
import { Patch } from "../../environment/geometry/elements/Patch";
import { RayExclusionSet } from "../../environment/geometry/elements/RayExclusionSet";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import { FormFactorClusteredStrategy } from "./FormFactorClusteredStrategy";
import { FormFactorWorkspace } from "../hierarchicalModel/FormFactorWorkspace";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";

export class FormFactorStrategy {
  private static cachedShadowTest(
    shadowCache: ShadowCache,
    ray: Ray,
    shortenedDistance: number,
    exclusions: RayExclusionSet,
    workspace: FormFactorWorkspace,
    epsilon: number,
  ): boolean {
    const distance = workspace.getKernelDistance();
    distance[0] = shortenedDistance;
    return shadowCache.cacheHit(ray, distance, workspace.getKernelHitStore(), exclusions, epsilon) !== null;
  }

  private static shadowTestDiscretization(
    ray: Ray,
    geometrySceneList: RpkGeometry[] | null,
    sceneQuery: SceneQuery | null,
    sceneQueryWorkspace: SceneQueryWorkspace | null,
    shadowCache: ShadowCache,
    minimumDistance: number,
    hitStore: RpkRayHit,
    isSceneGeometry: boolean,
    isClusteredGeometry: boolean,
    exclusions: RayExclusionSet,
    workspace: FormFactorWorkspace,
    epsilon: number,
  ): RpkRayHit | null {
    const shadowStatistics = workspace.getShadowStatistics();
    shadowStatistics.recordShadowRay();
    const dist = workspace.getShadowTestDistance();
    dist[0] = minimumDistance;
    let hit = shadowCache.cacheHit(ray, dist, hitStore, exclusions, epsilon);
    if (hit !== null) {
      shadowStatistics.recordShadowCacheHit();
      return hit;
    }


    if (!isClusteredGeometry && !isSceneGeometry) {
      hit = RpkGeometry.listDiscretizationIntersect(
        geometrySceneList,
        ray,
        epsilon * dist[0]!,
        dist,
        RayHitFlag.FRONT | RayHitFlag.ANY,
        hitStore,
        exclusions, epsilon
      );
    }
    else if (sceneQuery !== null) {
      hit = sceneQuery.intersect(
        ray,
        epsilon * dist[0]!,
        dist,
        RayHitFlag.FRONT | RayHitFlag.ANY,
        hitStore,
        exclusions,
        sceneQueryWorkspace!,
      );
    }

    if (hit !== null && hit.getPatch() !== null) {
      shadowCache.addToShadowCache(hit.getPatch() as Patch);
    }
    return hit;
  }

  private static determineNodes(
    element: GalerkinElement,
    role: GalerkinRole,
    galerkinState: GalerkinState,
    cr: Array<CubatureRule | null>,
    x: Vector3Dd[],
  ): void {
    if (element === null || cr === null || cr.length === 0 || x === null) {
      return;
    }

    if (element.isCluster()) {
      cr[0] = galerkinState.getClusterRule();
      const bb = element.bounds(AxisAlignedBoundingBox.empty());
      const dx = bb.extent(0);
      const dy = bb.extent(1);
      const dz = bb.extent(2);
      const minX = bb.getMin().x();
      const minY = bb.getMin().y();
      const minZ = bb.getMin().z();
      for (let k = 0; cr[0] !== null && k < (cr[0] as CubatureRule).getNumberOfNodes() && k < x.length; k++) {
        if (x[k] === null) {
          x[k] = new Vector3Dd();
        }
        x[k]! = new Vector3Dd(minX + (cr[0] as CubatureRule).getU(k) * dx, minY + (cr[0] as CubatureRule).getV(k) * dy, minZ + (cr[0] as CubatureRule).getT(k) * dz);
      }
      return;
    }

    switch ((element.getPatch() as Patch).numberOfVertices) {
      case 3:
        cr[0] = (role === GalerkinRole.RECEIVER)
          ? galerkinState.getReceiverTriangleCubatureRule()
          : galerkinState.getSourceTriangleCubatureRule();
        break;
      case 4:
        cr[0] = (role === GalerkinRole.RECEIVER)
          ? galerkinState.getReceiverQuadCubatureRule()
          : galerkinState.getSourceQuadCubatureRule();
        break;
      default:
        cr[0] = null;
        return;
    }

    const topTransform = element.topTransform();

    for (let k = 0; cr[0] !== null && k < (cr[0] as CubatureRule).getNumberOfNodes() && k < x.length; k++) {
      if (x[k] === null) {
        x[k] = new Vector3Dd();
      }
      let node = new Vector2Dd((cr[0] as CubatureRule).getU(k), (cr[0] as CubatureRule).getV(k));
      if (topTransform !== null) {
        node = topTransform.transformPoint(node);
      }
      x[k] = (element.getPatch() as Patch).uniformPoint(node.x, node.y) ?? x[k]!;
    }
  }

  private static evaluatePointsPairKernel(
    shadowCache: ShadowCache,
    sceneQuery: SceneQuery | null,
    sceneQueryWorkspace: SceneQueryWorkspace | null,
    x: Vector3Dd,
    y: Vector3Dd,
    receiverElement: GalerkinElement,
    sourceElement: GalerkinElement,
    shadowGeometryList: RpkGeometry[] | null,
    isSceneGeometry: boolean,
    isClusteredGeometry: boolean,
    galerkinState: GalerkinState,
    exclusions: RayExclusionSet,
    workspace: FormFactorWorkspace,
    epsilon: number,
  ): number {
    let ray = Ray.fromAffine(y, x.subtract(y));
    const distance = ray.getDirection().length();
    if (distance < epsilon) {
      return 0.0;
    }
    ray = ray.withDirection(ray.getDirection().multiplyByInverse(distance, epsilon));

    let cosThetaY: number;
    if (sourceElement.isCluster()) {
      cosThetaY = 0.25;
    }
    else {
      cosThetaY = ray.getDirection().dotProduct((sourceElement.getPatch() as Patch).getNormal());
      if (cosThetaY <= 0.0) {
        return 0.0;
      }
    }

    let cosThetaX: number;
    if (receiverElement.isCluster()) {
      cosThetaX = 0.25;
    }
    else {
      cosThetaX = -ray.getDirection().dotProduct((receiverElement.getPatch() as Patch).getNormal());
      if (cosThetaX <= 0.0) {
        return 0.0;
      }
    }

    const formFactorKernelTerm = cosThetaX * cosThetaY / (globalThis.Math.PI * distance * distance);
    const shortenedDistance = distance * (1.0 - epsilon);

    let visibilityFactor: number;
    if (shadowGeometryList === null || shadowGeometryList.length === 0) {
      visibilityFactor = 1.0;
    }
    else if (galerkinState.multiResolutionVisibility === 0) {
      const hitStore = workspace.getKernelHitStore();
      const h = FormFactorStrategy.shadowTestDiscretization(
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
        workspace, epsilon
      );
      visibilityFactor = (h === null) ? 1.0 : 0.0;
    }
    else if (FormFactorStrategy.cachedShadowTest(shadowCache, ray, shortenedDistance, exclusions, workspace, epsilon)) {
      visibilityFactor = 0.0;
    }
    else {
      const minimumFeatureSize = 2.0
        * globalThis.Math.sqrt(galerkinState.getSceneRadiometry()!.getTotalArea() * galerkinState.relMinElemArea / globalThis.Math.PI);
      visibilityFactor = FormFactorClusteredStrategy.geomListMultiResolutionVisibility(
        shadowGeometryList,
        shadowCache,
        ray,
        shortenedDistance,
        sourceElement.getBlockerSize(),
        minimumFeatureSize,
        exclusions, epsilon
      );
    }

    return formFactorKernelTerm * visibilityFactor;
  }

  public static computeAreaToAreaFormFactorVisibility(
    sceneQuery: SceneQuery | null,
    sceneQueryWorkspace: SceneQueryWorkspace | null,
    formFactorWorkspace: FormFactorWorkspace,
    geometryShadowList: RpkGeometry[] | null,
    isSceneGeometry: boolean,
    isClusteredGeometry: boolean,
    link: Interaction,
    galerkinState: GalerkinState,
    epsilon: number,
  ): void {
    const receiverElement = link.getReceiverElement();
    const sourceElement = link.getSourceElement();
    if (receiverElement === null || sourceElement === null) {
      link.setVisibility(0);
      return;
    }

    let m = link.getNumberOfBasisFunctionsOnReceiver() * link.getNumberOfBasisFunctionsOnSource();
    if (m <= 0) {
      m = 1;
    }
    const K = link.getK(); // The row holds getCoefficientsPerLink >= m coefficients
    for (let i = 0; i < m; i++) {
      K[i] = 0.0;
    }

    if (receiverElement.isCluster() || sourceElement.isCluster()) {
      const receiverBoundingBox = receiverElement.bounds(AxisAlignedBoundingBox.empty());
      const sourceBoundingBox = sourceElement.bounds(AxisAlignedBoundingBox.empty());
      if (!receiverBoundingBox.isDisjointFrom(sourceBoundingBox)) {
        link.setDeltaK(1.0);
        link.setNumberOfReceiverCubaturePositions(1);
        link.setVisibility(128);
        return;
      }
    }
    else if (receiverElement === sourceElement) {
      link.setDeltaK(0.0);
      link.setNumberOfReceiverCubaturePositions(1);
      link.setVisibility(0);
      return;
    }

    // If the receiver is another one than before, determine the cubature rule to be
    // used on it and the nodes (positions on the patch); same for the source element
    // The cubature rules, nodes and kernel values of the last pair are kept in
    // the form factor workspace
    const cachedX = formFactorWorkspace.getReceiverNodes();
    const cachedY = formFactorWorkspace.getSourceNodes();
    const cachedGxy = formFactorWorkspace.getKernel();
    const sameReceiver = receiverElement === formFactorWorkspace.getLastReceiver();
    const sameSource = sourceElement === formFactorWorkspace.getLastSource();
    if (!sameReceiver) {
      const receiverCubatureRuleRef: Array<CubatureRule | null> = [formFactorWorkspace.getReceiverCubatureRule()];
      FormFactorStrategy.determineNodes(receiverElement, GalerkinRole.RECEIVER, galerkinState, receiverCubatureRuleRef, cachedX);
      formFactorWorkspace.setReceiverCubatureRule(receiverCubatureRuleRef[0] ?? null);
    }
    if (!sameSource) {
      const sourceCubatureRuleRef: Array<CubatureRule | null> = [formFactorWorkspace.getSourceCubatureRule()];
      FormFactorStrategy.determineNodes(sourceElement, GalerkinRole.SOURCE, galerkinState, sourceCubatureRuleRef, cachedY);
      formFactorWorkspace.setSourceCubatureRule(sourceCubatureRuleRef[0] ?? null);
    }

    const receiverCubatureRule = formFactorWorkspace.getReceiverCubatureRule();
    const sourceCubatureRule = formFactorWorkspace.getSourceCubatureRule();
    if (receiverCubatureRule === null || sourceCubatureRule === null) {
      link.setDeltaK(0.0);
      link.setNumberOfReceiverCubaturePositions(1);
      link.setVisibility(0);
      return;
    }

    // Evaluate the radiosity kernel between each pair of nodes on the source and the
    // receiver element only if at least the receiver or the source changed since last time
    if (!sameReceiver || !sameSource) {
      const shadowCache = new ShadowCache();
      // Exclude the patches in order to avoid immediate self-intersections
      const receiverGeometry = receiverElement.isCluster() ? receiverElement.getGeometry() : null;
      const sourceGeometry = sourceElement.isCluster() ? sourceElement.getGeometry() : null;
      const exclusions = new RayExclusionSet(
        receiverElement.isCluster() ? null : receiverElement.getPatch(),
        (receiverElement.isCluster() || receiverElement.getPatch() === null) ? null : receiverElement.getPatch()!.twin,
        sourceElement.isCluster() ? null : sourceElement.getPatch(),
        (sourceElement.isCluster() || sourceElement.getPatch() === null) ? null : sourceElement.getPatch()!.twin,
        receiverGeometry,
        receiverGeometry !== null ? receiverGeometry.getFirstFaceIndex() : 0,
        receiverGeometry !== null ? receiverGeometry.getLastFaceIndex() : -1,
        sourceGeometry,
        sourceGeometry !== null ? sourceGeometry.getFirstFaceIndex() : 0,
        sourceGeometry !== null ? sourceGeometry.getLastFaceIndex() : -1
      );


      let cachedMaximumKernelValue = 0.0;
      let cachedVisibilityCount = 0;
      for (let r = 0; r < receiverCubatureRule.getNumberOfNodes(); r++) {
        for (let s = 0; s < sourceCubatureRule.getNumberOfNodes(); s++) {
          cachedGxy[r]![s] = FormFactorStrategy.evaluatePointsPairKernel(
            shadowCache,
            sceneQuery,
            sceneQueryWorkspace,
            cachedX[r]!,
            cachedY[s]!,
            receiverElement,
            sourceElement,
            geometryShadowList,
            isSceneGeometry,
            isClusteredGeometry,
            galerkinState,
            exclusions,
            formFactorWorkspace, epsilon
          );
          if (cachedGxy[r]![s]! > cachedMaximumKernelValue) {
            cachedMaximumKernelValue = cachedGxy[r]![s]!;
          }
          if (globalThis.Math.abs(cachedGxy[r]![s]!) > epsilon) {
            cachedVisibilityCount++;
          }
        }
      }

      formFactorWorkspace.setMaximumKernelValue(cachedMaximumKernelValue);
      formFactorWorkspace.setVisibilityCount(cachedVisibilityCount);
      FormFactorStrategy.boundPointToAreaFormFactors(receiverCubatureRule, sourceCubatureRule, sourceElement.getArea(), cachedGxy);
    }

    const maximumKernelValue = formFactorWorkspace.getMaximumKernelValue();
    const Gxy = cachedGxy;
    const visibilityCount = formFactorWorkspace.getVisibilityCount();

    if (visibilityCount !== 0) {
      if (link.getNumberOfBasisFunctionsOnReceiver() === 1 && link.getNumberOfBasisFunctionsOnSource() === 1) {
        FormFactorClusteredStrategy.doConstantAreaToAreaFormFactor(
          link,
          receiverCubatureRule,
          sourceCubatureRule,
          Gxy,
        );
      }
      else {
        FormFactorStrategy.doHigherOrderAreaToAreaFormFactor(
          link,
          receiverCubatureRule,
          sourceCubatureRule,
          Gxy,
          galerkinState,
        );
      }
    }
    else {
      link.getK()[0]! = 0.0;
      link.setDeltaK(0.0);
      link.setNumberOfReceiverCubaturePositions(1);
    }

    link.setVisibility(globalThis.Math.trunc((255.0 * visibilityCount)
      / (receiverCubatureRule.getNumberOfNodes() * sourceCubatureRule.getNumberOfNodes())));
    if (galerkinState.exactVisibility !== 0 && geometryShadowList !== null && link.getVisibility() === 255) {
      link.setVisibility(254);
    }

    if (galerkinState.clusteringStrategy === GalerkinClusteringStrategy.ISOTROPIC
      && (receiverElement.isCluster() || sourceElement.isCluster())) {
      link.setDeltaK(maximumKernelValue * sourceElement.getArea());
      link.setNumberOfReceiverCubaturePositions(1);
    }
    formFactorWorkspace.setLastPair(receiverElement, sourceElement);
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
  private static boundPointToAreaFormFactors(
    receiverCubatureRule: CubatureRule | null,
    sourceCubatureRule: CubatureRule | null,
    sourceArea: number,
    Gxy: number[][],
  ): void {
    for (let k = 0; receiverCubatureRule !== null && sourceCubatureRule !== null && k < receiverCubatureRule.getNumberOfNodes(); k++) {
      let g = 0.0;
      for (let l = 0; l < sourceCubatureRule.getNumberOfNodes(); l++) {
        g += sourceCubatureRule.getWeight(l) * Gxy[k]![l]!;
      }
      g *= sourceArea;
      if (g > 1.0) {
        const scale = 1.0 / g;
        for (let l = 0; l < sourceCubatureRule.getNumberOfNodes(); l++) {
          Gxy[k]![l]! *= scale;
        }
      }
    }
  }

  private static doHigherOrderAreaToAreaFormFactor(
    twoPatchesInteraction: Interaction,
    receiverCubatureRule: CubatureRule,
    sourceCubatureRule: CubatureRule,
    Gxy: number[][],
    galerkinState: GalerkinState,
  ): void {
    const receiverElement = twoPatchesInteraction.getReceiverElement();
    const sourceElement = twoPatchesInteraction.getSourceElement();

    const receiverBasis = receiverElement.isCluster()
      ? null
      : GalerkinBasis.basisForVertexCount((receiverElement.getPatch() as Patch).numberOfVertices);
    const sourceBasis = sourceElement.isCluster()
      ? null
      : GalerkinBasis.basisForVertexCount((sourceElement.getPatch() as Patch).numberOfVertices);

    const sourceRadiance = (galerkinState.galerkinIterationMethod === GalerkinIterationMethod.SOUTH_WELL)
      ? (sourceElement.getUnShotRadiance() as ColorRgbMutable[])
      : (sourceElement.getRadiance() as ColorRgbMutable[]);

    const deltaRadiance = new Array<ColorRgbMutable>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES);
    for (let i = 0; i < deltaRadiance.length; i++) {
      deltaRadiance[i] = new ColorRgbMutable();
    }
    const gMin = [Numeric.HUGE_DOUBLE_VALUE];
    const gMax = [-Numeric.HUGE_DOUBLE_VALUE];

    FormFactorStrategy.computeInteractionFormFactor(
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
      twoPatchesInteraction,
    );

    FormFactorStrategy.computeInteractionError(
      receiverCubatureRule,
      receiverElement,
      gMin[0]!,
      gMax[0]!,
      sourceRadiance,
      deltaRadiance,
      twoPatchesInteraction,
    );
  }

  private static computeInteractionError(
    receiverCubatureRule: CubatureRule,
    receiverElement: GalerkinElement,
    gMin: number,
    gMax: number,
    sourceRadiance: ColorRgbMutable[],
    deltaRadiance: ColorRgbMutable[],
    link: Interaction,
  ): void {
    if (sourceRadiance[0]!.isBlack()) {
      const gAverage = link.getK()[0]! / receiverElement.getArea();
      link.setDeltaK(gMax - gAverage);
      if (gAverage - gMin > link.getDeltaK()) {
        link.setDeltaK(gAverage - gMin);
      }
    }
    else {
      link.setDeltaK(0.0);
      for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
        deltaRadiance[k]!.divide(deltaRadiance[k]!, sourceRadiance[0]!);
        const delta = globalThis.Math.abs(deltaRadiance[k]!.maximumComponent());
        if (delta > link.getDeltaK()) {
          link.setDeltaK(delta);
        }
      }
    }
    link.setNumberOfReceiverCubaturePositions(1);
  }

  private static computeInteractionFormFactor(
    receiverCubatureRule: CubatureRule,
    sourceCubatureRule: CubatureRule,
    Gxy: number[][],
    sourceElement: GalerkinElement,
    receiverElement: GalerkinElement,
    sourceBasis: GalerkinBasis | null,
    receiverBasis: GalerkinBasis | null,
    sourceRadiance: ColorRgbMutable[],
    gMin: number[],
    gMax: number[],
    deltaRadiance: ColorRgbMutable[],
    twoPatchesInteraction: Interaction,
  ): void {
    const receiverPhi = new Array<number[]>(GalerkinBasis.MAX_BASIS_SIZE);
    for (let i = 0; i < GalerkinBasis.MAX_BASIS_SIZE; i++) {
      receiverPhi[i] = new Array<number>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES).fill(0.0);
    }

    for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
      if (receiverElement.isCluster()) {
        receiverPhi[0]![k] = 1.0;
      }
      else {
        for (let alpha = 0; alpha < twoPatchesInteraction.getNumberOfBasisFunctionsOnReceiver() && receiverBasis !== null; alpha++) {
          receiverPhi[alpha]![k] = receiverBasis.function[alpha]!(receiverCubatureRule.getU(k), receiverCubatureRule.getV(k));
        }
      }
    }

    const sourcePhi = new Array<number>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES).fill(0.0);
    for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
      deltaRadiance[k]!.clear();
    }

    for (let beta = 0; beta < twoPatchesInteraction.getNumberOfBasisFunctionsOnSource(); beta++) {
      if (sourceElement.isCluster()) {
        for (let l = 0; l < sourceCubatureRule.getNumberOfNodes(); l++) {
          sourcePhi[l] = 1.0;
        }
      }
      else {
        for (let l = 0; l < sourceCubatureRule.getNumberOfNodes() && sourceBasis !== null; l++) {
          sourcePhi[l] = sourceBasis.function[beta]!(sourceCubatureRule.getU(l), sourceCubatureRule.getV(l));
        }
      }

      const gBeta = new Array<number>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES).fill(0.0);
      const deltaBeta = new Array<number>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES).fill(0.0);

      for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
        gBeta[k] = 0.0;
        for (let l = 0; l < sourceCubatureRule.getNumberOfNodes(); l++) {
          gBeta[k]! += sourceCubatureRule.getWeight(l) * Gxy[k]![l]! * sourcePhi[l]!;
        }
        gBeta[k]! *= sourceElement.getArea();
        deltaBeta[k] = -gBeta[k]!;
      }

      for (let alpha = 0; alpha < twoPatchesInteraction.getNumberOfBasisFunctionsOnReceiver(); alpha++) {
        let gAlphaBeta = 0.0;
        for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
          gAlphaBeta += receiverCubatureRule.getWeight(k) * receiverPhi[alpha]![k]! * gBeta[k]!;
        }
        twoPatchesInteraction.getK()[alpha * twoPatchesInteraction.getNumberOfBasisFunctionsOnSource() + beta] =
          receiverElement.getArea() * gAlphaBeta;
        for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
          deltaBeta[k]! += gAlphaBeta * receiverPhi[alpha]![k]!;
        }
      }

      for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
        deltaRadiance[k]!.addScaled(deltaRadiance[k]!, deltaBeta[k]!, sourceRadiance[beta]!);
      }

      if (beta === 0) {
        for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
          if (gBeta[k]! < gMin[0]!) {
            gMin[0] = gBeta[k]!;
          }
          if (gBeta[k]! > gMax[0]!) {
            gMax[0] = gBeta[k]!;
          }
        }
      }
    }
  }
}

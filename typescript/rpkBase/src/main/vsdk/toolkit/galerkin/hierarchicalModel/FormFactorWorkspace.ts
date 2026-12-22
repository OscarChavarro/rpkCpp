import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { RpkRayHit } from "../../environment/geometry/elements/RpkRayHit";
import type { RenderRayStatistics } from "@vitral/base/vsdk/toolkit/common/statistics/RenderRayStatistics";
import type { GalerkinElement } from "./GalerkinElement";
import type { CubatureRule } from "@vitral/base/vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule";

/**
Scratch of the area to area form factor computation. Very often the source or
receiver element is the same as in the previous computation, so the cubature
rules, nodes and kernel values of the last element pair are kept here and
reused.

Workspace: mutable, owned by the solver (the serial one) or by a parallel
Jacobi worker, and passed explicitly to FormFactorStrategy.
It also tells where the shadow rays are counted (the global statistics, or the
counters of a worker, added to them afterwards).

TypeScript adaptation: the ray, hit record and distance cells that the C++
port keeps on the stack live here too, so the computation allocates nothing.
*/
export class FormFactorWorkspace {
  // Capacity of the per-node arrays: the largest number of nodes of a
  // cubature rule the solver may use (GalerkinState checks its rules)
  public static readonly MAXIMUM_CUBATURE_NODES = 20;

  private lastReceiver: GalerkinElement | null = null;
  private lastSource: GalerkinElement | null = null;
  private receiverCubatureRule: CubatureRule | null = null;
  private sourceCubatureRule: CubatureRule | null = null;
  private readonly receiverNodes: Vector3Dd[];
  private readonly sourceNodes: Vector3Dd[];
  private readonly kernel: number[][];
  private maximumKernelValue = 0.0;
  private visibilityCount = 0; // Number of rays that "pass" occluders
  private readonly shadowStatistics: RenderRayStatistics; // Not owned

  private readonly kernelHitStore = new RpkRayHit();
  private readonly kernelDistance = [0.0];
  private readonly shadowTestDistance = [0.0];

  public constructor(inShadowStatistics: RenderRayStatistics) {
    this.shadowStatistics = inShadowStatistics;
    this.receiverNodes = [];
    this.sourceNodes = [];
    this.kernel = [];
    for (let i = 0; i < FormFactorWorkspace.MAXIMUM_CUBATURE_NODES; i++) {
      this.receiverNodes.push(new Vector3Dd());
      this.sourceNodes.push(new Vector3Dd());
      this.kernel.push(new Array<number>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES).fill(0.0));
    }
  }

  public getLastReceiver(): GalerkinElement | null {
    return this.lastReceiver;
  }

  public getLastSource(): GalerkinElement | null {
    return this.lastSource;
  }

  public setLastPair(receiver: GalerkinElement, source: GalerkinElement): void {
    this.lastReceiver = receiver;
    this.lastSource = source;
  }

  public getReceiverCubatureRule(): CubatureRule | null {
    return this.receiverCubatureRule;
  }

  public getSourceCubatureRule(): CubatureRule | null {
    return this.sourceCubatureRule;
  }

  public setReceiverCubatureRule(rule: CubatureRule | null): void {
    this.receiverCubatureRule = rule;
  }

  public setSourceCubatureRule(rule: CubatureRule | null): void {
    this.sourceCubatureRule = rule;
  }

  public getReceiverNodes(): Vector3Dd[] {
    return this.receiverNodes;
  }

  public getSourceNodes(): Vector3Dd[] {
    return this.sourceNodes;
  }

  public getKernel(): number[][] {
    return this.kernel;
  }

  public getMaximumKernelValue(): number {
    return this.maximumKernelValue;
  }

  public setMaximumKernelValue(value: number): void {
    this.maximumKernelValue = value;
  }

  public getVisibilityCount(): number {
    return this.visibilityCount;
  }

  public setVisibilityCount(value: number): void {
    this.visibilityCount = value;
  }

  public getShadowStatistics(): RenderRayStatistics {
    return this.shadowStatistics;
  }

  public getKernelHitStore(): RpkRayHit {
    return this.kernelHitStore;
  }

  public getKernelDistance(): number[] {
    return this.kernelDistance;
  }

  public getShadowTestDistance(): number[] {
    return this.shadowTestDistance;
  }
}

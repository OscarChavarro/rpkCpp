import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Matrix2x2 } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Matrix2x2";
import { ApproximationTypeDescription } from "./ApproximationTypeDescription";
import { Basismcrad } from "./Basismcrad";
import { Basistrimcrad } from "./Basistrimcrad";
import { StochasticRadiosityBasis } from "./StochasticRadiosityBasis";
import { StochasticRadiosityElementTypeInfo } from "./StochasticRadiosityElementTypeInfo";

export class StochasticRadiosityBasisState {
  public static readonly NUMBER_OF_APPROXIMATION_TYPES = 5;

  public approxDesc: ApproximationTypeDescription[];
  public basis: StochasticRadiosityBasis[][];
  public triBasis: StochasticRadiosityBasis;
  public quadBasis: StochasticRadiosityBasis;
  public dummyBasis: StochasticRadiosityBasis;
  public clusterBasis: StochasticRadiosityBasis;
  public quadUpTransform: Matrix2x2[];
  public triangleUpTransform: Matrix2x2[];
  public inited: boolean;

  public static readonly oneBasisTable = [
    (u: number, v: number): number => Basismcrad.oneBasis(u, v),
  ];

  public constructor() {
    this.approxDesc = new Array<ApproximationTypeDescription>(StochasticRadiosityBasisState.NUMBER_OF_APPROXIMATION_TYPES);
    for (let i = 0; i < this.approxDesc.length; i++) {
      this.approxDesc[i] = new ApproximationTypeDescription();
    }

    this.basis = new Array<StochasticRadiosityBasis[]>(StochasticRadiosityElementTypeInfo.NUMBER_OF_ELEMENT_TYPES);
    for (let i = 0; i < this.basis.length; i++) {
      this.basis[i] = new Array<StochasticRadiosityBasis>(StochasticRadiosityBasisState.NUMBER_OF_APPROXIMATION_TYPES);
    }

    this.triBasis = Basistrimcrad.createBasis();
    this.quadBasis = Basismcrad.stochasticRadiosityCreateQuadBasis();

    this.dummyBasis = new StochasticRadiosityBasis();
    this.dummyBasis.description = "dummy basis";
    this.dummyBasis.size = 0;
    this.dummyBasis.function = null;
    this.dummyBasis.dualFunction = null;
    this.dummyBasis.regularFilter = null;

    this.clusterBasis = new StochasticRadiosityBasis();
    this.clusterBasis.description = "cluster basis";
    this.clusterBasis.size = 1;
    this.clusterBasis.function = StochasticRadiosityBasisState.oneBasisTable;
    this.clusterBasis.dualFunction = StochasticRadiosityBasisState.oneBasisTable;
    this.clusterBasis.regularFilter = null;

    this.quadUpTransform = new Array<Matrix2x2>(4);
    this.triangleUpTransform = new Array<Matrix2x2>(4);

    this.approxDesc[0]!.name = "constant";
    this.approxDesc[0]!.basis_size = 1;
    this.approxDesc[1]!.name = "linear";
    this.approxDesc[1]!.basis_size = 3;
    this.approxDesc[2]!.name = "bilinear";
    this.approxDesc[2]!.basis_size = 4;
    this.approxDesc[3]!.name = "quadratic";
    this.approxDesc[3]!.basis_size = 6;
    this.approxDesc[4]!.name = "cubic";
    this.approxDesc[4]!.basis_size = 10;

    this.quadUpTransform[0] = StochasticRadiosityBasisState.createTransform(0.5, 0.0, 0.0, 0.5, 0.0, 0.0);
    this.quadUpTransform[1] = StochasticRadiosityBasisState.createTransform(0.5, 0.0, 0.0, 0.5, 0.5, 0.0);
    this.quadUpTransform[2] = StochasticRadiosityBasisState.createTransform(0.5, 0.0, 0.0, 0.5, 0.0, 0.5);
    this.quadUpTransform[3] = StochasticRadiosityBasisState.createTransform(0.5, 0.0, 0.0, 0.5, 0.5, 0.5);

    this.triangleUpTransform[0] = StochasticRadiosityBasisState.createTransform(0.5, 0.0, 0.0, 0.5, 0.0, 0.0);
    this.triangleUpTransform[1] = StochasticRadiosityBasisState.createTransform(0.5, 0.0, 0.0, 0.5, 0.5, 0.0);
    this.triangleUpTransform[2] = StochasticRadiosityBasisState.createTransform(0.5, 0.0, 0.0, 0.5, 0.0, 0.5);
    this.triangleUpTransform[3] = StochasticRadiosityBasisState.createTransform(-0.5, 0.0, 0.0, -0.5, 0.5, 0.5);

    this.inited = false;
  }

  public static setActiveState(state: StochasticRadiosityBasisState): void {
    StochasticRadiosityBasisState.activeStatePtr = state;
  }

  public static activeState(): StochasticRadiosityBasisState {
    if (StochasticRadiosityBasisState.activeStatePtr === null) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "StochasticRadiosityBasisState::activeState", "Stochastic radiosity basis state was not initialized");
    }
    return StochasticRadiosityBasisState.activeStatePtr!;
  }

  public static createTransform(m00: number, m01: number, m10: number, m11: number, t0: number, t1: number): Matrix2x2 {
    return new Matrix2x2(m00, m01, m10, m11, t0, t1);
  }

  private static activeStatePtr: StochasticRadiosityBasisState | null = null;
}

import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import type { GalerkinElement } from "./GalerkinElement";
import type { GalerkinLinkTable } from "./GalerkinLinkTable";
import type { GalerkinState } from "./GalerkinState";

/**
A link between two Galerkin elements: the handle of one row of the
GalerkinLinkTable of the solve, where its data lives (see that class). The
handles belong to the table: links are created with `create`,
`interactionDuplicate`, `uncountedDuplicate` or `createWork` and given
back with `interactionDestroy`, `release` or `releaseWork`, never constructed
by the solver code.
*/
export class Interaction {
  private static totalInteractions = 0;
  private static ccInteractions = 0;
  private static csInteractions = 0;
  private static scInteractions = 0;
  private static ssInteractions = 0;

  private table: GalerkinLinkTable | null = null;
  private row = -1;
  // TypeScript: the view of the coefficients of the row, made once (the C++
  // getK returns a pointer into the column, which costs nothing)
  private coefficients: Float64Array | null = null;

  /** A handle without row; the table attaches its handles to their rows */
  public constructor() {
  }

  public attach(inTable: GalerkinLinkTable, inRow: number): void {
    this.table = inTable;
    this.row = inRow;
    this.coefficients = null;
  }

  public getTable(): GalerkinLinkTable {
    return this.table!;
  }

  public getRow(): number {
    return this.row;
  }

  /** The receiver element, null for a cleared row (typed as the former field) */
  public getReceiverElement(): GalerkinElement {
    const number = this.table!.getReceiver(this.row);
    return (number < 0 ? null : this.table!.getElements().getElement(number)) as GalerkinElement;
  }

  public setReceiverElement(element: GalerkinElement | null): void {
    this.table!.setReceiver(this.row, element === null ? -1 : element.getNumber());
  }

  /** The source element, null for a cleared row (typed as the former field) */
  public getSourceElement(): GalerkinElement {
    const number = this.table!.getSource(this.row);
    return (number < 0 ? null : this.table!.getElements().getElement(number)) as GalerkinElement;
  }

  public setSourceElement(element: GalerkinElement | null): void {
    this.table!.setSource(this.row, element === null ? -1 : element.getNumber());
  }

  /**
  Coupling coefficients, stored top to bottom, left to right: the
  coefficients of the row (getCoefficientsPerLink of the table)
  */
  public getK(): Float64Array {
    if (this.coefficients === null) {
      this.coefficients = this.table!.getCoefficients(this.row);
    }
    return this.coefficients;
  }

  /** Used for approximation error estimation over the link (always a single coefficient) */
  public getDeltaK(): number {
    return this.table!.getDeltaK(this.row);
  }

  public setDeltaK(value: number): void {
    this.table!.setDeltaK(this.row, value);
  }

  public getNumberOfBasisFunctionsOnReceiver(): number {
    return this.table!.getReceiverBasisSize(this.row);
  }

  public setNumberOfBasisFunctionsOnReceiver(value: number): void {
    this.table!.setReceiverBasisSize(this.row, value);
  }

  public getNumberOfBasisFunctionsOnSource(): number {
    return this.table!.getSourceBasisSize(this.row);
  }

  public setNumberOfBasisFunctionsOnSource(value: number): void {
    this.table!.setSourceBasisSize(this.row, value);
  }

  public getNumberOfReceiverCubaturePositions(): number {
    return this.table!.getReceiverCubatureSize(this.row);
  }

  public setNumberOfReceiverCubaturePositions(value: number): void {
    this.table!.setReceiverCubatureSize(this.row, value);
  }

  /** 255 for full visibility, 0 for full occlusion */
  public getVisibility(): number {
    return this.table!.getVisibility(this.row);
  }

  public setVisibility(value: number): void {
    this.table!.setVisibility(this.row, value);
  }

  public static getNumberOfInteractions(): number {
    return Interaction.totalInteractions;
  }

  public static getNumberOfClusterToClusterInteractions(): number {
    return Interaction.ccInteractions;
  }

  public static getNumberOfClusterToSurfaceInteractions(): number {
    return Interaction.csInteractions;
  }

  public static getNumberOfSurfaceToClusterInteractions(): number {
    return Interaction.scInteractions;
  }

  public static getNumberOfSurfaceToSurfaceInteractions(): number {
    return Interaction.ssInteractions;
  }

  /** A new counted link in the link table of the state */
  public static create(
    galerkinState: GalerkinState,
    inReceiverElement: GalerkinElement,
    inSourceElement: GalerkinElement,
    inK: ArrayLike<number>,
    inDeltaK: number,
    inNumberOfBasisFunctionsOnReceiver: number,
    inNumberOfBasisFunctionsOnSource: number,
    inNumberOfReceiverCubaturePositions: number,
    inVisibility: number,
  ): Interaction {
    const links = galerkinState.getLinks();
    const size = inNumberOfBasisFunctionsOnReceiver * inNumberOfBasisFunctionsOnSource;
    if (size > links.getCoefficientsPerLink()) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "Interaction::create", "More coupling coefficients than the link table holds");
    }
    if (inNumberOfReceiverCubaturePositions > 1) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
    }
    const newInteraction = links.allocate();
    newInteraction.setReceiverElement(inReceiverElement);
    newInteraction.setSourceElement(inSourceElement);
    newInteraction.setNumberOfBasisFunctionsOnReceiver(inNumberOfBasisFunctionsOnReceiver);
    newInteraction.setNumberOfBasisFunctionsOnSource(inNumberOfBasisFunctionsOnSource);
    newInteraction.setNumberOfReceiverCubaturePositions(inNumberOfReceiverCubaturePositions);
    newInteraction.setVisibility(inVisibility);
    const K = newInteraction.getK();
    for (let i = 0; i < size; i++) {
      K[i] = inK[i]!;
    }
    newInteraction.setDeltaK(inDeltaK);
    Interaction.countCreated(newInteraction);
    return newInteraction;
  }

  /**
  A cleared row of the link table of the state, not counted, for a link
  under construction; give it back with releaseWork
  */
  public static createWork(galerkinState: GalerkinState): Interaction {
    return galerkinState.getLinks().allocate();
  }

  public static releaseWork(interaction: Interaction): void {
    interaction.table!.release(interaction);
  }

  /** Gives back the row of a link without uncounting it (destruction of the hierarchy) */
  public static release(interaction: Interaction): void {
    interaction.table!.release(interaction);
  }

  /** Adds the interaction to the interaction counters */
  public static countCreated(interaction: Interaction): void {
    Interaction.totalInteractions++;
    if (interaction.getReceiverElement().isCluster()) {
      if (interaction.getSourceElement().isCluster()) {
        Interaction.ccInteractions++;
      }
      else {
        Interaction.scInteractions++;
      }
    }
    else {
      if (interaction.getSourceElement().isCluster()) {
        Interaction.csInteractions++;
      }
      else {
        Interaction.ssInteractions++;
      }
    }
  }

  /**
  A new row of the table of the interaction with the same data
  */
  private static allocateLike(interaction: Interaction): Interaction {
    if (interaction.getNumberOfReceiverCubaturePositions() > 1) {
      VsdkLogger.reportMessage(null, VsdkLogger.FATAL_ERROR, "interactionCreate", "Not yet implemented for higher order approximations");
    }
    const links = interaction.table!;
    const newInteraction = links.allocate();
    links.setReceiver(newInteraction.row, links.getReceiver(interaction.row));
    links.setSource(newInteraction.row, links.getSource(interaction.row));
    newInteraction.setNumberOfBasisFunctionsOnReceiver(interaction.getNumberOfBasisFunctionsOnReceiver());
    newInteraction.setNumberOfBasisFunctionsOnSource(interaction.getNumberOfBasisFunctionsOnSource());
    newInteraction.setNumberOfReceiverCubaturePositions(interaction.getNumberOfReceiverCubaturePositions());
    newInteraction.setVisibility(interaction.getVisibility());
    const size = interaction.getNumberOfBasisFunctionsOnReceiver() * interaction.getNumberOfBasisFunctionsOnSource();
    const K = interaction.getK();
    const newK = newInteraction.getK();
    for (let i = 0; i < size; i++) {
      newK[i] = K[i]!;
    }
    newInteraction.setDeltaK(interaction.getDeltaK());
    return newInteraction;
  }

  /**
  Same as interactionDuplicate, but the copy is not counted: for threads that
  create interactions which a single thread counts later (countCreated)
  */
  public static uncountedDuplicate(interaction: Interaction): Interaction {
    return Interaction.allocateLike(interaction);
  }

  public static interactionDuplicate(interaction: Interaction): Interaction {
    const newInteraction = Interaction.allocateLike(interaction);
    Interaction.countCreated(newInteraction);
    return newInteraction;
  }

  /** Uncounts the link and gives back its row */
  public static interactionDestroy(interaction: Interaction): void {
    Interaction.totalInteractions--;
    if (interaction.getReceiverElement().isCluster()) {
      if (interaction.getSourceElement().isCluster()) {
        Interaction.ccInteractions--;
      }
      else {
        Interaction.scInteractions--;
      }
    }
    else {
      if (interaction.getSourceElement().isCluster()) {
        Interaction.csInteractions--;
      }
      else {
        Interaction.ssInteractions--;
      }
    }
    interaction.table!.release(interaction);
  }
}

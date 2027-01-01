/**
4D vector sampling
*/

import { String as JavaString } from "@vitral/base/java/lang/String";
import { Logger as VsdkLogger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Faure } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Faure";
import { FaureVariant } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/FaureVariant";
import { Halton } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Halton";
import { Niederreiter31 } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Niederreiter31";
import { ScrambledHalton } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/ScrambledHalton";
import { Sobol } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/Sobol";
import { SobolDirectionNumbers } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/lowDiscrepancySequences/SobolDirectionNumbers";
import { Rand48 } from "@vitral/base/vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48";
import { Sampler4DSequence } from "./Sampler4DSequence";

/**
4D samples from the sequence chosen for stochastic relaxation and random walk
radiosity. Immutable: the stochastic relaxation state holds one, and replaces
it when the sequence changes

TypeScript adaptation: the Niederreiter point and the one-element folding
cells that C++ keeps on the stack are scratch arrays here, so sampling
allocates nothing; they hold no state between calls.
*/
export class Sample4d {
  private static readonly DIMENSION = 4;
  private static readonly RANDOM_NAME = "drand48";
  private static readonly HALTON_NAME = "Halton";
  private static readonly SCRAMBLED_HALTON_NAME = "ScramHalton";
  private static readonly SOBOL_NAME = "sobol";
  private static readonly ORIGINAL_FAURE_NAME = "faure";
  private static readonly GENERALIZED_FAURE_NAME = "GFaure";
  private static readonly NIEDERREITER_NAME = "Nied";
  private static readonly UNKNOWN_NAME = "Unknown";

  private readonly sequence: Sampler4DSequence;
  private readonly halton: Halton;
  private readonly scrambledHalton: ScrambledHalton;
  private readonly sobol: Sobol;
  private readonly faure: Faure;
  private readonly niederreiter: Niederreiter31;

  // Scratch: the C++ stack point of sample4D and cells of foldSample
  private readonly zeta: Niederreiter31.Point = [0, 0, 0, 0];
  private readonly zeta1: Niederreiter31.Index[] = [0];
  private readonly zeta2: Niederreiter31.Index[] = [0];

  public constructor(sequence: Sampler4DSequence) {
    this.sequence = sequence;
    this.halton = new Halton(Sample4d.DIMENSION);
    this.scrambledHalton = new ScrambledHalton(Sample4d.DIMENSION);
    this.sobol = new Sobol(Sample4d.DIMENSION, SobolDirectionNumbers.RENDERPARK);
    this.faure = new Faure(
      Sample4d.DIMENSION,
      sequence === Sampler4DSequence.GENERALIZED_FAURE ? FaureVariant.GENERALIZED : FaureVariant.ORIGINAL,
    );
    this.niederreiter = new Niederreiter31();
  }

  public getSequence(): Sampler4DSequence {
    return this.sequence;
  }

  private sequenceName(): string {
    switch (this.sequence) {
      case Sampler4DSequence.RANDOM:
        return Sample4d.RANDOM_NAME;
      case Sampler4DSequence.HALTON:
        return Sample4d.HALTON_NAME;
      case Sampler4DSequence.SCRAMBLED_HALTON:
        return Sample4d.SCRAMBLED_HALTON_NAME;
      case Sampler4DSequence.SOBOL:
        return Sample4d.SOBOL_NAME;
      case Sampler4DSequence.ORIGINAL_FAURE:
        return Sample4d.ORIGINAL_FAURE_NAME;
      case Sampler4DSequence.GENERALIZED_FAURE:
        return Sample4d.GENERALIZED_FAURE_NAME;
      case Sampler4DSequence.NIEDERREITER:
        return Sample4d.NIEDERREITER_NAME;
      default:
        return Sample4d.UNKNOWN_NAME;
    }
  }

  /**
  Writes the 4D sample with the given index of the sequence to xi. When the
  sequence is 'random', the index is not used. The index is the C++
  `unsigned`, a number in [0, 2^32); `| 0` is its `static_cast<int>`
  */
  public sample4D(index: number, xi: number[]): void {
    const zeta = this.zeta;

    switch (this.sequence) {
      case Sampler4DSequence.RANDOM:
        xi[0] = Rand48.drand48();
        xi[1] = Rand48.drand48();
        xi[2] = Rand48.drand48();
        xi[3] = Rand48.drand48();
        break;
      case Sampler4DSequence.HALTON:
        this.halton.getPoint(index, xi);
        break;
      case Sampler4DSequence.SCRAMBLED_HALTON:
        this.scrambledHalton.getPoint(index, xi);
        break;
      case Sampler4DSequence.SOBOL:
        this.sobol.getPoint(index | 0, xi);
        break;
      case Sampler4DSequence.ORIGINAL_FAURE:
      case Sampler4DSequence.GENERALIZED_FAURE:
        this.faure.getPoint(index | 0, xi);
        break;
      case Sampler4DSequence.NIEDERREITER:
        this.niederreiter.getPoint(index, zeta);
        xi[0] = this.niederreiter.toUnitInterval(zeta[0]);
        xi[1] = this.niederreiter.toUnitInterval(zeta[1]);
        xi[2] = this.niederreiter.toUnitInterval(zeta[2]);
        xi[3] = this.niederreiter.toUnitInterval(zeta[3]);
        break;
      default:
        VsdkLogger.reportMessage(this, VsdkLogger.FATAL_ERROR, "Sample4d::sample4D", JavaString.format("QMC Sequence %s not yet implemented", this.sequenceName()).toString());
        break;
    }
  }

  /**
  Folds a sample in [0, 1)^2 to the standard triangle with the 31-bit
  Niederreiter folding, which keeps the dyadic stratification of the 31-bit
  sequences sample4D uses. For the 63-bit points of
  Niederreiter63::getNextPointInRange use Niederreiter63::foldSample instead.
  xi1 and xi2 are the C++ `double *` out-parameters (element 0)
  */
  public foldSample(xi1: number[], xi2: number[]): void {
    const zeta1 = this.zeta1;
    const zeta2 = this.zeta2;
    zeta1[0] = this.niederreiter.fromUnitInterval(xi1[0]!);
    zeta2[0] = this.niederreiter.fromUnitInterval(xi2[0]!);
    this.niederreiter.foldSample(zeta1, zeta2);
    xi1[0] = this.niederreiter.toUnitInterval(zeta1[0]!);
    xi2[0] = this.niederreiter.toUnitInterval(zeta2[0]!);
  }
}

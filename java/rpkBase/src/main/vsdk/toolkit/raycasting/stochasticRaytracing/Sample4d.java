/**
4D vector sampling
*/

package vsdk.toolkit.raycasting.stochasticRaytracing;

import vsdk.toolkit.mathCore.numericalAnalysis.pseudoRandomNumberGeneration.Rand48;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences.Faure;
import vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences.FaureVariant;
import vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences.Halton;
import vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences.Niederreiter31;
import vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences.ScrambledHalton;
import vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences.Sobol;
import vsdk.toolkit.mathCore.numericalAnalysis.lowDiscrepancySequences.SobolDirectionNumbers;

/**
4D samples from the sequence chosen for stochastic relaxation and random walk
radiosity. Immutable: the stochastic relaxation state holds one, and replaces
it when the sequence changes

Java adaptation: the cpp Niederreiter31::Point that sample4D keeps on the
stack is a scratch array given by the caller (zeta, at least DIMENSION ints),
so the per-sample calls allocate nothing; the cpp unsigned index is an int read
as unsigned, as in the VITRAL sequences.
*/
public final class Sample4d {
    private static final int DIMENSION = 4;
    private static final String RANDOM_NAME = "drand48";
    private static final String HALTON_NAME = "Halton";
    private static final String SCRAMBLED_HALTON_NAME = "ScramHalton";
    private static final String SOBOL_NAME = "sobol";
    private static final String ORIGINAL_FAURE_NAME = "faure";
    private static final String GENERALIZED_FAURE_NAME = "GFaure";
    private static final String NIEDERREITER_NAME = "Nied";
    private static final String UNKNOWN_NAME = "Unknown";

    private final Sampler4DSequence sequence;
    private final Halton halton;
    private final ScrambledHalton scrambledHalton;
    private final Sobol sobol;
    private final Faure faure;
    private final Niederreiter31 niederreiter;

    public Sample4d(Sampler4DSequence sequence) {
        this.sequence = sequence;
        halton = new Halton(DIMENSION);
        scrambledHalton = new ScrambledHalton(DIMENSION);
        sobol = new Sobol(DIMENSION, SobolDirectionNumbers.RENDERPARK);
        faure = new Faure(DIMENSION, sequence == Sampler4DSequence.GENERALIZED_FAURE ? FaureVariant.GENERALIZED : FaureVariant.ORIGINAL);
        niederreiter = new Niederreiter31();
    }

    public Sampler4DSequence getSequence() {
        return sequence;
    }

    private String sequenceName() {
        switch ( sequence ) {
            case RANDOM:
                return RANDOM_NAME;
            case HALTON:
                return HALTON_NAME;
            case SCRAMBLED_HALTON:
                return SCRAMBLED_HALTON_NAME;
            case SOBOL:
                return SOBOL_NAME;
            case ORIGINAL_FAURE:
                return ORIGINAL_FAURE_NAME;
            case GENERALIZED_FAURE:
                return GENERALIZED_FAURE_NAME;
            case NIEDERREITER:
                return NIEDERREITER_NAME;
            default:
                return UNKNOWN_NAME;
        }
    }

    /**
    Writes the 4D sample with the given index of the sequence to xi. When the
    sequence is 'random', the index is not used. zeta is the caller's scratch
    for the Niederreiter components (at least DIMENSION ints)
    */
    public void sample4D(int index, double[] xi, int[] zeta) {
        switch ( sequence ) {
            case RANDOM:
                xi[0] = Rand48.drand48();
                xi[1] = Rand48.drand48();
                xi[2] = Rand48.drand48();
                xi[3] = Rand48.drand48();
                break;
            case HALTON:
                halton.getPoint(index, xi);
                break;
            case SCRAMBLED_HALTON:
                scrambledHalton.getPoint(index, xi);
                break;
            case SOBOL:
                sobol.getPoint(index, xi);
                break;
            case ORIGINAL_FAURE:
            case GENERALIZED_FAURE:
                faure.getPoint(index, xi);
                break;
            case NIEDERREITER:
                niederreiter.getPoint(index, zeta);
                xi[0] = niederreiter.toUnitInterval(zeta[0]);
                xi[1] = niederreiter.toUnitInterval(zeta[1]);
                xi[2] = niederreiter.toUnitInterval(zeta[2]);
                xi[3] = niederreiter.toUnitInterval(zeta[3]);
                break;
            default:
                Logger.reportMessage("Sample4d", Logger.FATAL_ERROR, "Sample4d::sample4D", String.format("QMC Sequence %s not yet implemented", sequenceName()));
        }
    }

    /**
    Folds a sample in [0, 1)^2 to the standard triangle with the 31-bit
    Niederreiter folding, which keeps the dyadic stratification of the 31-bit
    sequences sample4D uses. For the 63-bit points of
    Niederreiter63.getNextPointInRange use Niederreiter63.foldSample instead.
    xi1 and xi2 are one-element in/out holders
    */
    public void foldSample(double[] xi1, double[] xi2) {
        final int[] zeta1 = {niederreiter.fromUnitInterval(xi1[0])};
        final int[] zeta2 = {niederreiter.fromUnitInterval(xi2[0])};
        niederreiter.foldSample(zeta1, zeta2);
        xi1[0] = niederreiter.toUnitInterval(zeta1[0]);
        xi2[0] = niederreiter.toUnitInterval(zeta2[0]);
    }
}

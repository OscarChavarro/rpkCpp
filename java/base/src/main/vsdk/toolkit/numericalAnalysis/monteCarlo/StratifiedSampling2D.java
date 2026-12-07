//= References:                                                             =
//= [COOK1986] Cook, Robert L. "Stochastic sampling in computer graphics".  =
//=     ACM Transactions on Graphics 5(1), 1986, pp. 51-72.                  =
//= [COCH1977] Cochran, William G. Sampling Techniques, 3rd edition. John    =
//=     Wiley & Sons, 1977, chapter 5 (stratified random sampling).          =

package vsdk.toolkit.numericalAnalysis.monteCarlo;

import vsdk.toolkit.numericalAnalysis.pseudoRandomNumberGeneration.Rand48;
import vsdk.toolkit.numericalAnalysis.pseudoRandomNumberGeneration.SplitMix64Sequence;

/**
Stratified (jittered) sampling of the unit square [COCH1977], [COOK1986]: N
samples, one uniformly distributed in each cell of a grid of nx columns and
ny rows with nx ny = N: nx is the largest divisor of N not above the
ceiling of the square root of N (N = 16 gives 4 x 4, N = 12 gives 4 x 3,
N = 8 gives 2 x 4, and a prime N one column of N rows).

Each call to sample gives the next cell, column by column inside a row and
row by row, with a uniform point inside it. Once the N cells are used, and
always when N <= 0, the samples are uniform over the whole square.

The uniform numbers come from the shared Rand48 state (drand48), or from a
SplitMix64Sequence when one is given (two numbers per sample, x first).
Monte Carlo integrators use it to sample pixels, lights and directions.

An instance is used once: its cursor walks the cells.

Port note: the cpp output pointers x1 and x2 are arrays whose element 0 is
written; the cpp default null sequence is an overload.
*/
public class StratifiedSampling2D
{
    private int xMaxStratum;
    private int yMaxStratum;
    private int xStratum;
    private int yStratum;

    public StratifiedSampling2D(int nrSamples)
    {
        final int[] divs1 = new int[1];
        final int[] divs2 = new int[1];
        getNumberOfDivisions(nrSamples, divs1, divs2);
        xMaxStratum = divs1[0];
        yMaxStratum = divs2[0];
        xStratum = 0;
        yStratum = 0;
    }

    private static double sampleUnitInterval(SplitMix64Sequence sequence)
    {
        if ( sequence == null ) {
            return Rand48.drand48();
        }
        return sequence.nextUnitInterval();
    }

    /**
    Writes the next sample to x1[0] (horizontal) and x2[0] (vertical), drawing
    from Rand48.drand48
    */
    public void sample(double[] x1, double[] x2)
    {
        sample(x1, x2, null);
    }

    /**
    Writes the next sample to x1[0] (horizontal) and x2[0] (vertical), drawing
    from sequence, or from Rand48.drand48 when sequence is null
    */
    public void sample(double[] x1, double[] x2, SplitMix64Sequence sequence)
    {
        if ( yStratum < yMaxStratum ) {
            x1[0] = ((xStratum + sampleUnitInterval(sequence)) / (double)xMaxStratum);
            x2[0] = ((yStratum + sampleUnitInterval(sequence)) / (double)yMaxStratum);

            if ( (++xStratum) == xMaxStratum ) {
                xStratum = 0;
                yStratum++;
            }
        }
        else {
            // All strata sampled: uniform sampling over the whole square
            x1[0] = sampleUnitInterval(sequence);
            x2[0] = sampleUnitInterval(sequence);
        }
    }

    /**
    The grid of the samples: divs1 * divs2 = samples, with divs1 the largest
    divisor of samples not above the ceiling of its square root
    */
    private static void getNumberOfDivisions(int samples, int[] divs1, int[] divs2)
    {
        if ( samples <= 0 ) {
            divs1[0] = 0;
            divs2[0] = 0;
            return;
        }

        divs1[0] = (int)Math.ceil(Math.sqrt((double)samples));
        divs2[0] = samples / divs1[0];
        while ( divs1[0] * divs2[0] != samples && divs1[0] > 1 ) {
            divs1[0]--;
            divs2[0] = samples / divs1[0];
        }
    }
}

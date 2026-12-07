//= References:                                                             =
//= [IEEE2018] IEEE and The Open Group. "drand48, erand48, jrand48,          =
//=     lcong48, lrand48, mrand48, nrand48, seed48, srand48". The Open       =
//=     Group Base Specifications Issue 7 (IEEE Std 1003.1-2017), 2018.      =
//= [KNUT1997] Knuth, Donald E. The Art of Computer Programming, Volume 2:  =
//=     Seminumerical Algorithms, 3rd edition. Addison-Wesley, 1997,         =
//=     section 3.2.1 (the linear congruential method).                      =

package vsdk.toolkit.numericalAnalysis.pseudoRandomNumberGeneration;

/**
The POSIX rand48 family [IEEE2018]: the 48-bit linear congruential generator
[KNUT1997] x(n+1) = (a x(n) + c) mod 2^48, with a = 0x5DEECE66D and c = 0xB.
Its state is three 16-bit words, word 0 the least significant.
- drand48 and erand48 give x(n+1) / 2^48, in [0, 1);
- lrand48 gives the 31 most significant bits of x(n+1), in [0, 2^31);
- srand48(s) sets the state to the 32 low bits of s followed by 0x330E;
- seed48 sets the state from three words and gives back the previous one.

drand48, lrand48, srand48 and seed48 share one process-wide state, as the C
library functions do; erand48 advances a state the caller owns. The results
are bit identical to those of the GNU C library, which also leaves the shared
state at zero until srand48 or seed48 is called (POSIX leaves that start
unspecified), so a program that never seeds draws the same numbers as with
glibc. As in the C library, the shared state is not protected against
concurrent use: a thread of its own uses erand48 on its own state.

RenderPark's stochastic methods draw from it, and their reference images
depend on that exact sequence.

Port notes:
- The 16-bit words are Java shorts, read as unsigned (& 0xFFFF).
- The methods on the shared state are synchronized, so concurrent calls
  cannot tear the three words (their order stays unspecified, as in C).
- seed48 gives back a new array instead of a buffer of the class.
*/
public final class Rand48
{
    private static final long MULTIPLIER = 0x5DEECE66DL;
    private static final long ADDEND = 0xBL;
    private static final long MASK_48 = (1L << 48) - 1L;
    private static final double TWO_TO_48 = 281474976710656.0;

    // Shared state, zero until seeded (as in glibc)
    private static final short[] state = {0, 0, 0};

    private Rand48()
    {
    }

    /** One step of the generator on xsubi; gives the new 48-bit value */
    private static long iterate(short[] xsubi)
    {
        long x = (((long)xsubi[2] & 0xFFFFL) << 32)
            | (((long)xsubi[1] & 0xFFFFL) << 16)
            | ((long)xsubi[0] & 0xFFFFL);
        x = (MULTIPLIER * x + ADDEND) & MASK_48;
        xsubi[0] = (short)(x & 0xFFFFL);
        xsubi[1] = (short)((x >>> 16) & 0xFFFFL);
        xsubi[2] = (short)((x >>> 32) & 0xFFFFL);
        return x;
    }

    /**
    Next value of the shared state, in [0, 1).

    glibc builds the double from the 48 state bits directly; x < 2^48 is an
    exact double and the division by 2^48 is exact, so both give the same bits
    */
    public static synchronized double drand48()
    {
        return (double)iterate(state) / TWO_TO_48;
    }

    /** Next value of the caller's state xsubi (advanced in place), in [0, 1) */
    public static double erand48(short[] xsubi)
    {
        return (double)iterate(xsubi) / TWO_TO_48;
    }

    /** Next value of the shared state, as a long in [0, 2^31) */
    public static synchronized long lrand48()
    {
        return iterate(state) >>> 17;
    }

    /** Shared state: the 32 low bits of seedValue, then 0x330E */
    public static synchronized void srand48(long seedValue)
    {
        final long low32 = seedValue & 0xFFFFFFFFL;
        state[0] = (short)0x330E;
        state[1] = (short)(low32 & 0xFFFFL);
        state[2] = (short)((low32 >>> 16) & 0xFFFFL);
    }

    /**
    Sets the shared state to seed16v and gives back the previous state
    */
    public static synchronized short[] seed48(short[] seed16v)
    {
        final short[] previousState = {state[0], state[1], state[2]};
        for ( int i = 0; i < 3; i++ ) {
            state[i] = seed16v[i];
        }
        return previousState;
    }
}

//= References:                                                             =
//= [STEE2014] Steele, Guy L., Lea, Doug and Flood, Christine H. "Fast       =
//=     splittable pseudorandom number generators". ACM SIGPLAN Notices      =
//=     49(10) (OOPSLA 2014), 2014, pp. 453-472.                             =
//= [STAF2011] Stafford, David. "Better bit mixing: improving on            =
//=     MurmurHash3's 64-bit finalizer". Web article, 2011 (variant Mix13).  =

package vsdk.toolkit.numericalAnalysis.pseudoRandomNumberGeneration;

/**
Counter-based pseudo-random sequence: value k is the output function of
SplitMix64 [STEE2014], Stafford's 64-bit mixer Mix13 [STAF2011], applied to
the 64-bit index i + k, with its 53 most significant bits divided by 2^53, so
it lies in [0, 1). Unlike the SplitMix64 generator, the index grows by one,
not by the golden gamma: the mixer alone spreads consecutive indices.

startSequence(s) sets the index to s * 2^32, so each of the 2^32 sequences has
2^32 values of its own. A computation that gives every work item (a pixel,
for example) its own sequence gets the same numbers whatever the order or the
thread in which the items run.

Port note: the cpp `unsigned long long` index is a long, with unsigned shifts;
the cpp `unsigned` sequence is an int read as unsigned.
*/
public final class SplitMix64Sequence
{
    private long index;

    /** Sequence 0 */
    public SplitMix64Sequence()
    {
        index = 0L;
    }

    /** Index sequence * 2^32: the first value of sequence (an unsigned 32-bit value) */
    public void startSequence(int sequence)
    {
        index = ((long)sequence & 0xFFFFFFFFL) << 32;
    }

    /**
    Value of the current index, in [0, 1); then the index grows by one.

    (bits >>> 11) is below 2^53, an exact double, and the division by 2^53 is exact
    */
    public double nextUnitInterval()
    {
        long bits = index++;
        bits = (bits ^ (bits >>> 30)) * 0xBF58476D1CE4E5B9L;
        bits = (bits ^ (bits >>> 27)) * 0x94D049BB133111EBL;
        bits ^= bits >>> 31;
        return (double)(bits >>> 11) / 9007199254740992.0;
    }
}

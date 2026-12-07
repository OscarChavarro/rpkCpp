//= References:                                                             =
//= [STEE2014] Steele, Guy L., Lea, Doug and Flood, Christine H. "Fast       =
//=     splittable pseudorandom number generators". ACM SIGPLAN Notices      =
//=     49(10) (OOPSLA 2014), 2014, pp. 453-472.                             =
//= [STAF2011] Stafford, David. "Better bit mixing: improving on            =
//=     MurmurHash3's 64-bit finalizer". Web article, 2011 (variant Mix13).  =

#ifndef __SPLIT_MIX_64_SEQUENCE__
#define __SPLIT_MIX_64_SEQUENCE__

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
*/
class SplitMix64Sequence {
  private:
    unsigned long long index;

  public:
    /** Sequence 0 */
    SplitMix64Sequence();

    /** Index sequence * 2^32: the first value of sequence (an unsigned 32-bit value) */
    void startSequence(unsigned sequence);

    /** Value of the current index, in [0, 1); then the index grows by one */
    double nextUnitInterval();
};

#endif

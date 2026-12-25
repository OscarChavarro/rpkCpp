//= References:                                                             =
//= [STEE2014] Steele, Guy L., Lea, Doug and Flood, Christine H. "Fast       =
//=     splittable pseudorandom number generators". ACM SIGPLAN Notices      =
//=     49(10) (OOPSLA 2014), 2014, pp. 453-472.                             =
//= [STAF2011] Stafford, David. "Better bit mixing: improving on            =
//=     MurmurHash3's 64-bit finalizer". Web article, 2011 (variant Mix13).  =

#ifndef __SPLIT_MIX_64_SEQUENCE__
#define __SPLIT_MIX_64_SEQUENCE__

#include "vsdk/toolkit/common/VSDK.h"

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

C++ port notes:
- Turbo C++ 3.0 has no 64 bit integer, so the index is kept in two 32 bit
  words (`unsigned long`, reduced modulo 2^32 where `long` is wider), and the
  64 bit products of the mixer are done on 16 bit pieces.
- The sequence is an `unsigned long` (the `unsigned` of the cpp port, as
  `int` has 16 bits on Turbo C++ 3.0), taken modulo 2^32.
*/
class SplitMix64Sequence {
  private:
    unsigned long high;
    unsigned long low;

    /**
    (high:low) times (constantHigh:constantLow), modulo 2^64, in place
    */
    /// BORROW: `highRef`, `lowRef`: valid during the call; never deleted here.
    static void multiply(unsigned long *highRef, unsigned long *lowRef,
        unsigned long constantHigh, unsigned long constantLow);

  public:
    /** Sequence 0 */
    SplitMix64Sequence();

    /** Index sequence * 2^32: the first value of sequence (an unsigned 32-bit value) */
    void startSequence(unsigned long sequence);

    /** Value of the current index, in [0, 1); then the index grows by one */
    double nextUnitInterval();
};

#endif

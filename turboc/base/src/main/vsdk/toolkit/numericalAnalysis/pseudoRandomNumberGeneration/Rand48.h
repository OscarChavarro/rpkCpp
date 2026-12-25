//= References:                                                             =
//= [IEEE2018] IEEE and The Open Group. "drand48, erand48, jrand48,          =
//=     lcong48, lrand48, mrand48, nrand48, seed48, srand48". The Open       =
//=     Group Base Specifications Issue 7 (IEEE Std 1003.1-2017), 2018.      =
//= [KNUT1997] Knuth, Donald E. The Art of Computer Programming, Volume 2:  =
//=     Seminumerical Algorithms, 3rd edition. Addison-Wesley, 1997,         =
//=     section 3.2.1 (the linear congruential method).                      =

#ifndef __RAND48__
#define __RAND48__

#include "vsdk/toolkit/common/VSDK.h"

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

C++ port note: Turbo C++ 3.0 has no 64 bit integer, so the step multiplies
the three 16 bit words of the state by the three of the multiplier on
`unsigned long` (32 bit) columns, carrying between them, and keeps the low
16 bits of each column (hosts with a 64 bit `long` give the same words). The
double is built from the three words, exactly.
*/
class Rand48 {
  private:
    // The multiplier 0x5DEECE66D in 16 bit words, and the addend
    static const unsigned long MULTIPLIER_0;
    static const unsigned long MULTIPLIER_1;
    static const unsigned long MULTIPLIER_2;
    static const unsigned long ADDEND;
    static const double TWO_TO_16;
    static const double TWO_TO_48;

    // Shared state, zero until seeded (as in glibc)
    static unsigned short state[3];

    // Shared state before the last seed48, which seed48 gives back. It is a
    // static array because that is the contract of the C function; not
    // protected between threads: only the thread that seeds the generator may
    // use the result of seed48, and it copies it before the next call
    static unsigned short previousState[3];

    /** One step of the generator on xsubi */
    /// BORROW: `xsubiRef`: valid during the call; never deleted here.
    static void iterate(unsigned short xsubiRef[3]);

    /** The 48-bit value of xsubi divided by 2^48 */
    /// BORROW: `xsubiRef`: valid during the call; never deleted here.
    static double toUnitInterval(const unsigned short xsubiRef[3]);

    Rand48();

  public:
    /** Next value of the shared state, in [0, 1) */
    static double drand48();

    /** Next value of the caller's state xsubi (advanced in place), in [0, 1) */
    /// BORROW: `xsubiRef`: valid during the call; never deleted here.
    static double erand48(unsigned short xsubiRef[3]);

    /** Next value of the shared state, as a long in [0, 2^31) */
    static long lrand48();

    /** Shared state: the 32 low bits of seedValue, then 0x330E */
    static void srand48(long seedValue);

    /**
    Sets the shared state to seed16v and gives back the previous state, in a
    buffer of this class that the next seed48 overwrites first: as with the
    C library, copy it before passing it back to seed48
    */
    /// BORROW: `seed16vRef`: valid during the call; never deleted here.
    /// BORROW (return): static array; valid until the next call, not protected between threads;
    /// never deleted by the caller.
    static unsigned short *seed48(const unsigned short seed16vRef[3]);
};

#endif

//= References:                                                             =
//= [IEEE2018] IEEE and The Open Group. "drand48, erand48, jrand48,          =
//=     lcong48, lrand48, mrand48, nrand48, seed48, srand48". The Open       =
//=     Group Base Specifications Issue 7 (IEEE Std 1003.1-2017), 2018.      =
//= [KNUT1997] Knuth, Donald E. The Art of Computer Programming, Volume 2:  =
//=     Seminumerical Algorithms, 3rd edition. Addison-Wesley, 1997,         =
//=     section 3.2.1 (the linear congruential method).                      =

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
- The cpp `unsigned long long` step is done on the three 16-bit words with
  numbers: each column of the product is below 2^35, so it is exact, and the
  48-bit result is an exact number too.
- Each worker thread (or isolate) has its own shared state.
- seed48 gives back a new array instead of a buffer of the class.
*/
export class Rand48 {
    private static readonly MULTIPLIER_0 = 0xe66d;
    private static readonly MULTIPLIER_1 = 0xdeec;
    private static readonly MULTIPLIER_2 = 0x0005;
    private static readonly ADDEND = 0xb;
    private static readonly TWO_TO_16 = 65536.0;
    private static readonly TWO_TO_48 = 281474976710656.0;

    // Shared state, zero until seeded (as in glibc)
    private static readonly state: number[] = [0, 0, 0];

    private constructor() {}

    /** One step of the generator on xsubi; gives the new 48-bit value */
    private static iterate(xsubi: number[]): number {
        const x0 = xsubi[0]! & 0xffff;
        const x1 = xsubi[1]! & 0xffff;
        const x2 = xsubi[2]! & 0xffff;
        let column = Rand48.MULTIPLIER_0 * x0 + Rand48.ADDEND;
        const r0 = column % Rand48.TWO_TO_16;
        column = Rand48.MULTIPLIER_0 * x1 + Rand48.MULTIPLIER_1 * x0 + Math.floor(column / Rand48.TWO_TO_16);
        const r1 = column % Rand48.TWO_TO_16;
        column =
            Rand48.MULTIPLIER_0 * x2 +
            Rand48.MULTIPLIER_1 * x1 +
            Rand48.MULTIPLIER_2 * x0 +
            Math.floor(column / Rand48.TWO_TO_16);
        const r2 = column % Rand48.TWO_TO_16;
        xsubi[0] = r0;
        xsubi[1] = r1;
        xsubi[2] = r2;
        return (r2 * Rand48.TWO_TO_16 + r1) * Rand48.TWO_TO_16 + r0;
    }

    /**
    Next value of the shared state, in [0, 1).

    glibc builds the double from the 48 state bits directly; x < 2^48 is an
    exact double and the division by 2^48 is exact, so both give the same bits
    */
    public static drand48(): number {
        return Rand48.iterate(Rand48.state) / Rand48.TWO_TO_48;
    }

    /** Next value of the caller's state xsubi (advanced in place), in [0, 1) */
    public static erand48(xsubi: number[]): number {
        return Rand48.iterate(xsubi) / Rand48.TWO_TO_48;
    }

    /** Next value of the shared state, as an integer in [0, 2^31) */
    public static lrand48(): number {
        Rand48.iterate(Rand48.state);
        return Rand48.state[2]! * 32768 + (Rand48.state[1]! >>> 1);
    }

    /** Shared state: the 32 low bits of seedValue (an integer), then 0x330E */
    public static srand48(seedValue: number): void {
        const low32 = seedValue >>> 0;
        Rand48.state[0] = 0x330e;
        Rand48.state[1] = low32 & 0xffff;
        Rand48.state[2] = low32 >>> 16;
    }

    /** Sets the shared state to seed16v and gives back the previous state */
    public static seed48(seed16v: number[]): number[] {
        const previousState = [Rand48.state[0]!, Rand48.state[1]!, Rand48.state[2]!];
        for (let i = 0; i < 3; i++) {
            Rand48.state[i] = seed16v[i]! & 0xffff;
        }
        return previousState;
    }
}

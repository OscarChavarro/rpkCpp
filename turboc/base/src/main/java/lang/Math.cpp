#include <string.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"

const double Math::E = 2.7182818284590452354;
const double Math::PI = 3.14159265358979323846;

double
Math::nextAfter(double start, double direction)
{
    if ( start != start || direction != direction ) {
        return start + direction;
    }
    if ( start == direction ) {
        return direction;
    }
    unsigned char bytes[8];
    int i;
    if ( start == 0.0 ) {
        // Smallest subnormal, with the sign of the direction
        for ( i = 0; i < 8; i++ ) {
            bytes[i] = 0;
        }
        bytes[0] = 1;
        if ( direction < 0.0 ) {
            bytes[7] = 0x80;
        }
        double result;
        memcpy(&result, bytes, sizeof(result));
        return result;
    }
    memcpy(bytes, &start, sizeof(bytes));
    // The magnitude grows when moving away from zero
    if ( (start > 0.0) == (direction > start) ) {
        for ( i = 0; i < 8; i++ ) {
            bytes[i] = (unsigned char)(bytes[i] + 1);
            if ( bytes[i] != 0 ) {
                break;
            }
        }
    }
    else {
        for ( i = 0; i < 8; i++ ) {
            unsigned char previous = bytes[i];
            bytes[i] = (unsigned char)(bytes[i] - 1);
            if ( previous != 0 ) {
                break;
            }
        }
    }
    double next;
    memcpy(&next, bytes, sizeof(next));
    return next;
}

// Fixed point numbers of `Math::fma`: 16 bit digits, the first one is the
// least significant, whose unit is 2^FMA_LOWEST_EXPONENT. Their range goes
// from the last bit of the product of two subnormal numbers, with 53 bit
// significands, to the sum of the largest products.
enum {
    FMA_LOWEST_EXPONENT = -2256,
    FMA_DIGITS = 272
};

/**
Splits the magnitude of a finite number in its 53 bit significand, as four
digits of 16 bits, and the exponent of its unit.
*/
/// BORROW: `digitsRef`: valid during the call; never deleted here.
static void
fmaSplit(double value, unsigned long digitsRef[4], int &exponent)
{
    double significand = ldexp(frexp(Math::abs(value), &exponent), 53);
    exponent -= 53;
    int i;
    for ( i = 0; i < 4; i++ ) {
        // Exact: the quotient by a power of two and its floor
        const double high = ::floor(significand / 65536.0);
        digitsRef[i] = (unsigned long)(significand - high * 65536.0);
        significand = high;
    }
}

/**
Adds digit * 2^exponent to the fixed point number.
*/
/// BORROW: `numberRef`: valid during the call; never deleted here.
static void
fmaAccumulate(unsigned short *numberRef, unsigned long digit, int exponent)
{
    const int shift = exponent - FMA_LOWEST_EXPONENT;
    int i = shift / 16;
    unsigned long carry = (digit << (shift % 16)) & 0xffffUL;
    const unsigned long next = shift % 16 == 0 ? 0UL :
        digit >> (16 - shift % 16);
    carry += numberRef[i];
    numberRef[i] = (unsigned short)(carry & 0xffffUL);
    carry = (carry >> 16) + next;
    for ( i++; carry != 0; i++ ) {
        carry += numberRef[i];
        numberRef[i] = (unsigned short)(carry & 0xffffUL);
        carry >>= 16;
    }
}

/// BORROW: `numberRef`: valid during the call; never deleted here.
static int
fmaBit(const unsigned short *numberRef, int bit)
{
    return (numberRef[bit / 16] >> (bit % 16)) & 1;
}

/**
@return the binary64 number closest to the magnitude of the fixed point
number, that is not zero
*/
/// BORROW: `numberRef`: valid during the call; never deleted here.
static double
fmaRound(const unsigned short *numberRef)
{
    int top = 16 * FMA_DIGITS - 1;
    while ( !fmaBit(numberRef, top) ) {
        top--;
    }
    // Last bit of the result: the one of the subnormal numbers is fixed
    int last = top - 52;
    if ( last < -1074 - FMA_LOWEST_EXPONENT ) {
        last = -1074 - FMA_LOWEST_EXPONENT;
    }
    double significand = 0.0;
    int i;
    for ( i = top; i >= last; i-- ) {
        significand = 2.0 * significand + fmaBit(numberRef, i);
    }
    if ( fmaBit(numberRef, last - 1) ) {
        BOOLEAN roundUp = fmaBit(numberRef, last) != 0;
        for ( i = 0; !roundUp && i < last - 1; i++ ) {
            roundUp = fmaBit(numberRef, i) != 0;
        }
        if ( roundUp ) {
            significand += 1.0;
        }
    }
    if ( significand == 0.0 ) {
        return 0.0;
    }
    if ( top + FMA_LOWEST_EXPONENT >= 1024 ) {
        return Double::POSITIVE_INFINITY;
    }
    return ldexp(significand, last + FMA_LOWEST_EXPONENT);
}

double
Math::fma(double a, double b, double c)
{
    if ( !Double::isFinite(a) || !Double::isFinite(b) ) {
        return a * b + c;
    }
    if ( !Double::isFinite(c) ) {
        return c;
    }
    if ( a == 0.0 || b == 0.0 ) {
        return a * b + c;
    }

    // The positive and the negative terms
    unsigned short sums[2][FMA_DIGITS];
    unsigned long aDigits[4];
    unsigned long bDigits[4];
    int aExponent;
    int bExponent;
    int i;
    int j;
    for ( i = 0; i < FMA_DIGITS; i++ ) {
        sums[0][i] = 0;
        sums[1][i] = 0;
    }
    fmaSplit(a, aDigits, aExponent);
    fmaSplit(b, bDigits, bExponent);
    const int productSign = (a < 0.0) == (b < 0.0) ? 0 : 1;
    for ( i = 0; i < 4; i++ ) {
        for ( j = 0; j < 4; j++ ) {
            const unsigned long product = aDigits[i] * bDigits[j];
            const int exponent = aExponent + bExponent + 16 * (i + j);
            fmaAccumulate(sums[productSign], product & 0xffffUL, exponent);
            fmaAccumulate(sums[productSign], product >> 16, exponent + 16);
        }
    }
    if ( c != 0.0 ) {
        fmaSplit(c, aDigits, aExponent);
        for ( i = 0; i < 4; i++ ) {
            fmaAccumulate(sums[c < 0.0 ? 1 : 0], aDigits[i], aExponent + 16 * i);
        }
    }

    // The larger one minus the smaller one
    for ( i = FMA_DIGITS - 1; i >= 0 && sums[0][i] == sums[1][i]; i-- ) {
    }
    if ( i < 0 ) {
        return 0.0;
    }
    const int sign = sums[0][i] > sums[1][i] ? 0 : 1;
    unsigned long borrow = 0;
    for ( j = 0; j < FMA_DIGITS; j++ ) {
        const unsigned long minuend = sums[sign][j];
        const unsigned long subtrahend = sums[1 - sign][j] + borrow;
        sums[sign][j] = (unsigned short)((minuend - subtrahend) & 0xffffUL);
        borrow = minuend < subtrahend ? 1 : 0;
    }
    const double magnitude = fmaRound(sums[sign]);
    return sign == 0 ? magnitude : -magnitude;
}

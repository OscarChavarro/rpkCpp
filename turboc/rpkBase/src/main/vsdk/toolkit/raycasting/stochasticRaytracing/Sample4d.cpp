/**
4D vector sampling
*/

#include <stdlib.h>

#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/logging/LoggerFormat.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Sample4d.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"

const char *Sample4d::RANDOM_NAME = "drand48";
const char *Sample4d::HALTON_NAME = "Halton";
const char *Sample4d::SCRAMBLED_HALTON_NAME = "ScramHalton";
const char *Sample4d::SOBOL_NAME = "sobol";
const char *Sample4d::ORIGINAL_FAURE_NAME = "faure";
const char *Sample4d::GENERALIZED_FAURE_NAME = "GFaure";
const char *Sample4d::NIEDERREITER_NAME = "Nied";
const char *Sample4d::UNKNOWN_NAME = "Unknown";

Sample4d::Sample4d(Sampler4DSequence sequence):
    sequence(sequence),
    halton(DIMENSION),
    scrambledHalton(DIMENSION),
    sobol(DIMENSION, SobolDirectionNumbers::RENDERPARK),
    faure(DIMENSION, sequence == GENERALIZED_FAURE ? FaureVariant::GENERALIZED : FaureVariant::ORIGINAL),
    niederreiter()
{
}

Sampler4DSequence
Sample4d::getSequence() const {
    return sequence;
}

const char *
Sample4d::sequenceName() const {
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
sequence is 'random', the index is not used
*/
void
Sample4d::sample4D(unsigned long index, double xi[DIMENSION]) const {
    Niederreiter31::Point zeta;

    switch ( sequence ) {
        case RANDOM:
            xi[0] = Rand48::drand48();
            xi[1] = Rand48::drand48();
            xi[2] = Rand48::drand48();
            xi[3] = Rand48::drand48();
            break;
        case HALTON:
            halton.getPoint(index, xi);
            break;
        case SCRAMBLED_HALTON:
            scrambledHalton.getPoint(index, xi);
            break;
        case SOBOL:
            sobol.getPoint((long)(index), xi);
            break;
        case ORIGINAL_FAURE:
        case GENERALIZED_FAURE:
            faure.getPoint((long)(index), xi);
            break;
        case NIEDERREITER:
            niederreiter.getPoint(index, zeta);
            xi[0] = niederreiter.toUnitInterval(zeta[0]);
            xi[1] = niederreiter.toUnitInterval(zeta[1]);
            xi[2] = niederreiter.toUnitInterval(zeta[2]);
            xi[3] = niederreiter.toUnitInterval(zeta[3]);
            break;
        default:
            Logger::reportMessage("Sample4d", Logger::FATAL_ERROR, "Sample4d::sample4D", LoggerFormat::format("QMC Sequence %s not yet implemented", sequenceName()));
    }
}

/**
Folds a sample in [0, 1)^2 to the standard triangle with the 31-bit
Niederreiter folding, which keeps the dyadic stratification of the 31-bit
sequences sample4D uses. The 31-bit points of
Niederreiter31::getNextPointInRange are folded with Niederreiter31::foldSample
directly (this port has no Niederreiter63)
*/
void
Sample4d::foldSample(double *xi1, double *xi2) const {
    Niederreiter31::Index zeta1 = niederreiter.fromUnitInterval(*xi1);
    Niederreiter31::Index zeta2 = niederreiter.fromUnitInterval(*xi2);
    niederreiter.foldSample(&zeta1, &zeta2);
    *xi1 = niederreiter.toUnitInterval(zeta1);
    *xi2 = niederreiter.toUnitInterval(zeta2);
}

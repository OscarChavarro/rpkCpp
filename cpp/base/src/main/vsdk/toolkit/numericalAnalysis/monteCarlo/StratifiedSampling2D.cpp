/**
Stratified sampling of the unit square
*/

#include "java/lang/Math.h"
#include "vsdk/toolkit/numericalAnalysis/monteCarlo/StratifiedSampling2D.h"
#include "vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"

StratifiedSampling2D::StratifiedSampling2D(int nrSamples): xMaxStratum(), yMaxStratum() {
    getNumberOfDivisions(nrSamples, &xMaxStratum, &yMaxStratum);
    xStratum = 0;
    yStratum = 0;
}

double
StratifiedSampling2D::sampleUnitInterval(SplitMix64Sequence *sequence) {
    if ( sequence == nullptr ) {
        return Rand48::drand48();
    }
    return sequence->nextUnitInterval();
}

void
StratifiedSampling2D::sample(double *x1, double *x2, SplitMix64Sequence *sequence) {
    if ( yStratum < yMaxStratum ) {
        *x1 = ((xStratum + sampleUnitInterval(sequence)) / static_cast<double>(xMaxStratum));
        *x2 = ((yStratum + sampleUnitInterval(sequence)) / static_cast<double>(yMaxStratum));

        if ( (++xStratum) == xMaxStratum ) {
            xStratum = 0;
            yStratum++;
        }
    } else {
        // All strata sampled: uniform sampling over the whole square
        *x1 = sampleUnitInterval(sequence);
        *x2 = sampleUnitInterval(sequence);
    }
}

/**
The grid of the samples: divs1 * divs2 = samples, with divs1 the largest
divisor of samples not above the ceiling of its square root
*/
void
StratifiedSampling2D::getNumberOfDivisions(int samples, int *divs1, int *divs2) {
    if ( samples <= 0 ) {
        *divs1 = 0;
        *divs2 = 0;
        return;
    }

    *divs1 = static_cast<int>(java::Math::ceil(java::Math::sqrt(static_cast<double>(samples))));
    *divs2 = samples / (*divs1);
    while ( (*divs1) * (*divs2) != samples && (*divs1) > 1 ) {
        (*divs1)--;
        *divs2 = samples / (*divs1);
    }
}

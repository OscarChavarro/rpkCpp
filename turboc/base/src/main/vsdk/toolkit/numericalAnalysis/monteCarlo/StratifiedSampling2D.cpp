/**
Stratified sampling of the unit square
*/

#include "java/lang/Math.h"
#include "vsdk/toolkit/numericalAnalysis/monteCarlo/StratifiedSampling2D.h"
#include "vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"

StratifiedSampling2D::StratifiedSampling2D(int nrSamples): xMaxStratum(0), yMaxStratum(0) {
    getNumberOfDivisions(nrSamples, &xMaxStratum, &yMaxStratum);
    xStratum = 0;
    yStratum = 0;
}

double
StratifiedSampling2D::sampleUnitInterval(SplitMix64Sequence *sequenceRef) {
    if ( sequenceRef == NULL ) {
        return Rand48::drand48();
    }
    return sequenceRef->nextUnitInterval();
}

void
StratifiedSampling2D::sample(double *x1Ref, double *x2Ref, SplitMix64Sequence *sequenceRef) {
    if ( yStratum < yMaxStratum ) {
        *x1Ref = ((xStratum + sampleUnitInterval(sequenceRef)) / ((double)xMaxStratum));
        *x2Ref = ((yStratum + sampleUnitInterval(sequenceRef)) / ((double)yMaxStratum));

        if ( (++xStratum) == xMaxStratum ) {
            xStratum = 0;
            yStratum++;
        }
    } else {
        // All strata sampled: uniform sampling over the whole square
        *x1Ref = sampleUnitInterval(sequenceRef);
        *x2Ref = sampleUnitInterval(sequenceRef);
    }
}

/**
The grid of the samples: divs1 * divs2 = samples, with divs1 the largest
divisor of samples not above the ceiling of its square root
*/
void
StratifiedSampling2D::getNumberOfDivisions(int samples, int *divs1Ref, int *divs2Ref) {
    if ( samples <= 0 ) {
        *divs1Ref = 0;
        *divs2Ref = 0;
        return;
    }

    *divs1Ref = (int)Math::ceil(Math::sqrt((double)samples));
    *divs2Ref = samples / (*divs1Ref);
    while ( (*divs1Ref) * (*divs2Ref) != samples && (*divs1Ref) > 1 ) {
        (*divs1Ref)--;
        *divs2Ref = samples / (*divs1Ref);
    }
}

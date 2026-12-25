/**
BiPath method implementation
*/

#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/BiPath.h"
#include "vsdk/toolkit/render/sampling/MultipleImportanceSampling.h"

BiPath::BiPath():
    eyePath(),
    eyeEndNode(),
    eyeSize(),
    lightPath(),
    lightEndNode(),
    lightSize(),
    pdfLNE(),
    dirEL(),
    dirLE(),
    geomConnect()
{
    init();
}

void
BiPath::init() {
    // Empty path, no allocated nodes.
    lightPath = lightEndNode = nullptr;
    eyePath = eyeEndNode = nullptr;
    eyeSize = lightSize = 0;
}

/**
Evaluate the radiance contribution of a bipath. Only Function
evaluation, no pdf involved
*/
ColorRgb
BiPath::evalRadiance() const {
    double red = 1.0;
    double green = 1.0;
    double blue = 1.0;
    double factor = 1.0;
    SimpleRaytracingPathNode *node;
    int i;

    node = eyePath;

    for ( i = 0; i < eyeSize; i++ ) {
        red *= node->getBsdfEval().getR();
        green *= node->getBsdfEval().getG();
        blue *= node->getBsdfEval().getB();
        factor *= node->getGeometricFactor();
        node = node->next();
    }

    node = lightPath;

    for ( i = 0; i < lightSize; i++ ) {
        red *= node->getBsdfEval().getR();
        green *= node->getBsdfEval().getG();
        blue *= node->getBsdfEval().getB();
        factor *= node->getGeometricFactor();
        node = node->next();
    }

    factor *= geomConnect; // Next event ray geometry factor

    const double scale = static_cast<double>(factor);
    return ColorRgb(red * scale, green * scale, blue * scale);
}

/**
Product of the geometry factors of all nodes and of the connection
*/
double
BiPath::computeTotalGeomFactor() const {
    double factor = 1.0;
    const SimpleRaytracingPathNode *node = eyePath;

    for ( int i = 0; i < eyeSize; i++ ) {
        factor *= node->getGeometricFactor();
        node = node->next();
    }

    node = lightPath;

    for ( int i = 0; i < lightSize; i++ ) {
        factor *= node->getGeometricFactor();
        node = node->next();
    }

    factor *= geomConnect; // Next event ray geometry factor

    return factor;
}

/**
Evaluate accumulated PDF of a bipath (no weighting)
*/
double
BiPath::evalPdfAcc() const {
    SimpleRaytracingPathNode *node;
    double pdfAcc = 1.0;
    int i;

    node = eyePath;

    for ( i = 0; i < eyeSize; i++ ) {
        pdfAcc *= node->getPdfFromPrev();
        node = node->next();
    }

    node = lightPath;

    for ( i = 0; i < lightSize; i++ ) {
        pdfAcc *= node->getPdfFromPrev();
        node = node->next();
    }

    return pdfAcc;
}

// Evaluate weight/pdf for a bipath, taking into account other pdf's
// depending on the config (baseConfig).
double
BiPath::evalPdfAndWeight(
    const BidirectionalPathRaytracerConfig *baseConfig,
    double *pPdf,
    double *pWeight) const
{
    int currentConnect;
    double pdfAcc;
    double pdfSum;
    double currentPdf;
    double newPdf;
    double c;
    SimpleRaytracingPathNode *nextNode;
    double realPdf;
    double tmpPdf;
    double weight;

    // First we compute the pdf for generating this path

    pdfAcc = evalPdfAcc();

    // now we compute the weight using the recurrence relation (see Veach PhD)

    currentConnect = eyeSize; // Position of real next event estimator
    //    from this estimator position we go back to the eye and forth
    //    to the light and compute the pdf for those n.e.e. positions
    // currentConnect = depth of eyenode where connection starts

    currentPdf = pdfAcc; // Basis for subsequent pdf computations

    if ( eyeSize == 1 ) {
        c = static_cast<double>(baseConfig->totalSamples); // N.E. to the eye
    } else {
        c = baseConfig->samplesPerPixel;
    }

    if ( lightSize == 1 ) {
        // Account for the importance sampling of the light point
        realPdf = pdfAcc * pdfLNE / lightEndNode->getPdfFromPrev();
    } else {
        realPdf = pdfAcc;
    }

    weight = MultipleImportanceSampling::power(c * realPdf); // Still needs to be divided by the sum
    pdfSum = weight;

    // To the light

    nextNode = lightEndNode;

    while ( currentConnect < eyeSize + lightSize )
        // largest eyenode depth <= light source node (depth seen from eye)
    {
        currentConnect++; // Handle next N.E.E.

        newPdf = currentPdf * nextNode->getPdfFromNext() / nextNode->getPdfFromPrev();

        if ( currentConnect - 1 >=
             baseConfig->minimumPathDepth ) {
            // At this light depth, RR is applied
            newPdf *= nextNode->getRrPdfFromNext();
        }

        if ( currentConnect == 1 ) {
            c = static_cast<double>(baseConfig->totalSamples); // N.E. to the eye
        } else {
            c = baseConfig->samplesPerPixel;
        }

        if ( currentConnect == eyeSize + lightSize - 1 ) {
            // Account for light importance sampling pdf
            tmpPdf = newPdf * pdfLNE / nextNode->previous()->getPdfFromPrev();
        } else {
            tmpPdf = newPdf;
        }

        pdfSum += MultipleImportanceSampling::power(c * tmpPdf);

        currentPdf = newPdf;
        nextNode = nextNode->previous();
    }

    // To the eye
    nextNode = eyeEndNode;
    currentConnect = eyeSize;
    currentPdf = pdfAcc; // Start from actual path pdf

    while ( currentConnect > 1 )  // N.E.E. to eye (=1) included, direct hit
        // on eye not,  light node depth = eye size + light size - 1 - currentConnect
    {
        currentConnect--; // Handle next N.E.E.

        newPdf = currentPdf * nextNode->getPdfFromNext() / nextNode->getPdfFromPrev();

        if ( eyeSize + lightSize - 2 - currentConnect >=
             baseConfig->minimumPathDepth ) {
            // At this light depth, RR is applied
            newPdf *= nextNode->getRrPdfFromNext();
        }

        if ( currentConnect == 1 ) {
            c = static_cast<double>(baseConfig->totalSamples); // N.E. to the eye
        } else {
            c = baseConfig->samplesPerPixel;
        }

        if ( currentConnect == eyeSize + lightSize - 1 ) {
            // Account for light importance sampling pdf
            // This code is only reached for X_0 paths !
            // A path that ends in the background can not be generated from
            // a light: its pdfFromNext is 0
            tmpPdf = nextNode->getPdfFromNext() > 0.0 ? newPdf * pdfLNE / nextNode->getPdfFromNext() : 0.0;
        } else {
            tmpPdf = newPdf;
        }


        pdfSum += MultipleImportanceSampling::power(c * tmpPdf);

        currentPdf = newPdf;
        nextNode = nextNode->previous();
    }

    weight = weight / pdfSum;

    if ( pWeight ) {
        *pWeight = static_cast<double>(weight);
    }

    if ( pPdf ) {
        *pPdf = static_cast<double>(realPdf);
    }

    return static_cast<double>(weight / realPdf);
}

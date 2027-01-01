/**
Stores eyePath and lightPath, lengths and end nodes
*/

package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.render.sampling.MultipleImportanceSampling;

public class BiPath {
    public SimpleRaytracingPathNode eyePath;
    public SimpleRaytracingPathNode eyeEndNode;
    public int eyeSize;

    public SimpleRaytracingPathNode lightPath;
    public SimpleRaytracingPathNode lightEndNode;
    public int lightSize;

    public double pdfLNE; // pdf for sampling the light point separately

    public Vector3Dd dirEL;
    public Vector3Dd dirLE;  // connection dir's

    public double geomConnect;

    // Constructor
    public BiPath() {
        dirEL = new Vector3Dd();
        dirLE = new Vector3Dd();
        init();
    }

    public void init() {
        // Empty path, no allocated nodes.
        lightPath = null;
        lightEndNode = null;
        eyePath = null;
        eyeEndNode = null;
        eyeSize = 0;
        lightSize = 0;
        pdfLNE = 0.0;
        geomConnect = 0.0;
    }

    /**
    Evaluate the radiance contribution of a bipath. Only Function
    evaluation, no pdf involved
    */
    public ColorRgb evalRadiance() {
        ColorRgb col = new ColorRgb();
        double factor = 1.0;
        SimpleRaytracingPathNode node;

        col = new ColorRgb(1.0, 1.0, 1.0);

        node = eyePath;

        for ( int i = 0; i < eyeSize; i++ ) {
            col = col.multiply(new ColorRgb(node.getBsdfEval()));
            factor *= node.getGeometricFactor();
            node = node.next();
        }

        node = lightPath;

        for ( int i = 0; i < lightSize; i++ ) {
            col = col.multiply(new ColorRgb(node.getBsdfEval()));
            factor *= node.getGeometricFactor();
            node = node.next();
        }

        factor *= geomConnect; // Next event ray geometry factor

        col = col.multiply((double)factor);

        return new ColorRgb(col);
    }

    /**
    Product of the geometry factors of all nodes and of the connection
    */
    public double computeTotalGeomFactor() {
        double factor = 1.0;
        SimpleRaytracingPathNode node = eyePath;

        for ( int i = 0; i < eyeSize; i++ ) {
            factor *= node.getGeometricFactor();
            node = node.next();
        }

        node = lightPath;

        for ( int i = 0; i < lightSize; i++ ) {
            factor *= node.getGeometricFactor();
            node = node.next();
        }

        factor *= geomConnect; // Next event ray geometry factor

        return factor;
    }

    /**
    Evaluate accumulated PDF of a bipath (no weighting)
    */
    public double evalPdfAcc() {
        SimpleRaytracingPathNode node;
        double pdfAcc = 1.0;

        node = eyePath;

        for ( int i = 0; i < eyeSize; i++ ) {
            pdfAcc *= node.getPdfFromPrev();
            node = node.next();
        }

        node = lightPath;

        for ( int i = 0; i < lightSize; i++ ) {
            pdfAcc *= node.getPdfFromPrev();
            node = node.next();
        }

        return pdfAcc;
    }

    // Evaluate weight/pdf for a bipath, taking into account other pdf's
    // depending on the config (baseConfig).
    public double
    evalPdfAndWeight(
        BidirectionalPathRaytracerConfig baseConfig,
        double[] pPdf,
        double[] pWeight)
    {
        int currentConnect;
        double pdfAcc;
        double pdfSum;
        double currentPdf;
        double newPdf;
        double c;
        SimpleRaytracingPathNode nextNode;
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
            c = (double)baseConfig.totalSamples; // N.E. to the eye
        } else {
            c = baseConfig.samplesPerPixel;
        }

        if ( lightSize == 1 ) {
            // Account for the importance sampling of the light point
            realPdf = pdfAcc * pdfLNE / lightEndNode.getPdfFromPrev();
        } else {
            realPdf = pdfAcc;
        }

        weight = MultipleImportanceSampling.power(c * realPdf); // Still needs to be divided by the sum
        pdfSum = weight;

        // To the light

        nextNode = lightEndNode;

        while ( currentConnect < eyeSize + lightSize )
            // largest eyenode depth <= light source node (depth seen from eye)
        {
            currentConnect++; // Handle next N.E.E.

            newPdf = currentPdf * nextNode.getPdfFromNext() / nextNode.getPdfFromPrev();

            if ( currentConnect - 1 >= baseConfig.minimumPathDepth ) {
                // At this light depth, RR is applied
                newPdf *= nextNode.getRrPdfFromNext();
            }

            if ( currentConnect == 1 ) {
                c = (double)baseConfig.totalSamples; // N.E. to the eye
            } else {
                c = baseConfig.samplesPerPixel;
            }

            if ( currentConnect == eyeSize + lightSize - 1 ) {
                // Account for light importance sampling pdf
                tmpPdf = newPdf * pdfLNE / nextNode.previous().getPdfFromPrev();
            } else {
                tmpPdf = newPdf;
            }

            pdfSum += MultipleImportanceSampling.power(c * tmpPdf);

            currentPdf = newPdf;
            nextNode = nextNode.previous();
        }

        // To the eye
        nextNode = eyeEndNode;
        currentConnect = eyeSize;
        currentPdf = pdfAcc; // Start from actual path pdf

        while ( currentConnect > 1 )  // N.E.E. to eye (=1) included, direct hit
            // on eye not,  light node depth = eye size + light size - 1 - currentConnect
        {
            currentConnect--; // Handle next N.E.E.

            newPdf = currentPdf * nextNode.getPdfFromNext() / nextNode.getPdfFromPrev();

            if ( eyeSize + lightSize - 2 - currentConnect >= baseConfig.minimumPathDepth ) {
                // At this light depth, RR is applied
                newPdf *= nextNode.getRrPdfFromNext();
            }

            if ( currentConnect == 1 ) {
                c = (double)baseConfig.totalSamples; // N.E. to the eye
            } else {
                c = baseConfig.samplesPerPixel;
            }

            if ( currentConnect == eyeSize + lightSize - 1 ) {
                // Account for light importance sampling pdf
                // This code is only reached for X_0 paths !
                // A path that ends in the background can not be generated from
                // a light: its pdfFromNext is 0
                tmpPdf = nextNode.getPdfFromNext() > 0.0 ? newPdf * pdfLNE / nextNode.getPdfFromNext() : 0.0;
            } else {
                tmpPdf = newPdf;
            }


            pdfSum += MultipleImportanceSampling.power(c * tmpPdf);

            currentPdf = newPdf;
            nextNode = nextNode.previous();
        }

        weight = weight / pdfSum;

        if ( pWeight != null && pWeight.length > 0 ) {
            pWeight[0] = (double)weight;
        }

        if ( pPdf != null && pPdf.length > 0 ) {
            pPdf[0] = (double)realPdf;
        }

        return (double)(weight / realPdf);
    }
}

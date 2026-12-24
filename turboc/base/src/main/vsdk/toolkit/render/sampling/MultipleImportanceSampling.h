//= References:                                                             =
//= [VEAC1995] Veach, Eric and Guibas, Leonidas J. "Optimally Combining     =
//=     Sampling Techniques for Monte Carlo Rendering". SIGGRAPH '95, 1995, =
//=     pp. 419-428.                                                        =

#ifndef __MULTIPLE_IMPORTANCE_SAMPL__
#define __MULTIPLE_IMPORTANCE_SAMPL__

/**
Weights that combine the estimators of one integral that sample it in
different ways (a light and a BSDF, or the connections of a bidirectional
path), with the power heuristic of [VEAC1995], exponent 2. The argument of
`power` is the number of samples of a technique times its density.
*/
class MultipleImportanceSampling {
  public:
    static double power(double samplesTimesDensity)
    {
        return samplesTimesDensity * samplesTimesDensity;
    }

    /**
    @param own `power` of the technique that made the sample
    @param other `power` of the other technique, for the same sample
    */
    static double weight(double own, double other)
    {
        return own / (own + other);
    }
};

#endif

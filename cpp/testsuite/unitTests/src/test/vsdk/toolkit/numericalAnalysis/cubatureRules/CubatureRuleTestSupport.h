#ifndef __CUBATURE_RULE_TEST_SUPPORT__
#define __CUBATURE_RULE_TEST_SUPPORT__

#include <cmath>
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"
#include "vsdk/toolkit/numericalAnalysis/CharacterizationHash.h"

/**
Exact mean values of monomials over the domains of the rules, and the
largest relative error of a rule over all monomials of one total degree
*/
class CubatureRuleTestSupport {
  public:
    enum Domain {
        UNIT_SQUARE,
        STANDARD_TRIANGLE,
        UNIT_BOX
    };

    static double factorial(int n) {
        double r = 1.0;
        for ( int i = 2; i <= n; i++ ) {
            r *= i;
        }
        return r;
    }

    /** Mean of u^a v^b t^c over the domain (c = 0 on 2D domains) */
    static double exactMean(Domain domain, int a, int b, int c) {
        switch ( domain ) {
            case STANDARD_TRIANGLE:
                // Integral over the triangle a! b! / (a + b + 2)!, area 1/2
                return 2.0 * factorial(a) * factorial(b) / factorial(a + b + 2);
            case UNIT_BOX:
                return 1.0 / ((a + 1.0) * (b + 1.0) * (c + 1.0));
            default:
                return 1.0 / ((a + 1.0) * (b + 1.0));
        }
    }

    static double ruleMean(const CubatureRule &rule, int a, int b, int c) {
        double sum = 0.0;
        for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
            sum += rule.getWeight(k) * std::pow(rule.getU(k), a) * std::pow(rule.getV(k), b) * std::pow(rule.getT(k), c);
        }
        return sum;
    }

    static double worstRelativeError(const CubatureRule &rule, Domain domain, int degree) {
        double worst = 0.0;
        const int maximumC = domain == UNIT_BOX ? degree : 0;
        for ( int c = 0; c <= maximumC; c++ ) {
            for ( int a = 0; a + c <= degree; a++ ) {
                const int b = degree - a - c;
                const double exact = exactMean(domain, a, b, c);
                const double error = std::fabs(ruleMean(rule, a, b, c) - exact) / exact;
                worst = error > worst ? error : worst;
            }
        }
        return worst;
    }

    static unsigned long long hashOf(const CubatureRule &rule) {
        CharacterizationHash hash;
        hash.addUnsigned(static_cast<unsigned>(rule.getNumberOfNodes()));
        for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
            hash.addDouble(rule.getU(k));
            hash.addDouble(rule.getV(k));
            hash.addDouble(rule.getT(k));
            hash.addDouble(rule.getWeight(k));
        }
        return hash.getHash();
    }
};

#endif

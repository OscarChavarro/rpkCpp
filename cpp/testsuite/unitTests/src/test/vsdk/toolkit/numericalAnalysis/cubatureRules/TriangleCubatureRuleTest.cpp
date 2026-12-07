#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRuleTestSupport.h"

namespace {

// The twelve rules requested by RenderPark: the non-product rules of degree
// 1 to 9, then the Gauss product rules of degree 3, 5 and 7
struct RuleRequest {
    CubatureDegree degree;
    CubatureFamily family;
};

const RuleRequest ALL_REQUESTS[] = {
    {CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_2, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_3, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_4, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_5, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_6, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_7, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_8, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_9, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_3, CubatureFamily::GAUSS_PRODUCT},
    {CubatureDegree::DEGREE_5, CubatureFamily::GAUSS_PRODUCT},
    {CubatureDegree::DEGREE_7, CubatureFamily::GAUSS_PRODUCT}
};
// Relative error below which a monomial counts as integrated exactly
const double EXACT = 1.0e-12;

}

/**
Degree actually built for each request (degree, family): there is no triangle
rule of degree 6 (it gives the degree 7 rule) and no product rule over the
triangle (Gauss product of degree 3, 5, 7 gives the non-product rule of degree
5, 7, 9)
*/
TEST(TriangleCubatureRuleTest, given_everyDegree_when_constructed_then_degreeAndNodesAsTabulated) {
    const int expectedDegree[] = {1, 2, 3, 4, 5, 7, 7, 8, 9, 5, 7, 9};
    const int expectedNodes[] = {1, 3, 4, 6, 7, 12, 12, 16, 19, 7, 12, 19};
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange and 2. Action
        const TriangleCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 3. Assert
        EXPECT_EQ(rule.getDegree(), expectedDegree[d]) << "request " << d;
        EXPECT_EQ(rule.getNumberOfNodes(), expectedNodes[d]) << "request " << d;
        EXPECT_NE(rule.getDescription(), nullptr);
    }
}

TEST(TriangleCubatureRuleTest, given_everyDegree_when_monomialsUpToDegreeIntegrated_then_exact) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange
        const TriangleCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        for ( int degree = 0; degree <= rule.getDegree(); degree++ ) {
            // 2. Action
            const double error = CubatureRuleTestSupport::worstRelativeError(rule, CubatureRuleTestSupport::STANDARD_TRIANGLE, degree);

            // 3. Assert
            EXPECT_LT(error, EXACT) << rule.getDescription() << ", monomials of degree " << degree;
        }
    }
}

// The tabulated degree is the largest one: the rules are not exact one degree above
TEST(TriangleCubatureRuleTest, given_everyDegree_when_monomialsOfNextDegreeIntegrated_then_notExact) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange
        const TriangleCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 2. Action
        const double error = CubatureRuleTestSupport::worstRelativeError(rule, CubatureRuleTestSupport::STANDARD_TRIANGLE, rule.getDegree() + 1);

        // 3. Assert
        EXPECT_GT(error, EXACT) << rule.getDescription();
    }
}

TEST(TriangleCubatureRuleTest, given_everyDegree_when_constructed_then_nodesInsideDomainAndWeightsSumToOne) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange
        const TriangleCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);
        double sum = 0.0;

        for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
            // 2. Action
            sum += rule.getWeight(k);

            // 3. Assert
            EXPECT_GE(rule.getU(k), 0.0) << rule.getDescription() << " node " << k;
            EXPECT_GE(rule.getV(k), 0.0) << rule.getDescription() << " node " << k;
            EXPECT_LE(rule.getU(k), 1.0) << rule.getDescription() << " node " << k;
            EXPECT_LE(rule.getV(k), 1.0) << rule.getDescription() << " node " << k;
            EXPECT_EQ(rule.getT(k), 0.0) << rule.getDescription() << " node " << k;
            EXPECT_LE(rule.getU(k) + rule.getV(k), 1.0 + 1.0e-15) << rule.getDescription() << " node " << k;
        }
        EXPECT_NEAR(sum, 1.0, 1.0e-15) << rule.getDescription();
    }
}

/**
Hashes of the nodes and weights of every rule, taken from the static
implementation before the immutable redesign (plan step 1c)
*/
TEST(TriangleCubatureRuleTest, given_everyDegree_when_nodesHashed_then_matchPreRedesignTables) {
    const unsigned long long expected[] = {
        0x16b5770c7a6c56fbuLL, 0x3cc12e294e8b5dc6uLL, 0x5a5eb6e945814240uLL, 0x30b51bca2818f3e1uLL,
        0x971c8e2b1678429auLL, 0x2f8d4eac27fca3cbuLL, 0x2f8d4eac27fca3cbuLL, 0xac41be487903685duLL,
        0x0005c8b37231c0f9uLL, 0x971c8e2b1678429auLL, 0x2f8d4eac27fca3cbuLL, 0x0005c8b37231c0f9uLL
    };
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange and 2. Action
        const TriangleCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 3. Assert
        EXPECT_EQ(CubatureRuleTestSupport::hashOf(rule), expected[d]) << rule.getDescription();
    }
}

// The degree 3 rule of Stroud T2:3-1 [STRO1971] has a negative weight at the centroid
TEST(TriangleCubatureRuleTest, given_degree3_when_constructed_then_negativeCentroidWeight) {
    // 1. Arrange and 2. Action
    const TriangleCubatureRule rule(CubatureDegree::DEGREE_3, CubatureFamily::NON_PRODUCT);

    // 3. Assert
    ASSERT_EQ(rule.getNumberOfNodes(), 4);
    EXPECT_DOUBLE_EQ(rule.getU(0), 1.0 / 3.0);
    EXPECT_DOUBLE_EQ(rule.getV(0), 1.0 / 3.0);
    EXPECT_DOUBLE_EQ(rule.getWeight(0), -27.0 / 48.0);
}

// No product rules over the triangle: only degrees 3, 5 and 7 have a fallback
TEST(TriangleCubatureRuleTest, given_gaussProductWithoutFallback_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);
    const CubatureDegree degrees[] = {
        CubatureDegree::DEGREE_1, CubatureDegree::DEGREE_2, CubatureDegree::DEGREE_4, CubatureDegree::DEGREE_6,
        CubatureDegree::DEGREE_8, CubatureDegree::DEGREE_9
    };

    // 2. Action and 3. Assert
    for ( CubatureDegree degree : degrees ) {
        EXPECT_THROW(TriangleCubatureRule(degree, CubatureFamily::GAUSS_PRODUCT), VSDKFatalException)
            << "degree " << static_cast<int>(degree);
    }
}

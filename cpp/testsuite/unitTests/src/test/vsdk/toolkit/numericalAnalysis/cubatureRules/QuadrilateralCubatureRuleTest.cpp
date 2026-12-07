#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.h"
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
Degree actually built for each request (degree, family); the product rules keep their own degree
*/
TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_constructed_then_degreeAndNodesAsTabulated) {
    const int expectedDegree[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 3, 5, 7};
    const int expectedNodes[] = {1, 3, 4, 6, 7, 10, 12, 16, 17, 4, 9, 16};
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange and 2. Action
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 3. Assert
        EXPECT_EQ(rule.getDegree(), expectedDegree[d]) << "request " << d;
        EXPECT_EQ(rule.getNumberOfNodes(), expectedNodes[d]) << "request " << d;
        EXPECT_NE(rule.getDescription(), nullptr);
    }
}

TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_monomialsUpToDegreeIntegrated_then_exact) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        for ( int degree = 0; degree <= rule.getDegree(); degree++ ) {
            // 2. Action
            const double error = CubatureRuleTestSupport::worstRelativeError(rule, CubatureRuleTestSupport::UNIT_SQUARE, degree);

            // 3. Assert
            EXPECT_LT(error, EXACT) << rule.getDescription() << ", monomials of degree " << degree;
        }
    }
}

// The tabulated degree is the largest one: the rules are not exact one degree above
TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_monomialsOfNextDegreeIntegrated_then_notExact) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 2. Action
        const double error = CubatureRuleTestSupport::worstRelativeError(rule, CubatureRuleTestSupport::UNIT_SQUARE, rule.getDegree() + 1);

        // 3. Assert
        EXPECT_GT(error, EXACT) << rule.getDescription();
    }
}

TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_constructed_then_nodesInsideDomainAndWeightsSumToOne) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);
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
        }
        EXPECT_NEAR(sum, 1.0, 1.0e-15) << rule.getDescription();
    }
}

/**
Hashes of the nodes and weights of every rule, taken from the static
implementation before the immutable redesign (plan step 1c)
*/
TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_nodesHashed_then_matchPreRedesignTables) {
    const unsigned long long expected[] = {
        0xf8495e80552325bbuLL, 0xa0858b2477985eeeuLL, 0x9e55df0e551adae3uLL, 0xcad1befc01e93055uLL,
        0x86722112c58c3b82uLL, 0x4bc950861bf6f898uLL, 0x1e8e92ed2224010fuLL, 0x859cfa6f9845aaf4uLL,
        0xf1f5a9a130c2b8f9uLL, 0x1fc7695bd9bb4d37uLL, 0x9b4d6b4efe3c795buLL, 0x09d7eb3a10690443uLL
    };
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange and 2. Action
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 3. Assert
        EXPECT_EQ(CubatureRuleTestSupport::hashOf(rule), expected[d]) << rule.getDescription();
    }
}

// The product Gauss rules are the tensor products of the 1D Gauss-Legendre rules [GAUS1815]
TEST(QuadrilateralCubatureRuleTest, given_productDegrees_when_constructed_then_squaredNumberOfNodes) {
    // 1. Arrange and 2. Action
    const QuadrilateralCubatureRule rule3(CubatureDegree::DEGREE_3, CubatureFamily::GAUSS_PRODUCT);
    const QuadrilateralCubatureRule rule5(CubatureDegree::DEGREE_5, CubatureFamily::GAUSS_PRODUCT);
    const QuadrilateralCubatureRule rule7(CubatureDegree::DEGREE_7, CubatureFamily::GAUSS_PRODUCT);

    // 3. Assert
    EXPECT_EQ(rule3.getNumberOfNodes(), 2 * 2);
    EXPECT_EQ(rule5.getNumberOfNodes(), 3 * 3);
    EXPECT_EQ(rule7.getNumberOfNodes(), 4 * 4);
}

// Gauss product rules exist for odd degrees 3, 5 and 7 only
TEST(QuadrilateralCubatureRuleTest, given_gaussProductOfOtherDegree_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);
    const CubatureDegree degrees[] = {
        CubatureDegree::DEGREE_1, CubatureDegree::DEGREE_2, CubatureDegree::DEGREE_4, CubatureDegree::DEGREE_6,
        CubatureDegree::DEGREE_8, CubatureDegree::DEGREE_9
    };

    // 2. Action and 3. Assert
    for ( CubatureDegree degree : degrees ) {
        EXPECT_THROW(QuadrilateralCubatureRule(degree, CubatureFamily::GAUSS_PRODUCT), VSDKFatalException)
            << "degree " << static_cast<int>(degree);
    }
}

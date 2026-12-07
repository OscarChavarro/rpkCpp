#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/BoxCubatureRule.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRuleTestSupport.h"

namespace {

// Relative error below which a monomial counts as integrated exactly
const double EXACT = 1.0e-12;

}

TEST(BoxCubatureRuleTest, given_supportedDegrees_when_constructed_then_degreeAndNodesAsTabulated) {
    // 1. Arrange and 2. Action
    const BoxCubatureRule cornersAndCenter(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT);
    const BoxCubatureRule product(CubatureDegree::DEGREE_3, CubatureFamily::GAUSS_PRODUCT);

    // 3. Assert
    EXPECT_EQ(cornersAndCenter.getDegree(), 1);
    EXPECT_EQ(cornersAndCenter.getNumberOfNodes(), 9);
    EXPECT_EQ(product.getDegree(), 3);
    EXPECT_EQ(product.getNumberOfNodes(), 8);
}

TEST(BoxCubatureRuleTest, given_supportedDegrees_when_monomialsIntegrated_then_exactUpToDegreeOnly) {
    const BoxCubatureRule rules[] = {
        BoxCubatureRule(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT),
        BoxCubatureRule(CubatureDegree::DEGREE_3, CubatureFamily::GAUSS_PRODUCT)
    };
    for ( const BoxCubatureRule &rule : rules ) {
        // 1. Arrange

        // 2. Action and 3. Assert
        for ( int degree = 0; degree <= rule.getDegree(); degree++ ) {
            EXPECT_LT(CubatureRuleTestSupport::worstRelativeError(rule, CubatureRuleTestSupport::UNIT_BOX, degree), EXACT)
                << rule.getDescription() << ", monomials of degree " << degree;
        }
        EXPECT_GT(CubatureRuleTestSupport::worstRelativeError(rule, CubatureRuleTestSupport::UNIT_BOX, rule.getDegree() + 1), EXACT)
            << rule.getDescription();
    }
}

TEST(BoxCubatureRuleTest, given_supportedDegrees_when_constructed_then_nodesInsideUnitBoxAndWeightsSumToOne) {
    const BoxCubatureRule rules[] = {
        BoxCubatureRule(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT),
        BoxCubatureRule(CubatureDegree::DEGREE_3, CubatureFamily::GAUSS_PRODUCT)
    };
    for ( const BoxCubatureRule &rule : rules ) {
        // 1. Arrange
        double sum = 0.0;

        for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
            // 2. Action
            sum += rule.getWeight(k);

            // 3. Assert
            EXPECT_GE(rule.getU(k), 0.0);
            EXPECT_GE(rule.getV(k), 0.0);
            EXPECT_GE(rule.getT(k), 0.0);
            EXPECT_LE(rule.getU(k), 1.0);
            EXPECT_LE(rule.getV(k), 1.0);
            EXPECT_LE(rule.getT(k), 1.0);
            EXPECT_GT(rule.getWeight(k), 0.0);
        }
        EXPECT_NEAR(sum, 1.0, 1.0e-15) << rule.getDescription();
    }
}

// Hash of the degree 1 rule from the static implementation before plan step 1c
TEST(BoxCubatureRuleTest, given_degree1_when_nodesHashed_then_matchPreRedesignTable) {
    // 1. Arrange and 2. Action
    const BoxCubatureRule rule(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT);

    // 3. Assert
    EXPECT_EQ(CubatureRuleTestSupport::hashOf(rule), 0x3b7d6052d8d1f5eauLL);
}

TEST(BoxCubatureRuleTest, given_unsupportedDegree_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);

    // 2. Action and 3. Assert
    EXPECT_THROW(BoxCubatureRule(CubatureDegree::DEGREE_2, CubatureFamily::NON_PRODUCT), VSDKFatalException);
    EXPECT_THROW(BoxCubatureRule(CubatureDegree::DEGREE_3, CubatureFamily::NON_PRODUCT), VSDKFatalException);
    EXPECT_THROW(BoxCubatureRule(CubatureDegree::DEGREE_9, CubatureFamily::NON_PRODUCT), VSDKFatalException);
    EXPECT_THROW(BoxCubatureRule(CubatureDegree::DEGREE_1, CubatureFamily::GAUSS_PRODUCT), VSDKFatalException);
    EXPECT_THROW(BoxCubatureRule(CubatureDegree::DEGREE_7, CubatureFamily::GAUSS_PRODUCT), VSDKFatalException);
}

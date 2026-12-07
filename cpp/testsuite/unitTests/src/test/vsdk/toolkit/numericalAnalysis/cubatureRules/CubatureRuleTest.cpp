#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"

namespace {

// Documented limit: at most 20 nodes per rule
const int MAXIMUM_NODES = 20;

}

TEST(CubatureRuleTest, given_nodeArrays_when_constructed_then_gettersReturnCopies) {
    // 1. Arrange
    double u[2] = {0.25, 0.75};
    double v[2] = {0.5, 0.125};
    double t[2] = {0.0, 1.0};
    double w[2] = {0.375, 0.625};

    // 2. Action
    const CubatureRule rule("two nodes", 1, 2, u, v, t, w);
    u[0] = v[0] = t[0] = w[0] = -1.0;

    // 3. Assert
    EXPECT_STREQ(rule.getDescription(), "two nodes");
    EXPECT_EQ(rule.getDegree(), 1);
    EXPECT_EQ(rule.getNumberOfNodes(), 2);
    EXPECT_EQ(rule.getU(0), 0.25);
    EXPECT_EQ(rule.getV(0), 0.5);
    EXPECT_EQ(rule.getT(0), 0.0);
    EXPECT_EQ(rule.getWeight(0), 0.375);
    EXPECT_EQ(rule.getU(1), 0.75);
    EXPECT_EQ(rule.getV(1), 0.125);
    EXPECT_EQ(rule.getT(1), 1.0);
    EXPECT_EQ(rule.getWeight(1), 0.625);
}

TEST(CubatureRuleTest, given_maximumNumberOfNodes_when_constructed_then_allNodesKept) {
    // 1. Arrange
    double u[MAXIMUM_NODES];
    double w[MAXIMUM_NODES];
    for ( int k = 0; k < MAXIMUM_NODES; k++ ) {
        u[k] = k;
        w[k] = 1.0 / MAXIMUM_NODES;
    }

    // 2. Action
    const CubatureRule rule("full", 0, MAXIMUM_NODES, u, u, u, w);

    // 3. Assert
    ASSERT_EQ(rule.getNumberOfNodes(), MAXIMUM_NODES);
    EXPECT_EQ(rule.getMaximumNumberOfNodes(), MAXIMUM_NODES);
    EXPECT_EQ(rule.getU(MAXIMUM_NODES - 1), MAXIMUM_NODES - 1.0);
}

TEST(CubatureRuleTest, given_numberOfNodesOutsideRange_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);
    double x[MAXIMUM_NODES + 1] = {};

    // 2. Action and 3. Assert
    EXPECT_THROW(CubatureRule("none", 1, 0, x, x, x, x), VSDKFatalException);
    EXPECT_THROW(CubatureRule("too many", 1, MAXIMUM_NODES + 1, x, x, x, x), VSDKFatalException);
}

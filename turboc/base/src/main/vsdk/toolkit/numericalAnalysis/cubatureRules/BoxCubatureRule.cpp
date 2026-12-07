#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/BoxCubatureRule.h"

// Constants of the tables (static constexpr members in the cpp port, see the
// class comment)
#define D_1_9_U (1.0)
#define D_1_9_W (8.0 / 9.0)
#define D_3_8_U (0.57735026918962576450)

// Tables of the rules, private constants of the class

// Degree 1, 9 positions: the 8 corners and the center
const BoxCubatureRule::RuleTable BoxCubatureRule::CRV1 = {
    "boxes degree 1, 9 positions (the corners + center)",
    1,
    9,
    {D_1_9_U, D_1_9_U, D_1_9_U, D_1_9_U, -D_1_9_U, -D_1_9_U, -D_1_9_U, -D_1_9_U, 0.0},
    {D_1_9_U, D_1_9_U, -D_1_9_U, -D_1_9_U, D_1_9_U, D_1_9_U, -D_1_9_U, -D_1_9_U, 0.0},
    {D_1_9_U, -D_1_9_U, D_1_9_U, -D_1_9_U, D_1_9_U, -D_1_9_U, D_1_9_U, -D_1_9_U, 0.0},
    {D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W}
};

// Degree 3, 8 positions, product Gauss-Legendre formula [GAUS1815], [STRO1971]
const BoxCubatureRule::RuleTable BoxCubatureRule::CRV3_PRODUCT = {
    "boxes degree 3, 8 positions, product Gauss formula",
    3,
    8,
    {D_3_8_U, D_3_8_U, D_3_8_U, D_3_8_U, -D_3_8_U, -D_3_8_U, -D_3_8_U, -D_3_8_U},
    {D_3_8_U, D_3_8_U, -D_3_8_U, -D_3_8_U, D_3_8_U, D_3_8_U, -D_3_8_U, -D_3_8_U},
    {D_3_8_U, -D_3_8_U, D_3_8_U, -D_3_8_U, D_3_8_U, -D_3_8_U, D_3_8_U, -D_3_8_U},
    {1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0}
};

#undef D_1_9_U
#undef D_1_9_W
#undef D_3_8_U

const BoxCubatureRule::RuleTable &
BoxCubatureRule::selectTable(CubatureDegree degree, CubatureFamily family) const {
    if ( family == CubatureFamily::NON_PRODUCT && degree == CubatureDegree::DEGREE_1 ) {
        return CRV1;
    }
    if ( family == CubatureFamily::GAUSS_PRODUCT && degree == CubatureDegree::DEGREE_3 ) {
        return CRV3_PRODUCT;
    }
    // Turbo C++ 3.0 does not take String temporaries in conditional
    // expressions
    String familyName("non-product");
    if ( family == CubatureFamily::GAUSS_PRODUCT ) {
        familyName = "Gauss product";
    }
    Logger::reportMessage("BoxCubatureRule", Logger::FATAL_ERROR, "BoxCubatureRule",
        String("No box rule of degree ") + String::valueOf((int)degree) + " in the " + familyName + " family");
    return CRV1;
}

/**
Maps the rule over [-1, 1]^3 to [0, 1]^3: x -> (x + 1) / 2 on the three axes,
and the weights divided by the volume ratio 8
*/
BoxCubatureRule::BoxCubatureRule(CubatureDegree degree, CubatureFamily family): CubatureRule() {
    RuleTable rule = selectTable(degree, family);
    int k;
    for ( k = 0; k < rule.numberOfNodes; k++ ) {
        rule.nodeU[k] = (rule.nodeU[k] + 1.0) / 2.0;
        rule.nodeV[k] = (rule.nodeV[k] + 1.0) / 2.0;
        rule.nodeT[k] = (rule.nodeT[k] + 1.0) / 2.0;
        rule.weights[k] = rule.weights[k] / 8.0;
    }
    setNodes(rule);
}

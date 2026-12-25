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
static const double CRV1_U[] = {D_1_9_U, D_1_9_U, D_1_9_U, D_1_9_U, -D_1_9_U, -D_1_9_U, -D_1_9_U, -D_1_9_U, 0.0};
static const double CRV1_V[] = {D_1_9_U, D_1_9_U, -D_1_9_U, -D_1_9_U, D_1_9_U, D_1_9_U, -D_1_9_U, -D_1_9_U, 0.0};
static const double CRV1_T[] = {D_1_9_U, -D_1_9_U, D_1_9_U, -D_1_9_U, D_1_9_U, -D_1_9_U, D_1_9_U, -D_1_9_U, 0.0};
static const double CRV1_W[] = {D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W};
const BoxCubatureRule::RuleTable BoxCubatureRule::CRV1(
    "boxes degree 1, 9 positions (the corners + center)",
    1,
    9,
    CRV1_U, CRV1_V, CRV1_T, CRV1_W);

// Degree 3, 8 positions, product Gauss-Legendre formula [GAUS1815], [STRO1971]
static const double CRV3_PRODUCT_U[] = {D_3_8_U, D_3_8_U, D_3_8_U, D_3_8_U, -D_3_8_U, -D_3_8_U, -D_3_8_U, -D_3_8_U};
static const double CRV3_PRODUCT_V[] = {D_3_8_U, D_3_8_U, -D_3_8_U, -D_3_8_U, D_3_8_U, D_3_8_U, -D_3_8_U, -D_3_8_U};
static const double CRV3_PRODUCT_T[] = {D_3_8_U, -D_3_8_U, D_3_8_U, -D_3_8_U, D_3_8_U, -D_3_8_U, D_3_8_U, -D_3_8_U};
static const double CRV3_PRODUCT_W[] = {1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0};
const BoxCubatureRule::RuleTable BoxCubatureRule::CRV3_PRODUCT(
    "boxes degree 3, 8 positions, product Gauss formula",
    3,
    8,
    CRV3_PRODUCT_U, CRV3_PRODUCT_V, CRV3_PRODUCT_T, CRV3_PRODUCT_W);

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
    const RuleTable &table = selectTable(degree, family);
    const int numberOfNodes = table.getNumberOfNodes();
    double u[MAXIMUM_NODES];
    double v[MAXIMUM_NODES];
    double t[MAXIMUM_NODES];
    double w[MAXIMUM_NODES];
    int k;
    for ( k = 0; k < numberOfNodes; k++ ) {
        u[k] = (table.getU(k) + 1.0) / 2.0;
        v[k] = (table.getV(k) + 1.0) / 2.0;
        t[k] = (table.getT(k) + 1.0) / 2.0;
        w[k] = table.getWeight(k) / 8.0;
    }
    setNodes(RuleTable(table.getDescription(), table.getDegree(), numberOfNodes, u, v, t, w));
}

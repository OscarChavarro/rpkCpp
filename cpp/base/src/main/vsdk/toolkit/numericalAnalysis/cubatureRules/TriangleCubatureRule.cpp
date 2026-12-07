/**
Good cubature rules of degree <= 9 for triangles, after Philippe Bekaert,
K. U. Leuven, September 5 1995 (RenderPark).
*/

#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"

// Tables of the rules, private constants of the class

// Degree 1, 1 point: the centroid
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT1 = {
    "triangles degree 1, 1 positions",
    1,
    1,
    {1.0 / 3.0},
    {1.0 / 3.0},
    {0.0},
    {1.0}
};

// Degree 2, 3 positions [HAMM1956], [STRO1971] p. 307 (T2:2-1)
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT2 = {
    "triangles degree 2, 3 positions",
    2,
    3,
    {1.0 / 6.0, 1.0 / 6.0, 2.0 / 3.0},
    {1.0 / 6.0, 2.0 / 3.0, 1.0 / 6.0},
    {0.0, 0.0, 0.0},
    {1.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0}
};

// Degree 3, 4 positions, one negative weight [HAMM1956], [STRO1971] p. 308 (T2:3-1)
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT3 = {
    "triangles degree 3, 4 positions",
    3,
    4,
    {1.0 / 3.0, 0.2, 0.2, 0.6},
    {1.0 / 3.0, 0.2, 0.6, 0.2},
    {0.0, 0.0, 0.0, 0.0},
    {-9.0 / 16.0, 25.0 / 48.0, 25.0 / 48.0, 25.0 / 48.0}
};

// Degree 4, 6 positions [LYNE1975]
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT4 = {
    "triangles degree 4, 6 positions",
    4,
    6,
    {D_4_6_A1, D_4_6_B1, D_4_6_C1, D_4_6_A2, D_4_6_B2, D_4_6_C2},
    {D_4_6_B1, D_4_6_C1, D_4_6_A1, D_4_6_B2, D_4_6_C2, D_4_6_A2},
    {0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
    {D_4_6_W1, D_4_6_W1, D_4_6_W1, D_4_6_W2, D_4_6_W2, D_4_6_W2}
};

// Degree 5, 7 positions [RADO1948], [STRO1971] p. 314 (T2:5-1)
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT5 = {
    "triangles degree 5, 7 positions",
    5,
    7,
    {D_5_7_T, D_5_7_R, D_5_7_R, D_5_7_S, D_5_7_U, D_5_7_U, D_5_7_V},
    {D_5_7_T, D_5_7_R, D_5_7_S, D_5_7_R, D_5_7_U, D_5_7_V, D_5_7_U},
    {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
    {D_5_7_A, D_5_7_B, D_5_7_B, D_5_7_B, D_5_7_C, D_5_7_C, D_5_7_C}
};

// Degree 7, 12 positions [GATE1988]
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT7 = {
    "triangles degree 7, 12 positions",
    7,
    12,
    {D_7_12_A1, D_7_12_B1, D_7_12_C1, D_7_12_A2, D_7_12_B2, D_7_12_C2,
     D_7_12_A3, D_7_12_B3, D_7_12_C3, D_7_12_A4, D_7_12_B4, D_7_12_C4},
    {D_7_12_B1, D_7_12_C1, D_7_12_A1, D_7_12_B2, D_7_12_C2, D_7_12_A2,
     D_7_12_B3, D_7_12_C3, D_7_12_A3, D_7_12_B4, D_7_12_C4, D_7_12_A4},
    {0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
     0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
    {D_7_12_W1, D_7_12_W1, D_7_12_W1, D_7_12_W2, D_7_12_W2, D_7_12_W2,
     D_7_12_W3, D_7_12_W3, D_7_12_W3, D_7_12_W4, D_7_12_W4, D_7_12_W4}
};

// Degree 8, 16 positions [LYNE1975]
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT8 = {
    "triangles degree 8, 16 positions",
    8,
    16,
    {D_8_16_A0,
     D_8_16_A1, D_8_16_B1, D_8_16_C1,
     D_8_16_A2, D_8_16_B2, D_8_16_C2,
     D_8_16_A3, D_8_16_B3, D_8_16_C3,
     D_8_16_A4, D_8_16_A4, D_8_16_B4, D_8_16_B4, D_8_16_C4, D_8_16_C4},
    {D_8_16_B0,
     D_8_16_B1, D_8_16_C1, D_8_16_A1,
     D_8_16_B2, D_8_16_C2, D_8_16_A2,
     D_8_16_B3, D_8_16_C3, D_8_16_A3,
     D_8_16_B4, D_8_16_C4, D_8_16_C4, D_8_16_A4, D_8_16_A4, D_8_16_B4},
    {0.0,
     0.0, 0.0, 0.0,
     0.0, 0.0, 0.0,
     0.0, 0.0, 0.0,
     0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
    {D_8_16_W0,
     D_8_16_W1, D_8_16_W1, D_8_16_W1,
     D_8_16_W2, D_8_16_W2, D_8_16_W2,
     D_8_16_W3, D_8_16_W3, D_8_16_W3,
     D_8_16_W4, D_8_16_W4, D_8_16_W4, D_8_16_W4, D_8_16_W4, D_8_16_W4}
};

// Degree 9, 19 positions [LYNE1975]. No degree 9 rule over the triangle with
// the minimal number of 17 nodes is known [COOL1993]
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT9 = {
    "triangles degree 9, 19 positions",
    9,
    19,
    {D_9_19_A0,
     D_9_19_A1, D_9_19_B1, D_9_19_C1,
     D_9_19_A2, D_9_19_B2, D_9_19_C2,
     D_9_19_A3, D_9_19_B3, D_9_19_C3,
     D_9_19_A4, D_9_19_B4, D_9_19_C4,
     D_9_19_A5, D_9_19_A5, D_9_19_B5,
     D_9_19_B5, D_9_19_C5, D_9_19_C5},
    {D_9_19_B0,
     D_9_19_B1, D_9_19_C1, D_9_19_A1,
     D_9_19_B2, D_9_19_C2, D_9_19_A2,
     D_9_19_B3, D_9_19_C3, D_9_19_A3,
     D_9_19_B4, D_9_19_C4, D_9_19_A4,
     D_9_19_B5, D_9_19_C5, D_9_19_C5,
     D_9_19_A5, D_9_19_A5, D_9_19_B5},
    {0.0,
     0.0, 0.0, 0.0,
     0.0, 0.0, 0.0,
     0.0, 0.0, 0.0,
     0.0, 0.0, 0.0,
     0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
    {D_9_19_W0,
     D_9_19_W1, D_9_19_W1, D_9_19_W1,
     D_9_19_W2, D_9_19_W2, D_9_19_W2,
     D_9_19_W3, D_9_19_W3, D_9_19_W3,
     D_9_19_W4, D_9_19_W4, D_9_19_W4,
     D_9_19_W5, D_9_19_W5, D_9_19_W5,
     D_9_19_W5, D_9_19_W5, D_9_19_W5}
};

const TriangleCubatureRule::RuleTable &
TriangleCubatureRule::selectTable(CubatureDegree degree, CubatureFamily family) const {
    if ( family == CubatureFamily::GAUSS_PRODUCT ) {
        // No product rules over the triangle: the non-product rule of degree + 2
        switch ( degree ) {
            case CubatureDegree::DEGREE_3:
                return CRT5;
            case CubatureDegree::DEGREE_5:
                return CRT7;
            case CubatureDegree::DEGREE_7:
                return CRT9;
            default:
                break;
        }
    } else {
        switch ( degree ) {
            case CubatureDegree::DEGREE_1:
                return CRT1;
            case CubatureDegree::DEGREE_2:
                return CRT2;
            case CubatureDegree::DEGREE_3:
                return CRT3;
            case CubatureDegree::DEGREE_4:
                return CRT4;
            case CubatureDegree::DEGREE_5:
                return CRT5;
            case CubatureDegree::DEGREE_6:
            case CubatureDegree::DEGREE_7:
                // No degree 6 rule: the degree 7 rule
                return CRT7;
            case CubatureDegree::DEGREE_8:
                return CRT8;
            case CubatureDegree::DEGREE_9:
                return CRT9;
        }
    }
    Logger::reportMessage("TriangleCubatureRule", Logger::FATAL_ERROR, "TriangleCubatureRule",
        java::String::format("No triangle rule of degree %d in the %s family", static_cast<int>(degree),
            family == CubatureFamily::GAUSS_PRODUCT ? "Gauss product" : "non-product"));
    return CRT1;
}

/**
The tables are over the standard triangle already: the rule is used as tabulated
*/
TriangleCubatureRule::TriangleCubatureRule(CubatureDegree degree, CubatureFamily family): CubatureRule() {
    setNodes(selectTable(degree, family));
}

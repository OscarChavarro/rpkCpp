/**
Good cubature rules of degree <= 9 for triangles, after Philippe Bekaert,
K. U. Leuven, September 5 1995 (RenderPark).
*/

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"

// Constants of the tables (static constexpr members in the cpp port, see the
// class comment)
#define D_4_6_W1 (3.298552309659655e-1 / 3.0)
#define D_4_6_A1 (8.168475729804585e-1)
#define D_4_6_B1 (9.157621350977073e-2)
#define D_4_6_C1 (D_4_6_B1)
#define D_4_6_W2 (6.701447690340345e-1 / 3.0)
#define D_4_6_A2 (1.081030181680702e-1)
#define D_4_6_B2 (4.459484909159649e-1)
#define D_4_6_C2 (D_4_6_B2)
#define D_5_7_R (0.1012865073234563)
#define D_5_7_S (0.7974269853530873)
#define D_5_7_T (1.0 / 3.0)
#define D_5_7_U (0.4701420641051151)
#define D_5_7_V (0.05971587178976981)
#define D_5_7_A (0.225)
#define D_5_7_B (0.1259391805448271)
#define D_5_7_C (0.1323941527885062)
#define D_7_12_W1 (0.2651702815743450e-1 * 2.0)
#define D_7_12_A1 (0.6238226509439084e-1)
#define D_7_12_B1 (0.6751786707392436e-1)
#define D_7_12_C1 (0.8700998678316848)
#define D_7_12_W2 (0.4388140871444811e-1 * 2.0)
#define D_7_12_A2 (0.5522545665692000e-1)
#define D_7_12_B2 (0.3215024938520156)
#define D_7_12_C2 (0.6232720494910644)
#define D_7_12_W3 (0.2877504278497528e-1 * 2.0)
#define D_7_12_A3 (0.3432430294509488e-1)
#define D_7_12_B3 (0.6609491961867980)
#define D_7_12_C3 (0.3047265008681072)
#define D_7_12_W4 (0.6749318700980879e-1 * 2.0)
#define D_7_12_A4 (0.5158423343536001)
#define D_7_12_B4 (0.2777161669764050)
#define D_7_12_C4 (0.2064414986699949)
#define D_8_16_W0 (1.443156076777862e-1)
#define D_8_16_A0 (3.333333333333333e-1)
#define D_8_16_B0 (3.333333333333333e-1)
#define D_8_16_W1 (2.852749028018549e-1 / 3.0)
#define D_8_16_A1 (8.141482341455413e-2)
#define D_8_16_B1 (4.592925882927229e-1)
#define D_8_16_C1 (D_8_16_B1)
#define D_8_16_W2 (9.737549286959440e-2 / 3.0)
#define D_8_16_A2 (8.989055433659379e-1)
#define D_8_16_B2 (5.054722831703103e-2)
#define D_8_16_C2 (D_8_16_B2)
#define D_8_16_W3 (3.096521116041552e-1 / 3.0)
#define D_8_16_A3 (6.588613844964797e-1)
#define D_8_16_B3 (1.705693077517601e-1)
#define D_8_16_C3 (D_8_16_B3)
#define D_8_16_W4 (1.633818850466092e-1 / 6.0)
#define D_8_16_A4 (8.394777409957211e-3)
#define D_8_16_B4 (7.284923929554041e-1)
#define D_8_16_C4 (2.631128296346387e-1)
#define D_9_19_W0 (9.713579628279610e-2)
#define D_9_19_A0 (3.333333333333333e-1)
#define D_9_19_B0 (3.333333333333333e-1)
#define D_9_19_W1 (9.400410068141950e-2 / 3.0)
#define D_9_19_A1 (2.063496160252593e-2)
#define D_9_19_B1 (4.896825191987370e-1)
#define D_9_19_C1 (D_9_19_B1)
#define D_9_19_W2 (2.334826230143263e-1 / 3.0)
#define D_9_19_A2 (1.258208170141290e-1)
#define D_9_19_B2 (4.370895914929355e-1)
#define D_9_19_C2 (D_9_19_B2)
#define D_9_19_W3 (2.389432167816273e-1 / 3.0)
#define D_9_19_A3 (6.235929287619356e-1)
#define D_9_19_B3 (1.882035356190322e-1)
#define D_9_19_C3 (D_9_19_B3)
#define D_9_19_W4 (7.673302697609430e-2 / 3.0)
#define D_9_19_A4 (9.105409732110941e-1)
#define D_9_19_B4 (4.472951339445297e-2)
#define D_9_19_C4 (D_9_19_B4)
#define D_9_19_W5 (2.597012362637364e-1 / 6.0)
#define D_9_19_A5 (3.683841205473626e-2)
#define D_9_19_B5 (7.411985987844980e-1)
#define D_9_19_C5 (2.219629891607657e-1)

// Tables of the rules, private constants of the class

// Degree 1, 1 point: the centroid
static const double CRT1_U[] = {1.0 / 3.0};
static const double CRT1_V[] = {1.0 / 3.0};
static const double CRT1_T[] = {0.0};
static const double CRT1_W[] = {1.0};
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT1(
    "triangles degree 1, 1 positions",
    1,
    1,
    CRT1_U, CRT1_V, CRT1_T, CRT1_W);

// Degree 2, 3 positions [HAMM1956], [STRO1971] p. 307 (T2:2-1)
static const double CRT2_U[] = {1.0 / 6.0, 1.0 / 6.0, 2.0 / 3.0};
static const double CRT2_V[] = {1.0 / 6.0, 2.0 / 3.0, 1.0 / 6.0};
static const double CRT2_T[] = {0.0, 0.0, 0.0};
static const double CRT2_W[] = {1.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0};
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT2(
    "triangles degree 2, 3 positions",
    2,
    3,
    CRT2_U, CRT2_V, CRT2_T, CRT2_W);

// Degree 3, 4 positions, one negative weight [HAMM1956], [STRO1971] p. 308 (T2:3-1)
static const double CRT3_U[] = {1.0 / 3.0, 0.2, 0.2, 0.6};
static const double CRT3_V[] = {1.0 / 3.0, 0.2, 0.6, 0.2};
static const double CRT3_T[] = {0.0, 0.0, 0.0, 0.0};
static const double CRT3_W[] = {-9.0 / 16.0, 25.0 / 48.0, 25.0 / 48.0, 25.0 / 48.0};
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT3(
    "triangles degree 3, 4 positions",
    3,
    4,
    CRT3_U, CRT3_V, CRT3_T, CRT3_W);

// Degree 4, 6 positions [LYNE1975]
static const double CRT4_U[] = {D_4_6_A1, D_4_6_B1, D_4_6_C1, D_4_6_A2, D_4_6_B2, D_4_6_C2};
static const double CRT4_V[] = {D_4_6_B1, D_4_6_C1, D_4_6_A1, D_4_6_B2, D_4_6_C2, D_4_6_A2};
static const double CRT4_T[] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
static const double CRT4_W[] = {D_4_6_W1, D_4_6_W1, D_4_6_W1, D_4_6_W2, D_4_6_W2, D_4_6_W2};
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT4(
    "triangles degree 4, 6 positions",
    4,
    6,
    CRT4_U, CRT4_V, CRT4_T, CRT4_W);

// Degree 5, 7 positions [RADO1948], [STRO1971] p. 314 (T2:5-1)
static const double CRT5_U[] = {D_5_7_T, D_5_7_R, D_5_7_R, D_5_7_S, D_5_7_U, D_5_7_U, D_5_7_V};
static const double CRT5_V[] = {D_5_7_T, D_5_7_R, D_5_7_S, D_5_7_R, D_5_7_U, D_5_7_V, D_5_7_U};
static const double CRT5_T[] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
static const double CRT5_W[] = {D_5_7_A, D_5_7_B, D_5_7_B, D_5_7_B, D_5_7_C, D_5_7_C, D_5_7_C};
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT5(
    "triangles degree 5, 7 positions",
    5,
    7,
    CRT5_U, CRT5_V, CRT5_T, CRT5_W);

// Degree 7, 12 positions [GATE1988]
static const double CRT7_U[] = {D_7_12_A1, D_7_12_B1, D_7_12_C1, D_7_12_A2, D_7_12_B2, D_7_12_C2,
    D_7_12_A3, D_7_12_B3, D_7_12_C3, D_7_12_A4, D_7_12_B4, D_7_12_C4};
static const double CRT7_V[] = {D_7_12_B1, D_7_12_C1, D_7_12_A1, D_7_12_B2, D_7_12_C2, D_7_12_A2,
    D_7_12_B3, D_7_12_C3, D_7_12_A3, D_7_12_B4, D_7_12_C4, D_7_12_A4};
static const double CRT7_T[] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
    0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
static const double CRT7_W[] = {D_7_12_W1, D_7_12_W1, D_7_12_W1, D_7_12_W2, D_7_12_W2, D_7_12_W2,
    D_7_12_W3, D_7_12_W3, D_7_12_W3, D_7_12_W4, D_7_12_W4, D_7_12_W4};
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT7(
    "triangles degree 7, 12 positions",
    7,
    12,
    CRT7_U, CRT7_V, CRT7_T, CRT7_W);

// Degree 8, 16 positions [LYNE1975]
static const double CRT8_U[] = {D_8_16_A0,
    D_8_16_A1, D_8_16_B1, D_8_16_C1,
    D_8_16_A2, D_8_16_B2, D_8_16_C2,
    D_8_16_A3, D_8_16_B3, D_8_16_C3,
    D_8_16_A4, D_8_16_A4, D_8_16_B4, D_8_16_B4, D_8_16_C4, D_8_16_C4};
static const double CRT8_V[] = {D_8_16_B0,
    D_8_16_B1, D_8_16_C1, D_8_16_A1,
    D_8_16_B2, D_8_16_C2, D_8_16_A2,
    D_8_16_B3, D_8_16_C3, D_8_16_A3,
    D_8_16_B4, D_8_16_C4, D_8_16_C4, D_8_16_A4, D_8_16_A4, D_8_16_B4};
static const double CRT8_T[] = {0.0,
    0.0, 0.0, 0.0,
    0.0, 0.0, 0.0,
    0.0, 0.0, 0.0,
    0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
static const double CRT8_W[] = {D_8_16_W0,
    D_8_16_W1, D_8_16_W1, D_8_16_W1,
    D_8_16_W2, D_8_16_W2, D_8_16_W2,
    D_8_16_W3, D_8_16_W3, D_8_16_W3,
    D_8_16_W4, D_8_16_W4, D_8_16_W4, D_8_16_W4, D_8_16_W4, D_8_16_W4};
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT8(
    "triangles degree 8, 16 positions",
    8,
    16,
    CRT8_U, CRT8_V, CRT8_T, CRT8_W);

// Degree 9, 19 positions [LYNE1975]. No degree 9 rule over the triangle with
// the minimal number of 17 nodes is known [COOL1993]
static const double CRT9_U[] = {D_9_19_A0,
    D_9_19_A1, D_9_19_B1, D_9_19_C1,
    D_9_19_A2, D_9_19_B2, D_9_19_C2,
    D_9_19_A3, D_9_19_B3, D_9_19_C3,
    D_9_19_A4, D_9_19_B4, D_9_19_C4,
    D_9_19_A5, D_9_19_A5, D_9_19_B5,
    D_9_19_B5, D_9_19_C5, D_9_19_C5};
static const double CRT9_V[] = {D_9_19_B0,
    D_9_19_B1, D_9_19_C1, D_9_19_A1,
    D_9_19_B2, D_9_19_C2, D_9_19_A2,
    D_9_19_B3, D_9_19_C3, D_9_19_A3,
    D_9_19_B4, D_9_19_C4, D_9_19_A4,
    D_9_19_B5, D_9_19_C5, D_9_19_C5,
    D_9_19_A5, D_9_19_A5, D_9_19_B5};
static const double CRT9_T[] = {0.0,
    0.0, 0.0, 0.0,
    0.0, 0.0, 0.0,
    0.0, 0.0, 0.0,
    0.0, 0.0, 0.0,
    0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
static const double CRT9_W[] = {D_9_19_W0,
    D_9_19_W1, D_9_19_W1, D_9_19_W1,
    D_9_19_W2, D_9_19_W2, D_9_19_W2,
    D_9_19_W3, D_9_19_W3, D_9_19_W3,
    D_9_19_W4, D_9_19_W4, D_9_19_W4,
    D_9_19_W5, D_9_19_W5, D_9_19_W5,
    D_9_19_W5, D_9_19_W5, D_9_19_W5};
const TriangleCubatureRule::RuleTable TriangleCubatureRule::CRT9(
    "triangles degree 9, 19 positions",
    9,
    19,
    CRT9_U, CRT9_V, CRT9_T, CRT9_W);

#undef D_4_6_W1
#undef D_4_6_A1
#undef D_4_6_B1
#undef D_4_6_C1
#undef D_4_6_W2
#undef D_4_6_A2
#undef D_4_6_B2
#undef D_4_6_C2
#undef D_5_7_R
#undef D_5_7_S
#undef D_5_7_T
#undef D_5_7_U
#undef D_5_7_V
#undef D_5_7_A
#undef D_5_7_B
#undef D_5_7_C
#undef D_7_12_W1
#undef D_7_12_A1
#undef D_7_12_B1
#undef D_7_12_C1
#undef D_7_12_W2
#undef D_7_12_A2
#undef D_7_12_B2
#undef D_7_12_C2
#undef D_7_12_W3
#undef D_7_12_A3
#undef D_7_12_B3
#undef D_7_12_C3
#undef D_7_12_W4
#undef D_7_12_A4
#undef D_7_12_B4
#undef D_7_12_C4
#undef D_8_16_W0
#undef D_8_16_A0
#undef D_8_16_B0
#undef D_8_16_W1
#undef D_8_16_A1
#undef D_8_16_B1
#undef D_8_16_C1
#undef D_8_16_W2
#undef D_8_16_A2
#undef D_8_16_B2
#undef D_8_16_C2
#undef D_8_16_W3
#undef D_8_16_A3
#undef D_8_16_B3
#undef D_8_16_C3
#undef D_8_16_W4
#undef D_8_16_A4
#undef D_8_16_B4
#undef D_8_16_C4
#undef D_9_19_W0
#undef D_9_19_A0
#undef D_9_19_B0
#undef D_9_19_W1
#undef D_9_19_A1
#undef D_9_19_B1
#undef D_9_19_C1
#undef D_9_19_W2
#undef D_9_19_A2
#undef D_9_19_B2
#undef D_9_19_C2
#undef D_9_19_W3
#undef D_9_19_A3
#undef D_9_19_B3
#undef D_9_19_C3
#undef D_9_19_W4
#undef D_9_19_A4
#undef D_9_19_B4
#undef D_9_19_C4
#undef D_9_19_W5
#undef D_9_19_A5
#undef D_9_19_B5
#undef D_9_19_C5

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
    // Turbo C++ 3.0 does not take String temporaries in conditional
    // expressions
    String familyName("non-product");
    if ( family == CubatureFamily::GAUSS_PRODUCT ) {
        familyName = "Gauss product";
    }
    Logger::reportMessage("TriangleCubatureRule", Logger::FATAL_ERROR, "TriangleCubatureRule",
        String("No triangle rule of degree ") + String::valueOf((int)degree) + " in the " + familyName + " family");
    return CRT1;
}

/**
The tables are over the standard triangle already: the rule is used as tabulated
*/
TriangleCubatureRule::TriangleCubatureRule(CubatureDegree degree, CubatureFamily family): CubatureRule() {
    setNodes(selectTable(degree, family));
}

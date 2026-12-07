/**
Good cubature rules of degree <= 9 for quadrilaterals, after Philippe Bekaert,
K. U. Leuven, September 5 1995 (RenderPark).
*/

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.h"

// Constants of the tables (static constexpr members in the cpp port, see the
// class comment)
#define D_2_3_W (4.0 / 3.0)
#define D_2_3_U (0.81649658092772603272)
#define D_2_3_C (-0.5)
#define D_2_3_S (0.86602540378443864676)
#define D_3_4_U (0.81649658092772603272)
#define D_3_4_G_U (0.57735026918962576450)
#define D_5_7_W1 (8.0 / 7.0)
#define D_5_7_W2 (5.0 / 9.0)
#define D_5_7_W3 (20.0 / 63.0)
#define D_5_7_R (0.96609178307929588492)
#define D_5_7_S (0.57735026918962573106)
#define D_5_7_T (0.77459666924148340428)
#define D_5_9_X0 (0.0)
#define D_5_9_W0 (8.0 / 9.0)
#define D_5_9_X1 (0.7745966692414834)
#define D_5_9_W1 (5.0 / 9.0)
#define D_7_12_R (0.92582009977255141919)
#define D_7_12_S (0.38055443320831561227)
#define D_7_12_T (0.80597978291859884159)
#define D_7_12_W1 (0.24197530864197530631)
#define D_7_12_W2 (0.52059291666739448967)
#define D_7_12_W3 (0.23743177469063023177)
#define D_7_16_X1 (0.86113631159405257522)
#define D_7_16_X2 (0.33998104358485626480)
#define D_7_16_W1 (0.34785484513745385737)
#define D_7_16_W2 (0.65214515486254614263)
#define D_9_17_B1 (0.96884996636197772072)
#define D_9_17_B2 (0.75027709997890053354)
#define D_9_17_B3 (0.52373582021442933604)
#define D_9_17_B4 (0.07620832819261717318)
#define D_9_17_C1 (0.63068011973166885417)
#define D_9_17_C2 (0.92796164595956966740)
#define D_9_17_C3 (0.45333982113564719076)
#define D_9_17_C4 (0.85261572933366230775)
#define D_9_17_W0 (0.52674897119341563786)
#define D_9_17_W1 (0.08887937817019870697)
#define D_9_17_W2 (0.11209960212959648528)
#define D_9_17_W3 (0.39828243926207009528)
#define D_9_17_W4 (0.26905133763978080301)

// Tables of the rules, private constants of the class

// Degree 1, 1 point: the center
const QuadrilateralCubatureRule::RuleTable QuadrilateralCubatureRule::CRQ1 = {
    "quads degree 1, 1 point",
    1,
    1,
    {0.0},
    {0.0},
    {0.0},
    {4.0}
};

// Degree 2, 3 positions [STRO1971]
const QuadrilateralCubatureRule::RuleTable QuadrilateralCubatureRule::CRQ2 = {
    "quads degree 2, 3 positions",
    2,
    3,
    {D_2_3_U, D_2_3_U * D_2_3_C, D_2_3_U * D_2_3_C},
    {0.0, D_2_3_U * D_2_3_S, -D_2_3_U * D_2_3_S},
    {0.0, 0.0, 0.0},
    {D_2_3_W, D_2_3_W, D_2_3_W}
};

// Degree 3, 4 positions [DAVI1984] p. 367
const QuadrilateralCubatureRule::RuleTable QuadrilateralCubatureRule::CRQ3 = {
    "quads degree 3, 4 positions",
    3,
    4,
    {D_3_4_U, 0.0, -D_3_4_U, 0.0},
    {0.0, D_3_4_U, 0.0, -D_3_4_U},
    {0.0, 0.0, 0.0, 0.0},
    {1.0, 1.0, 1.0, 1.0}
};

// Degree 3, 4 positions, product Gauss-Legendre formula [GAUS1815], [STRO1971]:
// nodes +-sqrt(1/3) on each axis
const QuadrilateralCubatureRule::RuleTable QuadrilateralCubatureRule::CRQ3_PRODUCT = {
    "quads degree 3, 4 positions, product Gauss formula",
    3,
    4,
    {D_3_4_G_U, D_3_4_G_U, -D_3_4_G_U, -D_3_4_G_U}, // 1st coord. of abscissa
    {D_3_4_G_U, -D_3_4_G_U, D_3_4_G_U, -D_3_4_G_U}, // 2nd coord. of abscissa
    {0.0, 0.0, 0.0, 0.0}, // 3rd coord. of abscissa
    {1.0, 1.0, 1.0, 1.0} // Weights
};

// Degree 4, 6 positions [WISS1986]. The paper gives another similar rule; this
// one was chosen because its nodes seem nicer located. The same rule is in
// [SCHM1978]
const QuadrilateralCubatureRule::RuleTable QuadrilateralCubatureRule::CRQ4 = {
    "quads degree 4, 6 positions",
    4,
    6,
    {0.0, 0.0, 0.774596669241483, -0.774596669241483, 0.774596669241483, -0.774596669241483},
    {-0.356822089773090, 0.934172358962716, 0.390885162530071, 0.390885162530071, -0.852765377881771, -0.852765377881771},
    {0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
    {1.286412084888852, 0.491365692888926, 0.761883709085613, 0.761883709085613, 0.349227402025498, 0.349227402025498}
};

// Degree 5, 7 positions, Radon's rule [RADO1948], see [STRO1971]
const QuadrilateralCubatureRule::RuleTable QuadrilateralCubatureRule::CRQ5 = {
    "quads degree 5, 7 positions, Radon's rule",
    5,
    7,
    {0.0, D_5_7_S, D_5_7_S, -D_5_7_S, -D_5_7_S, D_5_7_R, -D_5_7_R},
    {0.0, D_5_7_T, -D_5_7_T, D_5_7_T, -D_5_7_T, 0.0, 0.0},
    {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
    {D_5_7_W1, D_5_7_W2, D_5_7_W2, D_5_7_W2, D_5_7_W2, D_5_7_W3, D_5_7_W3}
};

// Degree 5, 9 positions, product Gauss-Legendre rule [GAUS1815], [STRO1971]
const QuadrilateralCubatureRule::RuleTable QuadrilateralCubatureRule::CRQ5_PRODUCT = {
    "quads degree 5, 9 positions product Gauss rule",
    5,
    9,
    {-D_5_9_X1, -D_5_9_X1, -D_5_9_X1, D_5_9_X0, D_5_9_X0, D_5_9_X0, D_5_9_X1, D_5_9_X1, D_5_9_X1},
    {-D_5_9_X1, D_5_9_X0, D_5_9_X1, -D_5_9_X1, D_5_9_X0, D_5_9_X1, -D_5_9_X1, D_5_9_X0, D_5_9_X1},
    {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
    {D_5_9_W1 * D_5_9_W1, D_5_9_W1 * D_5_9_W0, D_5_9_W1 * D_5_9_W1, D_5_9_W0 * D_5_9_W1,
     D_5_9_W0 * D_5_9_W0, D_5_9_W0 * D_5_9_W1, D_5_9_W1 * D_5_9_W1, D_5_9_W1 * D_5_9_W0, D_5_9_W1 * D_5_9_W1}
};

// Degree 6, 10 positions [WISS1986]. The paper gives two formulae of this type
// and [SCHM1978] another one; this one has the nicest weights
const QuadrilateralCubatureRule::RuleTable QuadrilateralCubatureRule::CRQ6 = {
    "quads degree 6, 10 positions",
    6,
    10,
    {0.0, 0.0, 0.863742826346154, -0.863742826346154,
     0.518690521392592, -0.518690521392592, 0.933972544972849, -0.933972544972849,
     0.608977536016356, -0.608977536016356},
    {0.869833375250059, -0.479406351612111, 0.802837516207657, 0.802837516207657,
     0.262143665508058, 0.262143665508058, -0.363096583148066, -0.363096583148066,
     -0.896608632762453, -0.896608632762453},
    {0.0, 0.0, 0.0, 0.0,
     0.0, 0.0, 0.0, 0.0,
     0.0, 0.0},
    {0.392750590964348, 0.754762881242610, 0.206166050588279, 0.206166050588279,
     0.689992138489864, 0.689992138489864, 0.260517488732317, 0.260517488732317,
     0.269567586086061, 0.269567586086061}
};

// Degree 7, 12 positions [STRO1971], one of many similar rules [COOL1993].
// [MOLL1976] generalizes it, and [HAEG1977] may be a nice alternative; other
// formulas have less symmetry
const QuadrilateralCubatureRule::RuleTable QuadrilateralCubatureRule::CRQ7 = {
    "quads degree 7, 12 positions",
    7,
    12,
    {D_7_12_R, -D_7_12_R, 0.0, 0.0, D_7_12_S, D_7_12_S, -D_7_12_S, -D_7_12_S, D_7_12_T, D_7_12_T, -D_7_12_T, -D_7_12_T},
    {0.0, 0.0, D_7_12_R, -D_7_12_R, D_7_12_S, -D_7_12_S, D_7_12_S, -D_7_12_S, D_7_12_T, -D_7_12_T, D_7_12_T, -D_7_12_T},
    {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
    {D_7_12_W1, D_7_12_W1, D_7_12_W1, D_7_12_W1,
     D_7_12_W2, D_7_12_W2, D_7_12_W2, D_7_12_W2,
     D_7_12_W3, D_7_12_W3, D_7_12_W3, D_7_12_W3}
};

// Degree 7, 16 positions, product Gauss-Legendre rule [GAUS1815], [STRO1971]
const QuadrilateralCubatureRule::RuleTable QuadrilateralCubatureRule::CRQ7_PRODUCT = {
    "quads degree 7, 16 positions product Gauss rule",
    7,
    16,
    {-D_7_16_X1, -D_7_16_X1, -D_7_16_X1, -D_7_16_X1, -D_7_16_X2, -D_7_16_X2, -D_7_16_X2, -D_7_16_X2,
     D_7_16_X2, D_7_16_X2, D_7_16_X2, D_7_16_X2, D_7_16_X1, D_7_16_X1, D_7_16_X1, D_7_16_X1},
    {-D_7_16_X1, -D_7_16_X2, D_7_16_X2, D_7_16_X1, -D_7_16_X1, -D_7_16_X2, D_7_16_X2, D_7_16_X1,
     -D_7_16_X1, -D_7_16_X2, D_7_16_X2, D_7_16_X1, -D_7_16_X1, -D_7_16_X2, D_7_16_X2, D_7_16_X1},
    {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
    {D_7_16_W1 * D_7_16_W1, D_7_16_W1 * D_7_16_W2, D_7_16_W1 * D_7_16_W2, D_7_16_W1 * D_7_16_W1,
     D_7_16_W2 * D_7_16_W1, D_7_16_W2 * D_7_16_W2, D_7_16_W2 * D_7_16_W2, D_7_16_W2 * D_7_16_W1,
     D_7_16_W2 * D_7_16_W1, D_7_16_W2 * D_7_16_W2, D_7_16_W2 * D_7_16_W2, D_7_16_W2 * D_7_16_W1,
     D_7_16_W1 * D_7_16_W1, D_7_16_W1 * D_7_16_W2, D_7_16_W1 * D_7_16_W2, D_7_16_W1 * D_7_16_W1}
};

// Degree 8, 16 positions [WISS1986], formula 8-2 on p. 684, chosen for its
// weights and nodes. The minimal number of nodes is 15, but the one known rule
// with 15 nodes has nodes outside the square [COOL1993], which is not
// acceptable here. The degree 9 rule has only one node more
const QuadrilateralCubatureRule::RuleTable QuadrilateralCubatureRule::CRQ8 = {
    "quads degree 8, 16 positions",
    8,
    16,
    {0.0, 0.0, 0.952509466071562, -0.952509466071562,
     0.532327454074206, -0.532327454074206, 0.684736297951735, -0.684736297951735,
     0.233143240801405, -0.233143240801405, 0.927683319306117, -0.927683319306117,
     0.453120687403749, -0.453120687403749, 0.837503640422812, -0.837503640422812},
    {0.659560131960342, -0.949142923043125, 0.765051819557684, 0.765051819557684,
     0.936975981088416, 0.936975981088416, 0.333656717735747, 0.333656717735747,
     -0.079583272377397, -0.079583272377397, -0.272240080612534, -0.272240080612534,
     -0.613735353398028, -0.613735353398028, -0.888477650535971, -0.888477650535971},
    {0.0, 0.0, 0.0, 0.0,
     0.0, 0.0, 0.0, 0.0,
     0.0, 0.0, 0.0, 0.0,
     0.0, 0.0, 0.0, 0.0},
    {0.450276776305590, 0.166570426777813, 0.098869459933431, 0.098869459933431,
     0.153696747140812, 0.153696747140812, 0.396686976072903, 0.396686976072903,
     0.352014367945695, 0.352014367945695, 0.189589054577798, 0.189589054577798,
     0.375101001147587, 0.375101001147587, 0.125618791640072, 0.125618791640072}
};

// Degree 9, 17 positions [MOLL1976]
const QuadrilateralCubatureRule::RuleTable QuadrilateralCubatureRule::CRQ9 = {
    "quads degree 9, 17 positions",
    9,
    17,
    {0.0,
     D_9_17_B1, -D_9_17_B1, -D_9_17_C1, D_9_17_C1,
     D_9_17_B2, -D_9_17_B2, -D_9_17_C2, D_9_17_C2,
     D_9_17_B3, -D_9_17_B3, -D_9_17_C3, D_9_17_C3,
     D_9_17_B4, -D_9_17_B4, -D_9_17_C4, D_9_17_C4},
    {0.0,
     D_9_17_C1, -D_9_17_C1, D_9_17_B1, -D_9_17_B1,
     D_9_17_C2, -D_9_17_C2, D_9_17_B2, -D_9_17_B2,
     D_9_17_C3, -D_9_17_C3, D_9_17_B3, -D_9_17_B3,
     D_9_17_C4, -D_9_17_C4, D_9_17_B4, -D_9_17_B4},
    {0.0,
     0.0, 0.0, 0.0, 0.0,
     0.0, 0.0, 0.0, 0.0,
     0.0, 0.0, 0.0, 0.0,
     0.0, 0.0, 0.0, 0.0},
    {D_9_17_W0,
     D_9_17_W1, D_9_17_W1, D_9_17_W1, D_9_17_W1,
     D_9_17_W2, D_9_17_W2, D_9_17_W2, D_9_17_W2,
     D_9_17_W3, D_9_17_W3, D_9_17_W3, D_9_17_W3,
     D_9_17_W4, D_9_17_W4, D_9_17_W4, D_9_17_W4}
};

#undef D_2_3_W
#undef D_2_3_U
#undef D_2_3_C
#undef D_2_3_S
#undef D_3_4_U
#undef D_3_4_G_U
#undef D_5_7_W1
#undef D_5_7_W2
#undef D_5_7_W3
#undef D_5_7_R
#undef D_5_7_S
#undef D_5_7_T
#undef D_5_9_X0
#undef D_5_9_W0
#undef D_5_9_X1
#undef D_5_9_W1
#undef D_7_12_R
#undef D_7_12_S
#undef D_7_12_T
#undef D_7_12_W1
#undef D_7_12_W2
#undef D_7_12_W3
#undef D_7_16_X1
#undef D_7_16_X2
#undef D_7_16_W1
#undef D_7_16_W2
#undef D_9_17_B1
#undef D_9_17_B2
#undef D_9_17_B3
#undef D_9_17_B4
#undef D_9_17_C1
#undef D_9_17_C2
#undef D_9_17_C3
#undef D_9_17_C4
#undef D_9_17_W0
#undef D_9_17_W1
#undef D_9_17_W2
#undef D_9_17_W3
#undef D_9_17_W4

const QuadrilateralCubatureRule::RuleTable &
QuadrilateralCubatureRule::selectTable(CubatureDegree degree, CubatureFamily family) const {
    if ( family == CubatureFamily::GAUSS_PRODUCT ) {
        switch ( degree ) {
            case CubatureDegree::DEGREE_3:
                return CRQ3_PRODUCT;
            case CubatureDegree::DEGREE_5:
                return CRQ5_PRODUCT;
            case CubatureDegree::DEGREE_7:
                return CRQ7_PRODUCT;
            default:
                break;
        }
    } else {
        switch ( degree ) {
            case CubatureDegree::DEGREE_1:
                return CRQ1;
            case CubatureDegree::DEGREE_2:
                return CRQ2;
            case CubatureDegree::DEGREE_3:
                return CRQ3;
            case CubatureDegree::DEGREE_4:
                return CRQ4;
            case CubatureDegree::DEGREE_5:
                return CRQ5;
            case CubatureDegree::DEGREE_6:
                return CRQ6;
            case CubatureDegree::DEGREE_7:
                return CRQ7;
            case CubatureDegree::DEGREE_8:
                return CRQ8;
            case CubatureDegree::DEGREE_9:
                return CRQ9;
        }
    }
    // Turbo C++ 3.0 does not take String temporaries in conditional
    // expressions
    String familyName("non-product");
    if ( family == CubatureFamily::GAUSS_PRODUCT ) {
        familyName = "Gauss product";
    }
    Logger::reportMessage("QuadrilateralCubatureRule", Logger::FATAL_ERROR, "QuadrilateralCubatureRule",
        String("No quadrilateral rule of degree ") + String::valueOf((int)degree) + " in the " + familyName + " family");
    return CRQ1;
}

/**
Maps the rule over [-1, 1]^2 to [0, 1]^2: x -> (x + 1) / 2 on both axes, and
the weights divided by the area ratio 4
*/
QuadrilateralCubatureRule::QuadrilateralCubatureRule(CubatureDegree degree, CubatureFamily family): CubatureRule() {
    RuleTable rule = selectTable(degree, family);
    int k;
    for ( k = 0; k < rule.numberOfNodes; k++ ) {
        rule.nodeU[k] = (rule.nodeU[k] + 1.0) / 2.0;
        rule.nodeV[k] = (rule.nodeV[k] + 1.0) / 2.0;
        rule.weights[k] = rule.weights[k] / 4.0;
    }
    setNodes(rule);
}

//= References:                                                             =
//= [HAMM1956] Hammer, Preston C., Marlowe, O. J. and Stroud, Arthur H.     =
//=     "Numerical integration over simplexes and cones". Mathematical      =
//=     Tables and Other Aids to Computation 10(55), 1956, pp. 130-137.     =
//= [RADO1948] Radon, Johann. "Zur mechanischen Kubatur". Monatshefte fur   =
//=     Mathematik 52(4), 1948, pp. 286-300.                                =
//= [STRO1971] Stroud, Arthur H. "Approximate Calculation of Multiple       =
//=     Integrals". Prentice-Hall, 1971.                                    =
//= [LYNE1975] Lyness, James N. and Jespersen, Dennis. "Moderate Degree     =
//=     Symmetric Quadrature Rules for the Triangle". Journal of the        =
//=     Institute of Mathematics and its Applications 15(1), 1975, pp.      =
//=     19-32.                                                              =
//= [GATE1988] Gatermann, Karin. "The construction of symmetric cubature    =
//=     formulas for the square and the triangle". Computing 40(3), 1988,   =
//=     pp. 229-240.                                                        =
//= [COOL1993] Cools, Ronald and Rabinowitz, Philip. "Monomial cubature     =
//=     rules since Stroud: a compilation". Journal of Computational and    =
//=     Applied Mathematics 48(3), 1993, pp. 309-326.                       =

package vsdk.toolkit.numericalAnalysis.cubatureRules;

import vsdk.toolkit.common.logging.Logger;

/**
Symmetric cubature rules of degree 1 to 9 over the standard triangle
(0, 0), (1, 0), (0, 1), in barycentric-like (u, v) coordinates with u, v >= 0
and u + v <= 1. Weights sum to 1 (mean value over the triangle).

There is no degree 6 rule, and no product rule over the triangle. A
NON_PRODUCT request of degree 6 gives the degree 7 rule. A GAUSS_PRODUCT
request of degree 3, 5 or 7 gives the non-product rule of degree 5, 7 or 9,
so a Galerkin solver that asks for product rules on quadrilaterals still
gets a rule on triangles; any other GAUSS_PRODUCT degree is a fatal error.
getDegree() gives the degree of the rule actually built.

Good cubature rules of degree <= 9 for triangles, after Philippe Bekaert,
K. U. Leuven, September 5 1995 (RenderPark).
*/
public class TriangleCubatureRule extends CubatureRule
{
    private static final double D_4_6_W1 = 3.298552309659655e-1 / 3.0;
    private static final double D_4_6_A1 = 8.168475729804585e-1;
    private static final double D_4_6_B1 = 9.157621350977073e-2;
    private static final double D_4_6_C1 = D_4_6_B1;
    private static final double D_4_6_W2 = 6.701447690340345e-1 / 3.0;
    private static final double D_4_6_A2 = 1.081030181680702e-1;
    private static final double D_4_6_B2 = 4.459484909159649e-1;
    private static final double D_4_6_C2 = D_4_6_B2;
    private static final double D_5_7_R = 0.1012865073234563;
    private static final double D_5_7_S = 0.7974269853530873;
    private static final double D_5_7_T = 1.0 / 3.0;
    private static final double D_5_7_U = 0.4701420641051151;
    private static final double D_5_7_V = 0.05971587178976981;
    private static final double D_5_7_A = 0.225;
    private static final double D_5_7_B = 0.1259391805448271;
    private static final double D_5_7_C = 0.1323941527885062;
    private static final double D_7_12_W1 = 0.2651702815743450e-1 * 2.0;
    private static final double D_7_12_A1 = 0.6238226509439084e-1;
    private static final double D_7_12_B1 = 0.6751786707392436e-1;
    private static final double D_7_12_C1 = 0.8700998678316848;
    private static final double D_7_12_W2 = 0.4388140871444811e-1 * 2.0;
    private static final double D_7_12_A2 = 0.5522545665692000e-1;
    private static final double D_7_12_B2 = 0.3215024938520156;
    private static final double D_7_12_C2 = 0.6232720494910644;
    private static final double D_7_12_W3 = 0.2877504278497528e-1 * 2.0;
    private static final double D_7_12_A3 = 0.3432430294509488e-1;
    private static final double D_7_12_B3 = 0.6609491961867980;
    private static final double D_7_12_C3 = 0.3047265008681072;
    private static final double D_7_12_W4 = 0.6749318700980879e-1 * 2.0;
    private static final double D_7_12_A4 = 0.5158423343536001;
    private static final double D_7_12_B4 = 0.2777161669764050;
    private static final double D_7_12_C4 = 0.2064414986699949;
    private static final double D_8_16_W0 = 1.443156076777862e-1;
    private static final double D_8_16_A0 = 3.333333333333333e-1;
    private static final double D_8_16_B0 = 3.333333333333333e-1;
    private static final double D_8_16_W1 = 2.852749028018549e-1 / 3.0;
    private static final double D_8_16_A1 = 8.141482341455413e-2;
    private static final double D_8_16_B1 = 4.592925882927229e-1;
    private static final double D_8_16_C1 = D_8_16_B1;
    private static final double D_8_16_W2 = 9.737549286959440e-2 / 3.0;
    private static final double D_8_16_A2 = 8.989055433659379e-1;
    private static final double D_8_16_B2 = 5.054722831703103e-2;
    private static final double D_8_16_C2 = D_8_16_B2;
    private static final double D_8_16_W3 = 3.096521116041552e-1 / 3.0;
    private static final double D_8_16_A3 = 6.588613844964797e-1;
    private static final double D_8_16_B3 = 1.705693077517601e-1;
    private static final double D_8_16_C3 = D_8_16_B3;
    private static final double D_8_16_W4 = 1.633818850466092e-1 / 6.0;
    private static final double D_8_16_A4 = 8.394777409957211e-3;
    private static final double D_8_16_B4 = 7.284923929554041e-1;
    private static final double D_8_16_C4 = 2.631128296346387e-1;
    private static final double D_9_19_W0 = 9.713579628279610e-2;
    private static final double D_9_19_A0 = 3.333333333333333e-1;
    private static final double D_9_19_B0 = 3.333333333333333e-1;
    private static final double D_9_19_W1 = 9.400410068141950e-2 / 3.0;
    private static final double D_9_19_A1 = 2.063496160252593e-2;
    private static final double D_9_19_B1 = 4.896825191987370e-1;
    private static final double D_9_19_C1 = D_9_19_B1;
    private static final double D_9_19_W2 = 2.334826230143263e-1 / 3.0;
    private static final double D_9_19_A2 = 1.258208170141290e-1;
    private static final double D_9_19_B2 = 4.370895914929355e-1;
    private static final double D_9_19_C2 = D_9_19_B2;
    private static final double D_9_19_W3 = 2.389432167816273e-1 / 3.0;
    private static final double D_9_19_A3 = 6.235929287619356e-1;
    private static final double D_9_19_B3 = 1.882035356190322e-1;
    private static final double D_9_19_C3 = D_9_19_B3;
    private static final double D_9_19_W4 = 7.673302697609430e-2 / 3.0;
    private static final double D_9_19_A4 = 9.105409732110941e-1;
    private static final double D_9_19_B4 = 4.472951339445297e-2;
    private static final double D_9_19_C4 = D_9_19_B4;
    private static final double D_9_19_W5 = 2.597012362637364e-1 / 6.0;
    private static final double D_9_19_A5 = 3.683841205473626e-2;
    private static final double D_9_19_B5 = 7.411985987844980e-1;
    private static final double D_9_19_C5 = 2.219629891607657e-1;

    // Tables of the rules, private constants of the class

    // Degree 1, 1 point: the centroid
    private static final RuleTable CRT1 = new RuleTable(
        "triangles degree 1, 1 positions",
        1,
        1,
        new double[] {1.0 / 3.0},
        new double[] {1.0 / 3.0},
        new double[] {0.0},
        new double[] {1.0}
    );

    // Degree 2, 3 positions [HAMM1956], [STRO1971] p. 307 (T2:2-1)
    private static final RuleTable CRT2 = new RuleTable(
        "triangles degree 2, 3 positions",
        2,
        3,
        new double[] {1.0 / 6.0, 1.0 / 6.0, 2.0 / 3.0},
        new double[] {1.0 / 6.0, 2.0 / 3.0, 1.0 / 6.0},
        new double[] {0.0, 0.0, 0.0},
        new double[] {1.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0}
    );

    // Degree 3, 4 positions, one negative weight [HAMM1956], [STRO1971] p. 308 (T2:3-1)
    private static final RuleTable CRT3 = new RuleTable(
        "triangles degree 3, 4 positions",
        3,
        4,
        new double[] {1.0 / 3.0, 0.2, 0.2, 0.6},
        new double[] {1.0 / 3.0, 0.2, 0.6, 0.2},
        new double[] {0.0, 0.0, 0.0, 0.0},
        new double[] {-9.0 / 16.0, 25.0 / 48.0, 25.0 / 48.0, 25.0 / 48.0}
    );

    // Degree 4, 6 positions [LYNE1975]
    private static final RuleTable CRT4 = new RuleTable(
        "triangles degree 4, 6 positions",
        4,
        6,
        new double[] {D_4_6_A1, D_4_6_B1, D_4_6_C1, D_4_6_A2, D_4_6_B2, D_4_6_C2},
        new double[] {D_4_6_B1, D_4_6_C1, D_4_6_A1, D_4_6_B2, D_4_6_C2, D_4_6_A2},
        new double[] {0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
        new double[] {D_4_6_W1, D_4_6_W1, D_4_6_W1, D_4_6_W2, D_4_6_W2, D_4_6_W2}
    );

    // Degree 5, 7 positions [RADO1948], [STRO1971] p. 314 (T2:5-1)
    private static final RuleTable CRT5 = new RuleTable(
        "triangles degree 5, 7 positions",
        5,
        7,
        new double[] {D_5_7_T, D_5_7_R, D_5_7_R, D_5_7_S, D_5_7_U, D_5_7_U, D_5_7_V},
        new double[] {D_5_7_T, D_5_7_R, D_5_7_S, D_5_7_R, D_5_7_U, D_5_7_V, D_5_7_U},
        new double[] {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
        new double[] {D_5_7_A, D_5_7_B, D_5_7_B, D_5_7_B, D_5_7_C, D_5_7_C, D_5_7_C}
    );

    // Degree 7, 12 positions [GATE1988]
    private static final RuleTable CRT7 = new RuleTable(
        "triangles degree 7, 12 positions",
        7,
        12,
        new double[] {D_7_12_A1, D_7_12_B1, D_7_12_C1, D_7_12_A2, D_7_12_B2, D_7_12_C2,
         D_7_12_A3, D_7_12_B3, D_7_12_C3, D_7_12_A4, D_7_12_B4, D_7_12_C4},
        new double[] {D_7_12_B1, D_7_12_C1, D_7_12_A1, D_7_12_B2, D_7_12_C2, D_7_12_A2,
         D_7_12_B3, D_7_12_C3, D_7_12_A3, D_7_12_B4, D_7_12_C4, D_7_12_A4},
        new double[] {0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
         0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
        new double[] {D_7_12_W1, D_7_12_W1, D_7_12_W1, D_7_12_W2, D_7_12_W2, D_7_12_W2,
         D_7_12_W3, D_7_12_W3, D_7_12_W3, D_7_12_W4, D_7_12_W4, D_7_12_W4}
    );

    // Degree 8, 16 positions [LYNE1975]
    private static final RuleTable CRT8 = new RuleTable(
        "triangles degree 8, 16 positions",
        8,
        16,
        new double[] {D_8_16_A0,
         D_8_16_A1, D_8_16_B1, D_8_16_C1,
         D_8_16_A2, D_8_16_B2, D_8_16_C2,
         D_8_16_A3, D_8_16_B3, D_8_16_C3,
         D_8_16_A4, D_8_16_A4, D_8_16_B4, D_8_16_B4, D_8_16_C4, D_8_16_C4},
        new double[] {D_8_16_B0,
         D_8_16_B1, D_8_16_C1, D_8_16_A1,
         D_8_16_B2, D_8_16_C2, D_8_16_A2,
         D_8_16_B3, D_8_16_C3, D_8_16_A3,
         D_8_16_B4, D_8_16_C4, D_8_16_C4, D_8_16_A4, D_8_16_A4, D_8_16_B4},
        new double[] {0.0,
         0.0, 0.0, 0.0,
         0.0, 0.0, 0.0,
         0.0, 0.0, 0.0,
         0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
        new double[] {D_8_16_W0,
         D_8_16_W1, D_8_16_W1, D_8_16_W1,
         D_8_16_W2, D_8_16_W2, D_8_16_W2,
         D_8_16_W3, D_8_16_W3, D_8_16_W3,
         D_8_16_W4, D_8_16_W4, D_8_16_W4, D_8_16_W4, D_8_16_W4, D_8_16_W4}
    );

    // Degree 9, 19 positions [LYNE1975]. No degree 9 rule over the triangle with
    // the minimal number of 17 nodes is known [COOL1993]
    private static final RuleTable CRT9 = new RuleTable(
        "triangles degree 9, 19 positions",
        9,
        19,
        new double[] {D_9_19_A0,
         D_9_19_A1, D_9_19_B1, D_9_19_C1,
         D_9_19_A2, D_9_19_B2, D_9_19_C2,
         D_9_19_A3, D_9_19_B3, D_9_19_C3,
         D_9_19_A4, D_9_19_B4, D_9_19_C4,
         D_9_19_A5, D_9_19_A5, D_9_19_B5,
         D_9_19_B5, D_9_19_C5, D_9_19_C5},
        new double[] {D_9_19_B0,
         D_9_19_B1, D_9_19_C1, D_9_19_A1,
         D_9_19_B2, D_9_19_C2, D_9_19_A2,
         D_9_19_B3, D_9_19_C3, D_9_19_A3,
         D_9_19_B4, D_9_19_C4, D_9_19_A4,
         D_9_19_B5, D_9_19_C5, D_9_19_C5,
         D_9_19_A5, D_9_19_A5, D_9_19_B5},
        new double[] {0.0,
         0.0, 0.0, 0.0,
         0.0, 0.0, 0.0,
         0.0, 0.0, 0.0,
         0.0, 0.0, 0.0,
         0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
        new double[] {D_9_19_W0,
         D_9_19_W1, D_9_19_W1, D_9_19_W1,
         D_9_19_W2, D_9_19_W2, D_9_19_W2,
         D_9_19_W3, D_9_19_W3, D_9_19_W3,
         D_9_19_W4, D_9_19_W4, D_9_19_W4,
         D_9_19_W5, D_9_19_W5, D_9_19_W5,
         D_9_19_W5, D_9_19_W5, D_9_19_W5}
    );

    /**
    The tables are over the standard triangle already: the rule is used as tabulated
    */
    public TriangleCubatureRule(CubatureDegree degree, CubatureFamily family)
    {
        super();
        setNodes(selectTable(degree, family));
    }

    /** The table of the rule of the given degree and family */
    private RuleTable selectTable(CubatureDegree degree, CubatureFamily family)
    {
        // A null degree stands for the cpp values outside the enumeration: no rule
        if ( degree != null && family == CubatureFamily.GAUSS_PRODUCT ) {
            // No product rules over the triangle: the non-product rule of degree + 2
            switch ( degree ) {
                case DEGREE_3:
                    return CRT5;
                case DEGREE_5:
                    return CRT7;
                case DEGREE_7:
                    return CRT9;
                default:
                    break;
            }
        }
        else if ( degree != null ) {
            switch ( degree ) {
                case DEGREE_1:
                    return CRT1;
                case DEGREE_2:
                    return CRT2;
                case DEGREE_3:
                    return CRT3;
                case DEGREE_4:
                    return CRT4;
                case DEGREE_5:
                    return CRT5;
                case DEGREE_6:
                case DEGREE_7:
                    // No degree 6 rule: the degree 7 rule
                    return CRT7;
                case DEGREE_8:
                    return CRT8;
                case DEGREE_9:
                    return CRT9;
            }
        }
        Logger.reportMessage(this, Logger.FATAL_ERROR, "TriangleCubatureRule",
            String.format("No triangle rule of degree %d in the %s family",
                degree == null ? null : degree.value(),
                family == CubatureFamily.GAUSS_PRODUCT ? "Gauss product" : "non-product"));
        return CRT1;
    }
}

//= References:                                                             =
//= [GAUS1815] Gauss, Carl Friedrich. "Methodus nova integralium valores per=
//=     approximationem inveniendi". Commentationes Societatis Regiae       =
//=     Scientiarum Gottingensis Recentiores 3, 1816 (presented 1814,       =
//=     printed 1815).                                                      =
//=     PDF: doc/references/[GAUS1815]_*.pdf                                =
//= [RADO1948] Radon, Johann. "Zur mechanischen Kubatur". Monatshefte fur   =
//=     Mathematik 52(4), 1948, pp. 286-300.                                =
//= [STRO1971] Stroud, Arthur H. "Approximate Calculation of Multiple       =
//=     Integrals". Prentice-Hall, 1971.                                    =
//= [MOLL1976] Moller, H. Michael. "Kubaturformeln mit minimaler            =
//=     Knotenzahl". Numerische Mathematik 25(2), 1976, pp. 185-200.        =
//=     PDF: doc/references/[MOLL1976]_*.pdf                                =
//= [HAEG1977] Haegemans, Ann and Piessens, Robert. "Construction of        =
//=     cubature formulas of degree seven and nine symmetric planar regions =
//=     using orthogonal polynomials". SIAM Journal on Numerical Analysis   =
//=     14(3), 1977, pp. 492-508.                                           =
//= [SCHM1978] Schmid, Hans Joachim. "On cubature formulae with a minimal   =
//=     number of knots". Numerische Mathematik 31(3), 1978, pp. 281-297.   =
//=     PDF: doc/references/[SCHM1978]_*.pdf                                =
//= [DAVI1984] Davis, Philip J. and Rabinowitz, Philip. "Methods of         =
//=     Numerical Integration", 2nd edition. Academic Press, 1984.          =
//= [WISS1986] Wissmann, Johannes W. and Becker, Thomas. "Partially         =
//=     Symmetric Cubature Formulas for Even Degrees of Exactness". SIAM    =
//=     Journal on Numerical Analysis 23(3), 1986, pp. 676-685.             =
//= [COOL1993] Cools, Ronald and Rabinowitz, Philip. "Monomial cubature     =
//=     rules since Stroud: a compilation". Journal of Computational and    =
//=     Applied Mathematics 48(3), 1993, pp. 309-326.                       =

package vsdk.toolkit.numericalAnalysis.cubatureRules;

import vsdk.toolkit.common.logging.Logger;

/**
Cubature rules over the unit square [0, 1]^2: NON_PRODUCT rules of degree 1
to 9 with few nodes, and GAUSS_PRODUCT (Gauss-Legendre) rules of degree 3, 5
and 7; any other GAUSS_PRODUCT degree is a fatal error. The rules are
tabulated over [-1, 1]^2, as in the literature, and mapped to [0, 1]^2 when
built; weights sum to 1 (mean value over the square).

Good cubature rules of degree <= 9 for quadrilaterals, after Philippe Bekaert,
K. U. Leuven, September 5 1995 (RenderPark).
*/
public class QuadrilateralCubatureRule extends CubatureRule
{
    private static final double D_2_3_W = 4.0 / 3.0;
    private static final double D_2_3_U = 0.81649658092772603272;
    private static final double D_2_3_C = -0.5;
    private static final double D_2_3_S = 0.86602540378443864676;
    private static final double D_3_4_U = 0.81649658092772603272;
    private static final double D_3_4_G_U = 0.57735026918962576450;
    private static final double D_5_7_W1 = 8.0 / 7.0;
    private static final double D_5_7_W2 = 5.0 / 9.0;
    private static final double D_5_7_W3 = 20.0 / 63.0;
    private static final double D_5_7_R = 0.96609178307929588492;
    private static final double D_5_7_S = 0.57735026918962573106;
    private static final double D_5_7_T = 0.77459666924148340428;
    private static final double D_5_9_X0 = 0.0;
    private static final double D_5_9_W0 = 8.0 / 9.0;
    private static final double D_5_9_X1 = 0.7745966692414834;
    private static final double D_5_9_W1 = 5.0 / 9.0;
    private static final double D_7_12_R = 0.92582009977255141919;
    private static final double D_7_12_S = 0.38055443320831561227;
    private static final double D_7_12_T = 0.80597978291859884159;
    private static final double D_7_12_W1 = 0.24197530864197530631;
    private static final double D_7_12_W2 = 0.52059291666739448967;
    private static final double D_7_12_W3 = 0.23743177469063023177;
    private static final double D_7_16_X1 = 0.86113631159405257522;
    private static final double D_7_16_X2 = 0.33998104358485626480;
    private static final double D_7_16_W1 = 0.34785484513745385737;
    private static final double D_7_16_W2 = 0.65214515486254614263;
    private static final double D_9_17_B1 = 0.96884996636197772072;
    private static final double D_9_17_B2 = 0.75027709997890053354;
    private static final double D_9_17_B3 = 0.52373582021442933604;
    private static final double D_9_17_B4 = 0.07620832819261717318;
    private static final double D_9_17_C1 = 0.63068011973166885417;
    private static final double D_9_17_C2 = 0.92796164595956966740;
    private static final double D_9_17_C3 = 0.45333982113564719076;
    private static final double D_9_17_C4 = 0.85261572933366230775;
    private static final double D_9_17_W0 = 0.52674897119341563786;
    private static final double D_9_17_W1 = 0.08887937817019870697;
    private static final double D_9_17_W2 = 0.11209960212959648528;
    private static final double D_9_17_W3 = 0.39828243926207009528;
    private static final double D_9_17_W4 = 0.26905133763978080301;

    // Tables of the rules, private constants of the class

    // Degree 1, 1 point: the center
    private static final RuleTable CRQ1 = new RuleTable(
        "quads degree 1, 1 point",
        1,
        1,
        new double[] {0.0},
        new double[] {0.0},
        new double[] {0.0},
        new double[] {4.0}
    );

    // Degree 2, 3 positions [STRO1971]
    private static final RuleTable CRQ2 = new RuleTable(
        "quads degree 2, 3 positions",
        2,
        3,
        new double[] {D_2_3_U, D_2_3_U * D_2_3_C, D_2_3_U * D_2_3_C},
        new double[] {0.0, D_2_3_U * D_2_3_S, -D_2_3_U * D_2_3_S},
        new double[] {0.0, 0.0, 0.0},
        new double[] {D_2_3_W, D_2_3_W, D_2_3_W}
    );

    // Degree 3, 4 positions [DAVI1984] p. 367
    private static final RuleTable CRQ3 = new RuleTable(
        "quads degree 3, 4 positions",
        3,
        4,
        new double[] {D_3_4_U, 0.0, -D_3_4_U, 0.0},
        new double[] {0.0, D_3_4_U, 0.0, -D_3_4_U},
        new double[] {0.0, 0.0, 0.0, 0.0},
        new double[] {1.0, 1.0, 1.0, 1.0}
    );

    // Degree 3, 4 positions, product Gauss-Legendre formula [GAUS1815], [STRO1971]:
    // nodes +-sqrt(1/3) on each axis
    private static final RuleTable CRQ3_PRODUCT = new RuleTable(
        "quads degree 3, 4 positions, product Gauss formula",
        3,
        4,
        new double[] {D_3_4_G_U, D_3_4_G_U, -D_3_4_G_U, -D_3_4_G_U}, // 1st coord. of abscissa
        new double[] {D_3_4_G_U, -D_3_4_G_U, D_3_4_G_U, -D_3_4_G_U}, // 2nd coord. of abscissa
        new double[] {0.0, 0.0, 0.0, 0.0}, // 3rd coord. of abscissa
        new double[] {1.0, 1.0, 1.0, 1.0} // Weights
    );

    // Degree 4, 6 positions [WISS1986]. The paper gives another similar rule; this
    // one was chosen because its nodes seem nicer located. The same rule is in
    // [SCHM1978]
    private static final RuleTable CRQ4 = new RuleTable(
        "quads degree 4, 6 positions",
        4,
        6,
        new double[] {0.0, 0.0, 0.774596669241483, -0.774596669241483, 0.774596669241483, -0.774596669241483},
        new double[] {-0.356822089773090, 0.934172358962716, 0.390885162530071, 0.390885162530071, -0.852765377881771, -0.852765377881771},
        new double[] {0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
        new double[] {1.286412084888852, 0.491365692888926, 0.761883709085613, 0.761883709085613, 0.349227402025498, 0.349227402025498}
    );

    // Degree 5, 7 positions, Radon's rule [RADO1948], see [STRO1971]
    private static final RuleTable CRQ5 = new RuleTable(
        "quads degree 5, 7 positions, Radon's rule",
        5,
        7,
        new double[] {0.0, D_5_7_S, D_5_7_S, -D_5_7_S, -D_5_7_S, D_5_7_R, -D_5_7_R},
        new double[] {0.0, D_5_7_T, -D_5_7_T, D_5_7_T, -D_5_7_T, 0.0, 0.0},
        new double[] {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
        new double[] {D_5_7_W1, D_5_7_W2, D_5_7_W2, D_5_7_W2, D_5_7_W2, D_5_7_W3, D_5_7_W3}
    );

    // Degree 5, 9 positions, product Gauss-Legendre rule [GAUS1815], [STRO1971]
    private static final RuleTable CRQ5_PRODUCT = new RuleTable(
        "quads degree 5, 9 positions product Gauss rule",
        5,
        9,
        new double[] {-D_5_9_X1, -D_5_9_X1, -D_5_9_X1, D_5_9_X0, D_5_9_X0, D_5_9_X0, D_5_9_X1, D_5_9_X1, D_5_9_X1},
        new double[] {-D_5_9_X1, D_5_9_X0, D_5_9_X1, -D_5_9_X1, D_5_9_X0, D_5_9_X1, -D_5_9_X1, D_5_9_X0, D_5_9_X1},
        new double[] {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
        new double[] {D_5_9_W1 * D_5_9_W1, D_5_9_W1 * D_5_9_W0, D_5_9_W1 * D_5_9_W1, D_5_9_W0 * D_5_9_W1,
         D_5_9_W0 * D_5_9_W0, D_5_9_W0 * D_5_9_W1, D_5_9_W1 * D_5_9_W1, D_5_9_W1 * D_5_9_W0, D_5_9_W1 * D_5_9_W1}
    );

    // Degree 6, 10 positions [WISS1986]. The paper gives two formulae of this type
    // and [SCHM1978] another one; this one has the nicest weights
    private static final RuleTable CRQ6 = new RuleTable(
        "quads degree 6, 10 positions",
        6,
        10,
        new double[] {0.0, 0.0, 0.863742826346154, -0.863742826346154,
         0.518690521392592, -0.518690521392592, 0.933972544972849, -0.933972544972849,
         0.608977536016356, -0.608977536016356},
        new double[] {0.869833375250059, -0.479406351612111, 0.802837516207657, 0.802837516207657,
         0.262143665508058, 0.262143665508058, -0.363096583148066, -0.363096583148066,
         -0.896608632762453, -0.896608632762453},
        new double[] {0.0, 0.0, 0.0, 0.0,
         0.0, 0.0, 0.0, 0.0,
         0.0, 0.0},
        new double[] {0.392750590964348, 0.754762881242610, 0.206166050588279, 0.206166050588279,
         0.689992138489864, 0.689992138489864, 0.260517488732317, 0.260517488732317,
         0.269567586086061, 0.269567586086061}
    );

    // Degree 7, 12 positions [STRO1971], one of many similar rules [COOL1993].
    // [MOLL1976] generalizes it, and [HAEG1977] may be a nice alternative; other
    // formulas have less symmetry
    private static final RuleTable CRQ7 = new RuleTable(
        "quads degree 7, 12 positions",
        7,
        12,
        new double[] {D_7_12_R, -D_7_12_R, 0.0, 0.0, D_7_12_S, D_7_12_S, -D_7_12_S, -D_7_12_S, D_7_12_T, D_7_12_T, -D_7_12_T, -D_7_12_T},
        new double[] {0.0, 0.0, D_7_12_R, -D_7_12_R, D_7_12_S, -D_7_12_S, D_7_12_S, -D_7_12_S, D_7_12_T, -D_7_12_T, D_7_12_T, -D_7_12_T},
        new double[] {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
        new double[] {D_7_12_W1, D_7_12_W1, D_7_12_W1, D_7_12_W1,
         D_7_12_W2, D_7_12_W2, D_7_12_W2, D_7_12_W2,
         D_7_12_W3, D_7_12_W3, D_7_12_W3, D_7_12_W3}
    );

    // Degree 7, 16 positions, product Gauss-Legendre rule [GAUS1815], [STRO1971]
    private static final RuleTable CRQ7_PRODUCT = new RuleTable(
        "quads degree 7, 16 positions product Gauss rule",
        7,
        16,
        new double[] {-D_7_16_X1, -D_7_16_X1, -D_7_16_X1, -D_7_16_X1, -D_7_16_X2, -D_7_16_X2, -D_7_16_X2, -D_7_16_X2,
         D_7_16_X2, D_7_16_X2, D_7_16_X2, D_7_16_X2, D_7_16_X1, D_7_16_X1, D_7_16_X1, D_7_16_X1},
        new double[] {-D_7_16_X1, -D_7_16_X2, D_7_16_X2, D_7_16_X1, -D_7_16_X1, -D_7_16_X2, D_7_16_X2, D_7_16_X1,
         -D_7_16_X1, -D_7_16_X2, D_7_16_X2, D_7_16_X1, -D_7_16_X1, -D_7_16_X2, D_7_16_X2, D_7_16_X1},
        new double[] {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0},
        new double[] {D_7_16_W1 * D_7_16_W1, D_7_16_W1 * D_7_16_W2, D_7_16_W1 * D_7_16_W2, D_7_16_W1 * D_7_16_W1,
         D_7_16_W2 * D_7_16_W1, D_7_16_W2 * D_7_16_W2, D_7_16_W2 * D_7_16_W2, D_7_16_W2 * D_7_16_W1,
         D_7_16_W2 * D_7_16_W1, D_7_16_W2 * D_7_16_W2, D_7_16_W2 * D_7_16_W2, D_7_16_W2 * D_7_16_W1,
         D_7_16_W1 * D_7_16_W1, D_7_16_W1 * D_7_16_W2, D_7_16_W1 * D_7_16_W2, D_7_16_W1 * D_7_16_W1}
    );

    // Degree 8, 16 positions [WISS1986], formula 8-2 on p. 684, chosen for its
    // weights and nodes. The minimal number of nodes is 15, but the one known rule
    // with 15 nodes has nodes outside the square [COOL1993], which is not
    // acceptable here. The degree 9 rule has only one node more
    private static final RuleTable CRQ8 = new RuleTable(
        "quads degree 8, 16 positions",
        8,
        16,
        new double[] {0.0, 0.0, 0.952509466071562, -0.952509466071562,
         0.532327454074206, -0.532327454074206, 0.684736297951735, -0.684736297951735,
         0.233143240801405, -0.233143240801405, 0.927683319306117, -0.927683319306117,
         0.453120687403749, -0.453120687403749, 0.837503640422812, -0.837503640422812},
        new double[] {0.659560131960342, -0.949142923043125, 0.765051819557684, 0.765051819557684,
         0.936975981088416, 0.936975981088416, 0.333656717735747, 0.333656717735747,
         -0.079583272377397, -0.079583272377397, -0.272240080612534, -0.272240080612534,
         -0.613735353398028, -0.613735353398028, -0.888477650535971, -0.888477650535971},
        new double[] {0.0, 0.0, 0.0, 0.0,
         0.0, 0.0, 0.0, 0.0,
         0.0, 0.0, 0.0, 0.0,
         0.0, 0.0, 0.0, 0.0},
        new double[] {0.450276776305590, 0.166570426777813, 0.098869459933431, 0.098869459933431,
         0.153696747140812, 0.153696747140812, 0.396686976072903, 0.396686976072903,
         0.352014367945695, 0.352014367945695, 0.189589054577798, 0.189589054577798,
         0.375101001147587, 0.375101001147587, 0.125618791640072, 0.125618791640072}
    );

    // Degree 9, 17 positions [MOLL1976]
    private static final RuleTable CRQ9 = new RuleTable(
        "quads degree 9, 17 positions",
        9,
        17,
        new double[] {0.0,
         D_9_17_B1, -D_9_17_B1, -D_9_17_C1, D_9_17_C1,
         D_9_17_B2, -D_9_17_B2, -D_9_17_C2, D_9_17_C2,
         D_9_17_B3, -D_9_17_B3, -D_9_17_C3, D_9_17_C3,
         D_9_17_B4, -D_9_17_B4, -D_9_17_C4, D_9_17_C4},
        new double[] {0.0,
         D_9_17_C1, -D_9_17_C1, D_9_17_B1, -D_9_17_B1,
         D_9_17_C2, -D_9_17_C2, D_9_17_B2, -D_9_17_B2,
         D_9_17_C3, -D_9_17_C3, D_9_17_B3, -D_9_17_B3,
         D_9_17_C4, -D_9_17_C4, D_9_17_B4, -D_9_17_B4},
        new double[] {0.0,
         0.0, 0.0, 0.0, 0.0,
         0.0, 0.0, 0.0, 0.0,
         0.0, 0.0, 0.0, 0.0,
         0.0, 0.0, 0.0, 0.0},
        new double[] {D_9_17_W0,
         D_9_17_W1, D_9_17_W1, D_9_17_W1, D_9_17_W1,
         D_9_17_W2, D_9_17_W2, D_9_17_W2, D_9_17_W2,
         D_9_17_W3, D_9_17_W3, D_9_17_W3, D_9_17_W3,
         D_9_17_W4, D_9_17_W4, D_9_17_W4, D_9_17_W4}
    );

    /**
    Maps the rule over [-1, 1]^2 to [0, 1]^2: x -> (x + 1) / 2 on both axes, and
    the weights divided by the area ratio 4
    */
    public QuadrilateralCubatureRule(CubatureDegree degree, CubatureFamily family)
    {
        super();
        final RuleTable table = selectTable(degree, family);
        final int numberOfNodes = table.getNumberOfNodes();
        final double[] u = new double[numberOfNodes];
        final double[] v = new double[numberOfNodes];
        final double[] t = new double[numberOfNodes];
        final double[] w = new double[numberOfNodes];
        for ( int k = 0; k < numberOfNodes; k++ ) {
            u[k] = (table.getU(k) + 1.0) / 2.0;
            v[k] = (table.getV(k) + 1.0) / 2.0;
            t[k] = table.getT(k);
            w[k] = table.getWeight(k) / 4.0;
        }
        setNodes(new RuleTable(table.getDescription(), table.getDegree(), numberOfNodes, u, v, t, w));
    }

    /** The table of the rule of the given degree and family */
    private RuleTable selectTable(CubatureDegree degree, CubatureFamily family)
    {
        // A null degree stands for the cpp values outside the enumeration: no rule
        if ( degree != null && family == CubatureFamily.GAUSS_PRODUCT ) {
            switch ( degree ) {
                case DEGREE_3:
                    return CRQ3_PRODUCT;
                case DEGREE_5:
                    return CRQ5_PRODUCT;
                case DEGREE_7:
                    return CRQ7_PRODUCT;
                default:
                    break;
            }
        }
        else if ( degree != null ) {
            switch ( degree ) {
                case DEGREE_1:
                    return CRQ1;
                case DEGREE_2:
                    return CRQ2;
                case DEGREE_3:
                    return CRQ3;
                case DEGREE_4:
                    return CRQ4;
                case DEGREE_5:
                    return CRQ5;
                case DEGREE_6:
                    return CRQ6;
                case DEGREE_7:
                    return CRQ7;
                case DEGREE_8:
                    return CRQ8;
                case DEGREE_9:
                    return CRQ9;
            }
        }
        Logger.reportMessage(this, Logger.FATAL_ERROR, "QuadrilateralCubatureRule",
            String.format("No quadrilateral rule of degree %d in the %s family",
                degree == null ? null : degree.value(),
                family == CubatureFamily.GAUSS_PRODUCT ? "Gauss product" : "non-product"));
        return CRQ1;
    }
}

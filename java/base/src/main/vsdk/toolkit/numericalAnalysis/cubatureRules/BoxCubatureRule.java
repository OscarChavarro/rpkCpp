//= References:                                                             =
//= [GAUS1815] Gauss, Carl Friedrich. "Methodus nova integralium valores per=
//=     approximationem inveniendi". Commentationes Societatis Regiae       =
//=     Scientiarum Gottingensis Recentiores 3, 1816 (presented 1814,       =
//=     printed 1815).                                                      =
//=     PDF: doc/references/[GAUS1815]_*.pdf                                =
//= [STRO1971] Stroud, Arthur H. "Approximate Calculation of Multiple       =
//=     Integrals". Prentice-Hall, 1971.                                    =
//= [BEKA1996] Bekaert, Philippe and Willems, Yves D. "Error Control for    =
//=     Radiosity". 7th Eurographics Workshop on Rendering, Porto, June     =
//=     1996.                                                               =
//=     PDF: doc/references/[BEKA1996]_*.pdf                                =

package vsdk.toolkit.numericalAnalysis.cubatureRules;

import vsdk.toolkit.common.logging.Logger;

/**
Cubature rules over the unit box [0, 1]^3, tabulated over [-1, 1]^3 and
mapped to [0, 1]^3 when built; weights sum to 1 (mean value over the box).
Two rules exist:
- DEGREE_1, NON_PRODUCT: the 8 corners and the center, 9 nodes. The
  hierarchical Galerkin radiosity uses it to sample the bounding box of a
  cluster [BEKA1996].
- DEGREE_3, GAUSS_PRODUCT: the product Gauss-Legendre rule with 2 nodes per
  axis [GAUS1815], [STRO1971], 8 nodes.
Any other combination is a fatal error.
*/
public class BoxCubatureRule extends CubatureRule
{
    private static final double D_1_9_U = 1.0;
    private static final double D_1_9_W = 8.0 / 9.0;
    private static final double D_3_8_U = 0.57735026918962576450;

    // Tables of the rules, private constants of the class

    // Degree 1, 9 positions: the 8 corners and the center
    private static final RuleTable CRV1 = new RuleTable(
        "boxes degree 1, 9 positions (the corners + center)",
        1,
        9,
        new double[] {D_1_9_U, D_1_9_U, D_1_9_U, D_1_9_U, -D_1_9_U, -D_1_9_U, -D_1_9_U, -D_1_9_U, 0.0},
        new double[] {D_1_9_U, D_1_9_U, -D_1_9_U, -D_1_9_U, D_1_9_U, D_1_9_U, -D_1_9_U, -D_1_9_U, 0.0},
        new double[] {D_1_9_U, -D_1_9_U, D_1_9_U, -D_1_9_U, D_1_9_U, -D_1_9_U, D_1_9_U, -D_1_9_U, 0.0},
        new double[] {D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W, D_1_9_W}
    );

    // Degree 3, 8 positions, product Gauss-Legendre formula [GAUS1815], [STRO1971]
    private static final RuleTable CRV3_PRODUCT = new RuleTable(
        "boxes degree 3, 8 positions, product Gauss formula",
        3,
        8,
        new double[] {D_3_8_U, D_3_8_U, D_3_8_U, D_3_8_U, -D_3_8_U, -D_3_8_U, -D_3_8_U, -D_3_8_U},
        new double[] {D_3_8_U, D_3_8_U, -D_3_8_U, -D_3_8_U, D_3_8_U, D_3_8_U, -D_3_8_U, -D_3_8_U},
        new double[] {D_3_8_U, -D_3_8_U, D_3_8_U, -D_3_8_U, D_3_8_U, -D_3_8_U, D_3_8_U, -D_3_8_U},
        new double[] {1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0}
    );

    /**
    Maps the rule over [-1, 1]^3 to [0, 1]^3: x -> (x + 1) / 2 on the three axes,
    and the weights divided by the volume ratio 8
    */
    public BoxCubatureRule(CubatureDegree degree, CubatureFamily family)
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
            t[k] = (table.getT(k) + 1.0) / 2.0;
            w[k] = table.getWeight(k) / 8.0;
        }
        setNodes(new RuleTable(table.getDescription(), table.getDegree(), numberOfNodes, u, v, t, w));
    }

    /** The table of the rule of the given degree and family */
    private RuleTable selectTable(CubatureDegree degree, CubatureFamily family)
    {
        if ( family == CubatureFamily.NON_PRODUCT && degree == CubatureDegree.DEGREE_1 ) {
            return CRV1;
        }
        if ( family == CubatureFamily.GAUSS_PRODUCT && degree == CubatureDegree.DEGREE_3 ) {
            return CRV3_PRODUCT;
        }
        Logger.reportMessage(this, Logger.FATAL_ERROR, "BoxCubatureRule",
            String.format("No box rule of degree %d in the %s family",
                degree == null ? null : degree.value(),
                family == CubatureFamily.GAUSS_PRODUCT ? "Gauss product" : "non-product"));
        return CRV1;
    }
}

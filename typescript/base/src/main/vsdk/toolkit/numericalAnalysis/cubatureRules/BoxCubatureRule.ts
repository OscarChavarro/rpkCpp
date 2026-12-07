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

import { String as JavaString } from "../../../../java/lang/String.js";
import { Logger } from "../../common/logging/Logger.js";
import { CubatureDegree } from "./CubatureDegree.js";
import { CubatureFamily } from "./CubatureFamily.js";
import { CubatureRule, _CubatureRuleTable } from "./CubatureRule.js";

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

Port of cpp `BoxCubatureRule`; the cpp const method `selectTable` is static
here, as it runs before `super`.
*/
export class BoxCubatureRule extends CubatureRule {
    private static readonly D_1_9_U = 1.0;
    private static readonly D_1_9_W = 8.0 / 9.0;
    private static readonly D_3_8_U = 0.5773502691896257645;

    // Degree 1, 9 positions: the 8 corners and the center
    private static readonly CRV1: _CubatureRuleTable = {
        description: "boxes degree 1, 9 positions (the corners + center)",
        degree: 1,
        numberOfNodes: 9,
        nodeU: [
            BoxCubatureRule.D_1_9_U,
            BoxCubatureRule.D_1_9_U,
            BoxCubatureRule.D_1_9_U,
            BoxCubatureRule.D_1_9_U,
            -BoxCubatureRule.D_1_9_U,
            -BoxCubatureRule.D_1_9_U,
            -BoxCubatureRule.D_1_9_U,
            -BoxCubatureRule.D_1_9_U,
            0.0,
        ],
        nodeV: [
            BoxCubatureRule.D_1_9_U,
            BoxCubatureRule.D_1_9_U,
            -BoxCubatureRule.D_1_9_U,
            -BoxCubatureRule.D_1_9_U,
            BoxCubatureRule.D_1_9_U,
            BoxCubatureRule.D_1_9_U,
            -BoxCubatureRule.D_1_9_U,
            -BoxCubatureRule.D_1_9_U,
            0.0,
        ],
        nodeT: [
            BoxCubatureRule.D_1_9_U,
            -BoxCubatureRule.D_1_9_U,
            BoxCubatureRule.D_1_9_U,
            -BoxCubatureRule.D_1_9_U,
            BoxCubatureRule.D_1_9_U,
            -BoxCubatureRule.D_1_9_U,
            BoxCubatureRule.D_1_9_U,
            -BoxCubatureRule.D_1_9_U,
            0.0,
        ],
        weights: [
            BoxCubatureRule.D_1_9_W,
            BoxCubatureRule.D_1_9_W,
            BoxCubatureRule.D_1_9_W,
            BoxCubatureRule.D_1_9_W,
            BoxCubatureRule.D_1_9_W,
            BoxCubatureRule.D_1_9_W,
            BoxCubatureRule.D_1_9_W,
            BoxCubatureRule.D_1_9_W,
            BoxCubatureRule.D_1_9_W,
        ],
    };

    // Degree 3, 8 positions, product Gauss-Legendre formula [GAUS1815], [STRO1971]
    private static readonly CRV3_PRODUCT: _CubatureRuleTable = {
        description: "boxes degree 3, 8 positions, product Gauss formula",
        degree: 3,
        numberOfNodes: 8,
        nodeU: [
            BoxCubatureRule.D_3_8_U,
            BoxCubatureRule.D_3_8_U,
            BoxCubatureRule.D_3_8_U,
            BoxCubatureRule.D_3_8_U,
            -BoxCubatureRule.D_3_8_U,
            -BoxCubatureRule.D_3_8_U,
            -BoxCubatureRule.D_3_8_U,
            -BoxCubatureRule.D_3_8_U,
        ],
        nodeV: [
            BoxCubatureRule.D_3_8_U,
            BoxCubatureRule.D_3_8_U,
            -BoxCubatureRule.D_3_8_U,
            -BoxCubatureRule.D_3_8_U,
            BoxCubatureRule.D_3_8_U,
            BoxCubatureRule.D_3_8_U,
            -BoxCubatureRule.D_3_8_U,
            -BoxCubatureRule.D_3_8_U,
        ],
        nodeT: [
            BoxCubatureRule.D_3_8_U,
            -BoxCubatureRule.D_3_8_U,
            BoxCubatureRule.D_3_8_U,
            -BoxCubatureRule.D_3_8_U,
            BoxCubatureRule.D_3_8_U,
            -BoxCubatureRule.D_3_8_U,
            BoxCubatureRule.D_3_8_U,
            -BoxCubatureRule.D_3_8_U,
        ],
        weights: [1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0],
    };

    /** The table of the rule of the given degree and family */
    private static selectTable(degree: CubatureDegree, family: CubatureFamily): _CubatureRuleTable {
        if (family === CubatureFamily.NON_PRODUCT && degree === CubatureDegree.DEGREE_1) {
            return BoxCubatureRule.CRV1;
        }
        if (family === CubatureFamily.GAUSS_PRODUCT && degree === CubatureDegree.DEGREE_3) {
            return BoxCubatureRule.CRV3_PRODUCT;
        }
        Logger.reportMessage(
            "BoxCubatureRule",
            Logger.FATAL_ERROR,
            "BoxCubatureRule",
            JavaString.format(
                "No box rule of degree %d in the %s family",
                degree as number,
                family === CubatureFamily.GAUSS_PRODUCT ? "Gauss product" : "non-product",
            ).toString(),
        );
        return BoxCubatureRule.CRV1;
    }

    /**
    Maps the rule over [-1, 1]^3 to [0, 1]^3: x -> (x + 1) / 2 on the three axes,
    and the weights divided by the volume ratio 8
    */
    public constructor(degree: CubatureDegree, family: CubatureFamily) {
        const rule = BoxCubatureRule.selectTable(degree, family);
        const u = Array.from(rule.nodeU);
        const v = Array.from(rule.nodeV);
        const t = Array.from(rule.nodeT);
        const w = Array.from(rule.weights);
        for (let k = 0; k < rule.numberOfNodes; k++) {
            u[k] = (u[k]! + 1.0) / 2.0;
            v[k] = (v[k]! + 1.0) / 2.0;
            t[k] = (t[k]! + 1.0) / 2.0;
            w[k] = w[k]! / 8.0;
        }
        super(rule.description, rule.degree, rule.numberOfNodes, u, v, t, w);
    }
}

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

import { String as JavaString } from "../../../../java/lang/String.js";
import { Logger } from "../../common/logging/Logger.js";
import { CubatureDegree } from "./CubatureDegree.js";
import { CubatureFamily } from "./CubatureFamily.js";
import { CubatureRule, _CubatureRuleTable } from "./CubatureRule.js";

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

Port of cpp `TriangleCubatureRule`; the cpp const method `selectTable` is
static here, as it runs before `super`.
*/
export class TriangleCubatureRule extends CubatureRule {
    private static readonly D_4_6_W1 = 3.298552309659655e-1 / 3.0;
    private static readonly D_4_6_A1 = 8.168475729804585e-1;
    private static readonly D_4_6_B1 = 9.157621350977073e-2;
    private static readonly D_4_6_C1 = TriangleCubatureRule.D_4_6_B1;
    private static readonly D_4_6_W2 = 6.701447690340345e-1 / 3.0;
    private static readonly D_4_6_A2 = 1.081030181680702e-1;
    private static readonly D_4_6_B2 = 4.459484909159649e-1;
    private static readonly D_4_6_C2 = TriangleCubatureRule.D_4_6_B2;
    private static readonly D_5_7_R = 0.1012865073234563;
    private static readonly D_5_7_S = 0.7974269853530873;
    private static readonly D_5_7_T = 1.0 / 3.0;
    private static readonly D_5_7_U = 0.4701420641051151;
    private static readonly D_5_7_V = 0.05971587178976981;
    private static readonly D_5_7_A = 0.225;
    private static readonly D_5_7_B = 0.1259391805448271;
    private static readonly D_5_7_C = 0.1323941527885062;
    private static readonly D_7_12_W1 = 0.265170281574345e-1 * 2.0;
    private static readonly D_7_12_A1 = 0.6238226509439084e-1;
    private static readonly D_7_12_B1 = 0.6751786707392436e-1;
    private static readonly D_7_12_C1 = 0.8700998678316848;
    private static readonly D_7_12_W2 = 0.4388140871444811e-1 * 2.0;
    private static readonly D_7_12_A2 = 0.5522545665692e-1;
    private static readonly D_7_12_B2 = 0.3215024938520156;
    private static readonly D_7_12_C2 = 0.6232720494910644;
    private static readonly D_7_12_W3 = 0.2877504278497528e-1 * 2.0;
    private static readonly D_7_12_A3 = 0.3432430294509488e-1;
    private static readonly D_7_12_B3 = 0.660949196186798;
    private static readonly D_7_12_C3 = 0.3047265008681072;
    private static readonly D_7_12_W4 = 0.6749318700980879e-1 * 2.0;
    private static readonly D_7_12_A4 = 0.5158423343536001;
    private static readonly D_7_12_B4 = 0.277716166976405;
    private static readonly D_7_12_C4 = 0.2064414986699949;
    private static readonly D_8_16_W0 = 1.443156076777862e-1;
    private static readonly D_8_16_A0 = 3.333333333333333e-1;
    private static readonly D_8_16_B0 = 3.333333333333333e-1;
    private static readonly D_8_16_W1 = 2.852749028018549e-1 / 3.0;
    private static readonly D_8_16_A1 = 8.141482341455413e-2;
    private static readonly D_8_16_B1 = 4.592925882927229e-1;
    private static readonly D_8_16_C1 = TriangleCubatureRule.D_8_16_B1;
    private static readonly D_8_16_W2 = 9.73754928695944e-2 / 3.0;
    private static readonly D_8_16_A2 = 8.989055433659379e-1;
    private static readonly D_8_16_B2 = 5.054722831703103e-2;
    private static readonly D_8_16_C2 = TriangleCubatureRule.D_8_16_B2;
    private static readonly D_8_16_W3 = 3.096521116041552e-1 / 3.0;
    private static readonly D_8_16_A3 = 6.588613844964797e-1;
    private static readonly D_8_16_B3 = 1.705693077517601e-1;
    private static readonly D_8_16_C3 = TriangleCubatureRule.D_8_16_B3;
    private static readonly D_8_16_W4 = 1.633818850466092e-1 / 6.0;
    private static readonly D_8_16_A4 = 8.394777409957211e-3;
    private static readonly D_8_16_B4 = 7.284923929554041e-1;
    private static readonly D_8_16_C4 = 2.631128296346387e-1;
    private static readonly D_9_19_W0 = 9.71357962827961e-2;
    private static readonly D_9_19_A0 = 3.333333333333333e-1;
    private static readonly D_9_19_B0 = 3.333333333333333e-1;
    private static readonly D_9_19_W1 = 9.40041006814195e-2 / 3.0;
    private static readonly D_9_19_A1 = 2.063496160252593e-2;
    private static readonly D_9_19_B1 = 4.89682519198737e-1;
    private static readonly D_9_19_C1 = TriangleCubatureRule.D_9_19_B1;
    private static readonly D_9_19_W2 = 2.334826230143263e-1 / 3.0;
    private static readonly D_9_19_A2 = 1.25820817014129e-1;
    private static readonly D_9_19_B2 = 4.370895914929355e-1;
    private static readonly D_9_19_C2 = TriangleCubatureRule.D_9_19_B2;
    private static readonly D_9_19_W3 = 2.389432167816273e-1 / 3.0;
    private static readonly D_9_19_A3 = 6.235929287619356e-1;
    private static readonly D_9_19_B3 = 1.882035356190322e-1;
    private static readonly D_9_19_C3 = TriangleCubatureRule.D_9_19_B3;
    private static readonly D_9_19_W4 = 7.67330269760943e-2 / 3.0;
    private static readonly D_9_19_A4 = 9.105409732110941e-1;
    private static readonly D_9_19_B4 = 4.472951339445297e-2;
    private static readonly D_9_19_C4 = TriangleCubatureRule.D_9_19_B4;
    private static readonly D_9_19_W5 = 2.597012362637364e-1 / 6.0;
    private static readonly D_9_19_A5 = 3.683841205473626e-2;
    private static readonly D_9_19_B5 = 7.41198598784498e-1;
    private static readonly D_9_19_C5 = 2.219629891607657e-1;

    // Degree 1, 1 point: the centroid
    private static readonly CRT1: _CubatureRuleTable = {
        description: "triangles degree 1, 1 positions",
        degree: 1,
        numberOfNodes: 1,
        nodeU: [1.0 / 3.0],
        nodeV: [1.0 / 3.0],
        nodeT: [0.0],
        weights: [1.0],
    };

    // Degree 2, 3 positions [HAMM1956], [STRO1971] p. 307 (T2:2-1)
    private static readonly CRT2: _CubatureRuleTable = {
        description: "triangles degree 2, 3 positions",
        degree: 2,
        numberOfNodes: 3,
        nodeU: [1.0 / 6.0, 1.0 / 6.0, 2.0 / 3.0],
        nodeV: [1.0 / 6.0, 2.0 / 3.0, 1.0 / 6.0],
        nodeT: [0.0, 0.0, 0.0],
        weights: [1.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0],
    };

    // Degree 3, 4 positions, one negative weight [HAMM1956], [STRO1971] p. 308 (T2:3-1)
    private static readonly CRT3: _CubatureRuleTable = {
        description: "triangles degree 3, 4 positions",
        degree: 3,
        numberOfNodes: 4,
        nodeU: [1.0 / 3.0, 0.2, 0.2, 0.6],
        nodeV: [1.0 / 3.0, 0.2, 0.6, 0.2],
        nodeT: [0.0, 0.0, 0.0, 0.0],
        weights: [-9.0 / 16.0, 25.0 / 48.0, 25.0 / 48.0, 25.0 / 48.0],
    };

    // Degree 4, 6 positions [LYNE1975]
    private static readonly CRT4: _CubatureRuleTable = {
        description: "triangles degree 4, 6 positions",
        degree: 4,
        numberOfNodes: 6,
        nodeU: [
            TriangleCubatureRule.D_4_6_A1,
            TriangleCubatureRule.D_4_6_B1,
            TriangleCubatureRule.D_4_6_C1,
            TriangleCubatureRule.D_4_6_A2,
            TriangleCubatureRule.D_4_6_B2,
            TriangleCubatureRule.D_4_6_C2,
        ],
        nodeV: [
            TriangleCubatureRule.D_4_6_B1,
            TriangleCubatureRule.D_4_6_C1,
            TriangleCubatureRule.D_4_6_A1,
            TriangleCubatureRule.D_4_6_B2,
            TriangleCubatureRule.D_4_6_C2,
            TriangleCubatureRule.D_4_6_A2,
        ],
        nodeT: [0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
        weights: [
            TriangleCubatureRule.D_4_6_W1,
            TriangleCubatureRule.D_4_6_W1,
            TriangleCubatureRule.D_4_6_W1,
            TriangleCubatureRule.D_4_6_W2,
            TriangleCubatureRule.D_4_6_W2,
            TriangleCubatureRule.D_4_6_W2,
        ],
    };

    // Degree 5, 7 positions [RADO1948], [STRO1971] p. 314 (T2:5-1)
    private static readonly CRT5: _CubatureRuleTable = {
        description: "triangles degree 5, 7 positions",
        degree: 5,
        numberOfNodes: 7,
        nodeU: [
            TriangleCubatureRule.D_5_7_T,
            TriangleCubatureRule.D_5_7_R,
            TriangleCubatureRule.D_5_7_R,
            TriangleCubatureRule.D_5_7_S,
            TriangleCubatureRule.D_5_7_U,
            TriangleCubatureRule.D_5_7_U,
            TriangleCubatureRule.D_5_7_V,
        ],
        nodeV: [
            TriangleCubatureRule.D_5_7_T,
            TriangleCubatureRule.D_5_7_R,
            TriangleCubatureRule.D_5_7_S,
            TriangleCubatureRule.D_5_7_R,
            TriangleCubatureRule.D_5_7_U,
            TriangleCubatureRule.D_5_7_V,
            TriangleCubatureRule.D_5_7_U,
        ],
        nodeT: [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
        weights: [
            TriangleCubatureRule.D_5_7_A,
            TriangleCubatureRule.D_5_7_B,
            TriangleCubatureRule.D_5_7_B,
            TriangleCubatureRule.D_5_7_B,
            TriangleCubatureRule.D_5_7_C,
            TriangleCubatureRule.D_5_7_C,
            TriangleCubatureRule.D_5_7_C,
        ],
    };

    // Degree 7, 12 positions [GATE1988]
    private static readonly CRT7: _CubatureRuleTable = {
        description: "triangles degree 7, 12 positions",
        degree: 7,
        numberOfNodes: 12,
        nodeU: [
            TriangleCubatureRule.D_7_12_A1,
            TriangleCubatureRule.D_7_12_B1,
            TriangleCubatureRule.D_7_12_C1,
            TriangleCubatureRule.D_7_12_A2,
            TriangleCubatureRule.D_7_12_B2,
            TriangleCubatureRule.D_7_12_C2,
            TriangleCubatureRule.D_7_12_A3,
            TriangleCubatureRule.D_7_12_B3,
            TriangleCubatureRule.D_7_12_C3,
            TriangleCubatureRule.D_7_12_A4,
            TriangleCubatureRule.D_7_12_B4,
            TriangleCubatureRule.D_7_12_C4,
        ],
        nodeV: [
            TriangleCubatureRule.D_7_12_B1,
            TriangleCubatureRule.D_7_12_C1,
            TriangleCubatureRule.D_7_12_A1,
            TriangleCubatureRule.D_7_12_B2,
            TriangleCubatureRule.D_7_12_C2,
            TriangleCubatureRule.D_7_12_A2,
            TriangleCubatureRule.D_7_12_B3,
            TriangleCubatureRule.D_7_12_C3,
            TriangleCubatureRule.D_7_12_A3,
            TriangleCubatureRule.D_7_12_B4,
            TriangleCubatureRule.D_7_12_C4,
            TriangleCubatureRule.D_7_12_A4,
        ],
        nodeT: [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
        weights: [
            TriangleCubatureRule.D_7_12_W1,
            TriangleCubatureRule.D_7_12_W1,
            TriangleCubatureRule.D_7_12_W1,
            TriangleCubatureRule.D_7_12_W2,
            TriangleCubatureRule.D_7_12_W2,
            TriangleCubatureRule.D_7_12_W2,
            TriangleCubatureRule.D_7_12_W3,
            TriangleCubatureRule.D_7_12_W3,
            TriangleCubatureRule.D_7_12_W3,
            TriangleCubatureRule.D_7_12_W4,
            TriangleCubatureRule.D_7_12_W4,
            TriangleCubatureRule.D_7_12_W4,
        ],
    };

    // Degree 8, 16 positions [LYNE1975]
    private static readonly CRT8: _CubatureRuleTable = {
        description: "triangles degree 8, 16 positions",
        degree: 8,
        numberOfNodes: 16,
        nodeU: [
            TriangleCubatureRule.D_8_16_A0,
            TriangleCubatureRule.D_8_16_A1,
            TriangleCubatureRule.D_8_16_B1,
            TriangleCubatureRule.D_8_16_C1,
            TriangleCubatureRule.D_8_16_A2,
            TriangleCubatureRule.D_8_16_B2,
            TriangleCubatureRule.D_8_16_C2,
            TriangleCubatureRule.D_8_16_A3,
            TriangleCubatureRule.D_8_16_B3,
            TriangleCubatureRule.D_8_16_C3,
            TriangleCubatureRule.D_8_16_A4,
            TriangleCubatureRule.D_8_16_A4,
            TriangleCubatureRule.D_8_16_B4,
            TriangleCubatureRule.D_8_16_B4,
            TriangleCubatureRule.D_8_16_C4,
            TriangleCubatureRule.D_8_16_C4,
        ],
        nodeV: [
            TriangleCubatureRule.D_8_16_B0,
            TriangleCubatureRule.D_8_16_B1,
            TriangleCubatureRule.D_8_16_C1,
            TriangleCubatureRule.D_8_16_A1,
            TriangleCubatureRule.D_8_16_B2,
            TriangleCubatureRule.D_8_16_C2,
            TriangleCubatureRule.D_8_16_A2,
            TriangleCubatureRule.D_8_16_B3,
            TriangleCubatureRule.D_8_16_C3,
            TriangleCubatureRule.D_8_16_A3,
            TriangleCubatureRule.D_8_16_B4,
            TriangleCubatureRule.D_8_16_C4,
            TriangleCubatureRule.D_8_16_C4,
            TriangleCubatureRule.D_8_16_A4,
            TriangleCubatureRule.D_8_16_A4,
            TriangleCubatureRule.D_8_16_B4,
        ],
        nodeT: [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
        weights: [
            TriangleCubatureRule.D_8_16_W0,
            TriangleCubatureRule.D_8_16_W1,
            TriangleCubatureRule.D_8_16_W1,
            TriangleCubatureRule.D_8_16_W1,
            TriangleCubatureRule.D_8_16_W2,
            TriangleCubatureRule.D_8_16_W2,
            TriangleCubatureRule.D_8_16_W2,
            TriangleCubatureRule.D_8_16_W3,
            TriangleCubatureRule.D_8_16_W3,
            TriangleCubatureRule.D_8_16_W3,
            TriangleCubatureRule.D_8_16_W4,
            TriangleCubatureRule.D_8_16_W4,
            TriangleCubatureRule.D_8_16_W4,
            TriangleCubatureRule.D_8_16_W4,
            TriangleCubatureRule.D_8_16_W4,
            TriangleCubatureRule.D_8_16_W4,
        ],
    };

    // Degree 9, 19 positions [LYNE1975]. No degree 9 rule over the triangle with
    // the minimal number of 17 nodes is known [COOL1993]
    private static readonly CRT9: _CubatureRuleTable = {
        description: "triangles degree 9, 19 positions",
        degree: 9,
        numberOfNodes: 19,
        nodeU: [
            TriangleCubatureRule.D_9_19_A0,
            TriangleCubatureRule.D_9_19_A1,
            TriangleCubatureRule.D_9_19_B1,
            TriangleCubatureRule.D_9_19_C1,
            TriangleCubatureRule.D_9_19_A2,
            TriangleCubatureRule.D_9_19_B2,
            TriangleCubatureRule.D_9_19_C2,
            TriangleCubatureRule.D_9_19_A3,
            TriangleCubatureRule.D_9_19_B3,
            TriangleCubatureRule.D_9_19_C3,
            TriangleCubatureRule.D_9_19_A4,
            TriangleCubatureRule.D_9_19_B4,
            TriangleCubatureRule.D_9_19_C4,
            TriangleCubatureRule.D_9_19_A5,
            TriangleCubatureRule.D_9_19_A5,
            TriangleCubatureRule.D_9_19_B5,
            TriangleCubatureRule.D_9_19_B5,
            TriangleCubatureRule.D_9_19_C5,
            TriangleCubatureRule.D_9_19_C5,
        ],
        nodeV: [
            TriangleCubatureRule.D_9_19_B0,
            TriangleCubatureRule.D_9_19_B1,
            TriangleCubatureRule.D_9_19_C1,
            TriangleCubatureRule.D_9_19_A1,
            TriangleCubatureRule.D_9_19_B2,
            TriangleCubatureRule.D_9_19_C2,
            TriangleCubatureRule.D_9_19_A2,
            TriangleCubatureRule.D_9_19_B3,
            TriangleCubatureRule.D_9_19_C3,
            TriangleCubatureRule.D_9_19_A3,
            TriangleCubatureRule.D_9_19_B4,
            TriangleCubatureRule.D_9_19_C4,
            TriangleCubatureRule.D_9_19_A4,
            TriangleCubatureRule.D_9_19_B5,
            TriangleCubatureRule.D_9_19_C5,
            TriangleCubatureRule.D_9_19_C5,
            TriangleCubatureRule.D_9_19_A5,
            TriangleCubatureRule.D_9_19_A5,
            TriangleCubatureRule.D_9_19_B5,
        ],
        nodeT: [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
        weights: [
            TriangleCubatureRule.D_9_19_W0,
            TriangleCubatureRule.D_9_19_W1,
            TriangleCubatureRule.D_9_19_W1,
            TriangleCubatureRule.D_9_19_W1,
            TriangleCubatureRule.D_9_19_W2,
            TriangleCubatureRule.D_9_19_W2,
            TriangleCubatureRule.D_9_19_W2,
            TriangleCubatureRule.D_9_19_W3,
            TriangleCubatureRule.D_9_19_W3,
            TriangleCubatureRule.D_9_19_W3,
            TriangleCubatureRule.D_9_19_W4,
            TriangleCubatureRule.D_9_19_W4,
            TriangleCubatureRule.D_9_19_W4,
            TriangleCubatureRule.D_9_19_W5,
            TriangleCubatureRule.D_9_19_W5,
            TriangleCubatureRule.D_9_19_W5,
            TriangleCubatureRule.D_9_19_W5,
            TriangleCubatureRule.D_9_19_W5,
            TriangleCubatureRule.D_9_19_W5,
        ],
    };

    /** The table of the rule of the given degree and family */
    private static selectTable(degree: CubatureDegree, family: CubatureFamily): _CubatureRuleTable {
        if (family === CubatureFamily.GAUSS_PRODUCT) {
            // No product rules over the triangle: the non-product rule of degree + 2
            switch (degree) {
                case CubatureDegree.DEGREE_3:
                    return TriangleCubatureRule.CRT5;
                case CubatureDegree.DEGREE_5:
                    return TriangleCubatureRule.CRT7;
                case CubatureDegree.DEGREE_7:
                    return TriangleCubatureRule.CRT9;
                default:
                    break;
            }
        } else {
            switch (degree) {
                case CubatureDegree.DEGREE_1:
                    return TriangleCubatureRule.CRT1;
                case CubatureDegree.DEGREE_2:
                    return TriangleCubatureRule.CRT2;
                case CubatureDegree.DEGREE_3:
                    return TriangleCubatureRule.CRT3;
                case CubatureDegree.DEGREE_4:
                    return TriangleCubatureRule.CRT4;
                case CubatureDegree.DEGREE_5:
                    return TriangleCubatureRule.CRT5;
                case CubatureDegree.DEGREE_6:
                case CubatureDegree.DEGREE_7:
                    // No degree 6 rule: the degree 7 rule
                    return TriangleCubatureRule.CRT7;
                case CubatureDegree.DEGREE_8:
                    return TriangleCubatureRule.CRT8;
                case CubatureDegree.DEGREE_9:
                    return TriangleCubatureRule.CRT9;
            }
        }
        Logger.reportMessage(
            "TriangleCubatureRule",
            Logger.FATAL_ERROR,
            "TriangleCubatureRule",
            JavaString.format(
                "No triangle rule of degree %d in the %s family",
                degree as number,
                family === CubatureFamily.GAUSS_PRODUCT ? "Gauss product" : "non-product",
            ).toString(),
        );
        return TriangleCubatureRule.CRT1;
    }

    /**
    The tables are over the standard triangle already: the rule is used as tabulated
    */
    public constructor(degree: CubatureDegree, family: CubatureFamily) {
        const rule = TriangleCubatureRule.selectTable(degree, family);
        super(rule.description, rule.degree, rule.numberOfNodes, rule.nodeU, rule.nodeV, rule.nodeT, rule.weights);
    }
}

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

#ifndef __QUADRILATERAL_CUBATURE_RULE__
#define __QUADRILATERAL_CUBATURE_RULE__

#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureDegree.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureFamily.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"

/**
Cubature rules over the unit square [0, 1]^2: NON_PRODUCT rules of degree 1
to 9 with few nodes, and GAUSS_PRODUCT (Gauss-Legendre) rules of degree 3, 5
and 7; any other GAUSS_PRODUCT degree is a fatal error. The rules are
tabulated over [-1, 1]^2, as in the literature, and mapped to [0, 1]^2 when
built; weights sum to 1 (mean value over the square).
*/
class QuadrilateralCubatureRule : public CubatureRule {
  private:
    static constexpr double D_2_3_W = 4.0 / 3.0;
    static constexpr double D_2_3_U = 0.81649658092772603272;
    static constexpr double D_2_3_C = -0.5;
    static constexpr double D_2_3_S = 0.86602540378443864676;
    static constexpr double D_3_4_U = 0.81649658092772603272;
    static constexpr double D_3_4_G_U = 0.57735026918962576450;
    static constexpr double D_5_7_W1 = 8.0 / 7.0;
    static constexpr double D_5_7_W2 = 5.0 / 9.0;
    static constexpr double D_5_7_W3 = 20.0 / 63.0;
    static constexpr double D_5_7_R = 0.96609178307929588492;
    static constexpr double D_5_7_S = 0.57735026918962573106;
    static constexpr double D_5_7_T = 0.77459666924148340428;
    static constexpr double D_5_9_X0 = 0.0;
    static constexpr double D_5_9_W0 = 8.0 / 9.0;
    static constexpr double D_5_9_X1 = 0.7745966692414834;
    static constexpr double D_5_9_W1 = 5.0 / 9.0;
    static constexpr double D_7_12_R = 0.92582009977255141919;
    static constexpr double D_7_12_S = 0.38055443320831561227;
    static constexpr double D_7_12_T = 0.80597978291859884159;
    static constexpr double D_7_12_W1 = 0.24197530864197530631;
    static constexpr double D_7_12_W2 = 0.52059291666739448967;
    static constexpr double D_7_12_W3 = 0.23743177469063023177;
    static constexpr double D_7_16_X1 = 0.86113631159405257522;
    static constexpr double D_7_16_X2 = 0.33998104358485626480;
    static constexpr double D_7_16_W1 = 0.34785484513745385737;
    static constexpr double D_7_16_W2 = 0.65214515486254614263;
    static constexpr double D_9_17_B1 = 0.96884996636197772072;
    static constexpr double D_9_17_B2 = 0.75027709997890053354;
    static constexpr double D_9_17_B3 = 0.52373582021442933604;
    static constexpr double D_9_17_B4 = 0.07620832819261717318;
    static constexpr double D_9_17_C1 = 0.63068011973166885417;
    static constexpr double D_9_17_C2 = 0.92796164595956966740;
    static constexpr double D_9_17_C3 = 0.45333982113564719076;
    static constexpr double D_9_17_C4 = 0.85261572933366230775;
    static constexpr double D_9_17_W0 = 0.52674897119341563786;
    static constexpr double D_9_17_W1 = 0.08887937817019870697;
    static constexpr double D_9_17_W2 = 0.11209960212959648528;
    static constexpr double D_9_17_W3 = 0.39828243926207009528;
    static constexpr double D_9_17_W4 = 0.26905133763978080301;

    static const RuleTable CRQ1;
    static const RuleTable CRQ2;
    static const RuleTable CRQ3;
    static const RuleTable CRQ3_PRODUCT;
    static const RuleTable CRQ4;
    static const RuleTable CRQ5;
    static const RuleTable CRQ5_PRODUCT;
    static const RuleTable CRQ6;
    static const RuleTable CRQ7;
    static const RuleTable CRQ7_PRODUCT;
    static const RuleTable CRQ8;
    static const RuleTable CRQ9;

    /** The table of the rule of the given degree and family */
    const RuleTable &selectTable(CubatureDegree degree, CubatureFamily family) const;

  public:
    QuadrilateralCubatureRule(CubatureDegree degree, CubatureFamily family);
};

#endif

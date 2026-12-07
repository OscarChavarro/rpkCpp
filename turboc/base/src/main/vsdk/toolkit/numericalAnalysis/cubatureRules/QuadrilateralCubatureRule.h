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

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureDegree.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureFamily.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"

/**
Cubature rules over the unit square [0, 1]^2: NON_PRODUCT rules of degree 1
to 9 with few nodes, and GAUSS_PRODUCT (Gauss-Legendre) rules of degree 3, 5
and 7; any other GAUSS_PRODUCT degree is a fatal error. The rules are
tabulated over [-1, 1]^2, as in the literature, and mapped to [0, 1]^2 when
built; weights sum to 1 (mean value over the square).

C++ port note: the constexpr constants of the tables of the cpp port
(D_..., the nodes and weights of each rule) are macros of QuadrilateralCubatureRule.cpp,
with the same literals and operations: C++98 has no constant double members,
and static const doubles would make the tables dynamically initialized.
*/
class QuadrilateralCubatureRule : public CubatureRule {
  private:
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

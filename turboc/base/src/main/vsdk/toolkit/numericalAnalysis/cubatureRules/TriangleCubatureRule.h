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

#ifndef __TRIANGLE_CUBATURE_RULE__
#define __TRIANGLE_CUBATURE_RULE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureDegree.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureFamily.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"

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

C++ port note: the constexpr constants of the tables of the cpp port
(D_..., the nodes and weights of each rule) are macros of TriangleCubatureRule.cpp,
with the same literals and operations: C++98 has no constant double members,
and static const doubles would make the tables dynamically initialized.
*/
class TriangleCubatureRule : public CubatureRule {
  private:
    static const RuleTable CRT1;
    static const RuleTable CRT2;
    static const RuleTable CRT3;
    static const RuleTable CRT4;
    static const RuleTable CRT5;
    static const RuleTable CRT7;
    static const RuleTable CRT8;
    static const RuleTable CRT9;

    /** The table of the rule of the given degree and family */
    const RuleTable &selectTable(CubatureDegree degree, CubatureFamily family) const;

  public:
    TriangleCubatureRule(CubatureDegree degree, CubatureFamily family);
};

#endif

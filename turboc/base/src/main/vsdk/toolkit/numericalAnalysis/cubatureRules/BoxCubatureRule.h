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

#ifndef __BOX_CUBATURE_RULE__
#define __BOX_CUBATURE_RULE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureDegree.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureFamily.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"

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

C++ port note: the constexpr constants of the tables of the cpp port
(D_1_9_U, ...) are macros of BoxCubatureRule.cpp, with the same literals and
operations: C++98 has no constant double members, and static const doubles
would make the tables dynamically initialized.
*/
class BoxCubatureRule : public CubatureRule {
  private:
    static const RuleTable CRV1;
    static const RuleTable CRV3_PRODUCT;

    /** The table of the rule of the given degree and family */
    const RuleTable &selectTable(CubatureDegree degree, CubatureFamily family) const;

  public:
    BoxCubatureRule(CubatureDegree degree, CubatureFamily family);
};

#endif

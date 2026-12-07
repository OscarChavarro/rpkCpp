#ifndef __CUBATURE_FAMILY__
#define __CUBATURE_FAMILY__

#include "vsdk/toolkit/common/VSDK.h"

/**
Family of a cubature rule:
- NON_PRODUCT: rules built for the domain as a whole, with few nodes for
  their degree (symmetric and minimal-node rules of [STRO1971], [COOL1993]).
- GAUSS_PRODUCT: tensor products of the 1D Gauss-Legendre rule [GAUS1815],
  one factor per axis; they exist for odd degrees only.

C++98 replacement for a scoped enumeration: values are accessed as
`CubatureFamily::VALUE` and objects convert implicitly to the plain `Value`
enum, so they can be compared and used in `switch` statements.
*/
class CubatureFamily {
  public:
    enum Value {
        NON_PRODUCT,
        GAUSS_PRODUCT
    };

    CubatureFamily() : value(NON_PRODUCT) {}
    CubatureFamily(Value inValue) : value(inValue) {}
    explicit CubatureFamily(int inValue) : value((Value)inValue) {}
    operator Value() const { return value; }

  private:
    Value value;
};

#endif

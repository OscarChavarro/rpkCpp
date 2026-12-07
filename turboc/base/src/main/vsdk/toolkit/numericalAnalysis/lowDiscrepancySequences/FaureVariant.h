#ifndef __FAURE_VARIANT__
#define __FAURE_VARIANT__

#include "vsdk/toolkit/common/VSDK.h"

/**
Generator matrices of a Faure sequence: the original powers of the Pascal
matrix [FAUR1982], or the generalized ones [TEZU1995] (see Faure)

C++98 replacement for a scoped enumeration: values are accessed as
`FaureVariant::VALUE` and objects convert implicitly to the plain `Value`
enum, so they can be compared and used in `switch` statements.
*/
class FaureVariant {
  public:
    enum Value {
        ORIGINAL,
        GENERALIZED
    };

    FaureVariant() : value(ORIGINAL) {}
    FaureVariant(Value inValue) : value(inValue) {}
    explicit FaureVariant(int inValue) : value((Value)inValue) {}
    operator Value() const { return value; }

  private:
    Value value;
};

#endif

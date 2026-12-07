#ifndef __CUBATURE_DEGREE__
#define __CUBATURE_DEGREE__

#include "vsdk/toolkit/common/VSDK.h"

/**
Degree of exactness requested from a cubature rule: the rule integrates
exactly every polynomial of total degree up to it. The underlying value is
the degree itself. The family of the rule is chosen apart, by CubatureFamily

C++98 replacement for a scoped enumeration: values are accessed as
`CubatureDegree::VALUE` and objects convert implicitly to the plain `Value`
enum, so they can be compared, cast to `int` and used in `switch` statements.
*/
class CubatureDegree {
  public:
    enum Value {
        DEGREE_1 = 1,
        DEGREE_2 = 2,
        DEGREE_3 = 3,
        DEGREE_4 = 4,
        DEGREE_5 = 5,
        DEGREE_6 = 6,
        DEGREE_7 = 7,
        DEGREE_8 = 8,
        DEGREE_9 = 9
    };

    CubatureDegree() : value(DEGREE_1) {}
    CubatureDegree(Value inValue) : value(inValue) {}
    explicit CubatureDegree(int inValue) : value((Value)inValue) {}
    operator Value() const { return value; }

  private:
    Value value;
};

#endif

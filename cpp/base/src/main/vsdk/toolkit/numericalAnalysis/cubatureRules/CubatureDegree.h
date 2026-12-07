#ifndef __CUBATURE_DEGREE__
#define __CUBATURE_DEGREE__

/**
Degree of exactness requested from a cubature rule: the rule integrates
exactly every polynomial of total degree up to it. The underlying value is
the degree itself. The family of the rule is chosen apart, by CubatureFamily
*/
enum class CubatureDegree {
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

#endif

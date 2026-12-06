#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __BSDF_COMPONENT_FLAG__
#define __BSDF_COMPONENT_FLAG__

#include "vsdk/toolkit/material/XxdfComponentFlag.h"

class BsdfComponentFlag {
  public:
    static int
    bsdfIndexToComp(const int index);

    static int
    getBrdfFlags(const int bsflags);

    static int
    getBtdfFlags(const int bsflags);
};

inline int
BsdfComponentFlag::bsdfIndexToComp(const int index) {
    return 1 << index;
}

inline int
BsdfComponentFlag::getBrdfFlags(const int bsflags) {
    return bsflags & XxdfComponentFlagInfo::ALL_COMPONENTS;
}

inline int
BsdfComponentFlag::getBtdfFlags(const int bsflags) {
    return (bsflags >> XxdfComponentFlagInfo::XXDF_COMPONENTS) & XxdfComponentFlagInfo::ALL_COMPONENTS;
}

#endif

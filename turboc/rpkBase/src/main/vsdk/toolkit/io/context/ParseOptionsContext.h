#ifndef __PARSE_OPTIONS_CONTEXT__
#define __PARSE_OPTIONS_CONTEXT__

#include "vsdk/toolkit/common/color/Cie.h"

class ParseOptionsContext {
  private:
    Cie colorSpace;

  public:
    bool singleSided;
    int numberOfQuarterCircleDivisions;
    bool monochrome;

    ParseOptionsContext();

    // RGB color space MGF colors (CIE xy) are converted into
    const Cie &getColorSpace() const;
    void setColorSpace(const Cie &inColorSpace);
};

inline const Cie &
ParseOptionsContext::getColorSpace() const {
    return colorSpace;
}

inline void
ParseOptionsContext::setColorSpace(const Cie &inColorSpace) {
    colorSpace = inColorSpace;
}

#endif

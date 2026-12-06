#ifndef __PARSE_OPTIONS_CONTEXT__
#define __PARSE_OPTIONS_CONTEXT__

#include "vsdk/toolkit/common/color/Cie.h"

class ParseOptionsContext {
  public:
    bool singleSided;
    int numberOfQuarterCircleDivisions;
    bool monochrome;

    ParseOptionsContext();

    // RGB color space MGF colors (CIE xy) are converted into
    const Cie &getColorSpace() const { return colorSpace; }
    void setColorSpace(const Cie &inColorSpace) { colorSpace = inColorSpace; }

  private:
    Cie colorSpace;
};

#endif

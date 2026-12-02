#ifndef __WARD_TONE_MAP__
#define __WARD_TONE_MAP__

#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"

// C++ port note: no `final` class specifier nor `final` methods in the legacy
// compilers
class WardToneMap : public ToneMap {
  private:
    double comp;
    double display;
    double lda;

  protected:
    virtual void initParameters(const ToneMappingContext &toneMapOptions);

  public:
    WardToneMap();
    virtual ~WardToneMap();

    virtual ColorRgb scaleForComputations(const ColorRgb &radiance) const;
    virtual ColorRgb scaleForDisplay(const ColorRgb &radiance) const;
};

#endif

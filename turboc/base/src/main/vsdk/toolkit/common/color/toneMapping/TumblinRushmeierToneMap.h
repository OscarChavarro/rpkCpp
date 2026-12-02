#ifndef __TUMBLIN_RUSHMEIER_TONE_MAP__
#define __TUMBLIN_RUSHMEIER_TONE_MAP__

#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"

// C++ port note: no `final` class specifier nor `final` methods in the legacy
// compilers
class TumblinRushmeierToneMap : public ToneMap {
  private:
    double invCMaximum;
    double lrwmComp;
    double lrwmDisplay;
    double lrwExponent;
    double lda;

  protected:
    virtual void initParameters(const ToneMappingContext &toneMapOptions);

  public:
    TumblinRushmeierToneMap();
    virtual ~TumblinRushmeierToneMap();

    virtual ColorRgb scaleForComputations(const ColorRgb &radiance) const;
    virtual ColorRgb scaleForDisplay(const ColorRgb &radiance) const;
};

#endif

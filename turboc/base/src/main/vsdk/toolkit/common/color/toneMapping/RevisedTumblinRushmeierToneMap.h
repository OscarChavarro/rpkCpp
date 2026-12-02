#ifndef __REV_TUMBLIN_RUSHMEIER_TM__
#define __REV_TUMBLIN_RUSHMEIER_TM__

#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"

// C++ port note: no `final` class specifier nor `final` methods in the legacy
// compilers
class RevisedTumblinRushmeierToneMap : public ToneMap {
  private:
    double gammaRatio;
    double comp;
    double display;
    double lwaRTR;
    double ldaRTR;

    static double stevensGamma(double lum);

  protected:
    virtual void initParameters(const ToneMappingContext &toneMapOptions);

  public:
    RevisedTumblinRushmeierToneMap();
    virtual ~RevisedTumblinRushmeierToneMap();

    virtual ColorRgb scaleForComputations(const ColorRgb &radiance) const;
    virtual ColorRgb scaleForDisplay(const ColorRgb &radiance) const;
};

#endif

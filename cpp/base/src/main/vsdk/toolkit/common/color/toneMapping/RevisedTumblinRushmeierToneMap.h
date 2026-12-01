#ifndef __REVISED_TUMBLIN_RUSHMEIER_TONE_MAP__
#define __REVISED_TUMBLIN_RUSHMEIER_TONE_MAP__

#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"

class RevisedTumblinRushmeierToneMap final : public ToneMap {
  private:
    double gammaRatio;
    double comp;
    double display;
    double lwaRTR;
    double ldaRTR;

    static double stevensGamma(double lum);

  protected:
    void initParameters(const ToneMappingContext &toneMapOptions) final;

  public:
    RevisedTumblinRushmeierToneMap();
    ~RevisedTumblinRushmeierToneMap() final;

    ColorRgb scaleForComputations(const ColorRgb &radiance) const final;
    ColorRgb scaleForDisplay(const ColorRgb &radiance) const final;
};

#endif

#ifndef __LIGHTNESS_TONE_MAP__
#define __LIGHTNESS_TONE_MAP__

#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"

class LightnessToneMap final : public ToneMap {
  private:
    // The context of init: its reference luminance is read when tone mapping,
    // since the scene builder estimates it after the operator is chosen
    const ToneMappingContext *context;

    double lightness(double luminance) const;

  protected:
    void initParameters(const ToneMappingContext &toneMapOptions) final;

  public:
    LightnessToneMap();
    ~LightnessToneMap() final;

    ColorRgb scaleForComputations(const ColorRgb &radiance) const final;
    ColorRgb scaleForDisplay(const ColorRgb &radiance) const final;
};

#endif

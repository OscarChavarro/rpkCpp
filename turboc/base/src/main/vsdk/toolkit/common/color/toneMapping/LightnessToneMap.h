#ifndef __LIGHTNESS_TONE_MAP__
#define __LIGHTNESS_TONE_MAP__

#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"

// C++ port note: no `final` class specifier nor `final` methods in the legacy
// compilers
class LightnessToneMap : public ToneMap {
  private:
    // The context of init: its reference luminance is read when tone mapping,
    // since the scene builder estimates it after the operator is chosen
    /// BORROW: context given to `init`; must outlive the use of this operator; never deleted here.
    const ToneMappingContext *contextRef;

    double lightness(double luminance) const;

  protected:
    virtual void initParameters(const ToneMappingContext &toneMapOptions);

  public:
    LightnessToneMap();
    virtual ~LightnessToneMap();

    virtual ColorRgb scaleForComputations(const ColorRgb &radiance) const;
    virtual ColorRgb scaleForDisplay(const ColorRgb &radiance) const;
};

#endif

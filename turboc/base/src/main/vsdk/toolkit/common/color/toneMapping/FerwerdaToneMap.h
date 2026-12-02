#ifndef __FERWERDA_TONE_MAP__
#define __FERWERDA_TONE_MAP__

#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"

// C++ port note: no `final` class specifier nor `final` methods in the legacy
// compilers
class FerwerdaToneMap : public ToneMap {
  private:
    ColorRgb scotopicWeights;
    double msf;
    double pmComp;
    double pmDisplay;
    double smComp;
    double smDisplay;
    double lda;

    static double photopicOperator(double logLa);
    static double scotopicOperator(double logLa);
    static double mesopicScaleFactor(double logLwa);
    ColorRgb map(const ColorRgb &radiance, double photopicScale, double scotopicScale) const;

  protected:
    virtual void initParameters(const ToneMappingContext &toneMapOptions);

  public:
    FerwerdaToneMap();
    virtual ~FerwerdaToneMap();

    virtual ColorRgb scaleForComputations(const ColorRgb &radiance) const;
    virtual ColorRgb scaleForDisplay(const ColorRgb &radiance) const;
};

#endif

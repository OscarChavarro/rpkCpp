#ifndef __TONE_MAP__
#define __TONE_MAP__

#include "java/lang/Math.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/Cie.h"
#include "vsdk/toolkit/tonemap/ToneMappingContext.h"

/**
Most of the functions have similar meaning as for a radiance or ray-tracing method
*/
class ToneMap {
  private:
    static ToneMap *activeToneMap;
    Cie colorSpace;
    static int gammaTableEntry(double x);
    static void recomputeGammaTable(ToneMappingContext &toneMapOptions, int index, double gamma, double epsilon);
    static ColorRgb toneMapScaleForDisplay(const ColorRgb &radiance);
    static ColorRgb *rescaleRadiance(ColorRgb in, ColorRgb *out, const ToneMappingContext &toneMapOptions);

  protected:
    /**
    Transforms luminance from cd/m^2 to lamberts. Luminance in lamberts
    is needed for example by algorithms that are based on experiments of
    Stevens and Stevens (original Tumblin-Rushmeier tone operator). The
    transformation rule comes from Glassner's book, table 13.3, seems to
    be OK.
    */
    static double tmoCandelaLambert(double a);

    /**
    Transforms luminance from lamberts to cd/m^2 to lamberts.
    */
    static double tmoLambertCandela(double a);

    const Cie &getColorSpace() const { return colorSpace; }

    /**
    Computes the parameters of the concrete operator from the context
    */
    virtual void initParameters(const ToneMappingContext &toneMapOptions) = 0;

  public:
    ToneMap();
    virtual ~ToneMap();
    void init(const ToneMappingContext &toneMapOptions);

    /**
    Knowing the display luminance "dl" this function determines the
    correct scaling value that transforms display luminance back into
    the real world luminance.
    */
    virtual ColorRgb scaleForComputations(ColorRgb radiance) const = 0;

    /**
    Full tone mapping to display values. Transforms real world luminance of
    colour specified by "radiance" into corresponding display input
    values. The result has to be clipped to <0,1> afterwards.
    */
    virtual ColorRgb scaleForDisplay(ColorRgb radiance) const = 0;

    static void setActiveToneMap(ToneMap *toneMap);
    static void toneMappingGammaCorrection(ColorRgb &rgb, const ToneMappingContext &toneMapOptions);
    static void recomputeGammaTables(ToneMappingContext &toneMapOptions, ColorRgb gamma, double epsilon);
    static ColorRgb *radianceToRgb(ColorRgb color, ColorRgb *rgb, const ToneMappingContext &toneMapOptions);
};

#endif

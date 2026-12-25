#ifndef __TONE_MAP__
#define __TONE_MAP__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"

/**
Most of the functions have similar meaning as for a radiance or ray-tracing method
*/
class ToneMap {
  private:
    /// BORROW: operator of the program, or null; its destructor sets it to null. Thread safety: not
    /// protected; set it before starting the threads that use it, and delete the operator after
    /// they end.
    static ToneMap *activeToneMapRef;
    Cie colorSpace;
    static int gammaTableEntry(double x);
    static void recomputeGammaTable(ToneMappingContext &toneMapOptions, int index, double gamma, double epsilon);
    static ColorRgb toneMapScaleForDisplay(const ColorRgb &radiance);

  protected:
    const Cie &getColorSpace() const { return colorSpace; }

    /**
    Computes the parameters of the concrete operator from the context
    */
    virtual void initParameters(const ToneMappingContext &toneMapOptions) = 0;

    /**
    Transforms luminance from cd/m^2 to lamberts: 1 L = (1 / pi) 10^4 cd/m^2.
    Luminance in lamberts is needed for example by algorithms that are based
    on experiments of Stevens and Stevens (original Tumblin-Rushmeier tone
    operator, [TUMB1993] Equation (8a)). The original RenderPark code cites
    "Glassner's book, table 13.3" for the rule, most likely A.S. Glassner,
    Principles of Digital Image Synthesis, Morgan Kaufmann, 1995.
    */
    static double tmoCandelaLambert(double a);

    /**
    Transforms luminance from lamberts to cd/m^2.
    */
    static double tmoLambertCandela(double a);

  public:
    ToneMap();
    virtual ~ToneMap();
    void init(const ToneMappingContext &toneMapOptions);

    /**
    Maps the real world colour "radiance" to the display luminance the
    operator gives it, before the division by the maximum display luminance
    and the clipping that scaleForDisplay applies. No algorithm calls it at
    present.
    */
    virtual ColorRgb scaleForComputations(const ColorRgb &radiance) const = 0;

    /**
    Full tone mapping to display values. Transforms real world luminance of
    colour specified by "radiance" into corresponding display input
    values. The result has to be clipped to <0,1> afterwards.
    */
    virtual ColorRgb scaleForDisplay(const ColorRgb &radiance) const = 0;

    /// BORROW: `toneMapRef`: operator of the caller, kept until the next call or until it is
    /// deleted; never deleted here.
    static void setActiveToneMap(ToneMap *toneMapRef);
    static ColorRgb toneMappingGammaCorrection(const ColorRgb &rgb, const ToneMappingContext &toneMapOptions);
    static void recomputeGammaTables(ToneMappingContext &toneMapOptions, ColorRgb gamma, double epsilon);
    static ColorRgb radianceToRgb(const ColorRgb &color, const ToneMappingContext &toneMapOptions);
};

#endif

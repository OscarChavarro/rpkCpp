#ifndef __TONE_MAP_OPTIONS__
#define __TONE_MAP_OPTIONS__

#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/ColorRgbOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/Vector2DdOption.h"

/**
The tone map of the images and the color space of the display
*/
class ToneMapOptions : public CommandLineOptionGroup {
  private:
    static const CommandLineChoice TONE_MAPS[];
    static const int TONE_MAP_COUNT = 5;
    // The names of RpkApplication::selectToneMapByName, by choice value
    static const char *const TONE_MAP_CLASS_NAMES[];
    static const CommandLineChoice ADAPTATIONS[];
    static const int ADAPTATION_COUNT = 3;

    ChoiceOption toneMap;
    DoubleOption brightness;
    ChoiceOption adaptation;
    DoubleOption worldAdaptationLuminance;
    DoubleOption maximumDisplayLuminance;
    DoubleOption maximumDisplayContrast;
    DoubleOption gamma;
    ColorRgbOption gammaRgb;
    Vector2DdOption red;
    Vector2DdOption green;
    Vector2DdOption blue;
    Vector2DdOption white;

  public:
    ToneMapOptions();

    /**
    The name of the tone map for `RpkApplication::selectToneMapByName`
    ("Lightness", "TumblinRushmeier", "Ward", "RevisedTR", "Ferwerda")
    */
    const char *getToneMapName() const;

    /**
    Writes the options given into the context, and recomputes its gamma
    tables
    */
    void applyTo(ToneMappingContext &context, double epsilon) const;
};

#endif

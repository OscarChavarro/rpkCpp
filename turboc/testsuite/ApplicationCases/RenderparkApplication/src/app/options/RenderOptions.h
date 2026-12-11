#ifndef __RENDER_OPTIONS__
#define __RENDER_OPTIONS__

#include "vsdk/toolkit/common/commandLineOptions/ColorRgbOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/options/RpkConfiguration.h"

/**
How the radiance solution is drawn
*/
class RenderOptions : public CommandLineOptionGroup {
  private:
    FlagOption flatShading;
    FlagOption backfaceCulling;
    FlagOption wires;
    ColorRgbOption wireColor;

  public:
    RenderOptions();

    void applyTo(RpkConfiguration &configuration) const;
};

#endif

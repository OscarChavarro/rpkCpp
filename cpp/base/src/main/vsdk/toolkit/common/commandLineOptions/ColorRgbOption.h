#ifndef __COLOR_RGB_OPTION__
#define __COLOR_RGB_OPTION__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option with three numbers, a `ColorRgb` (`--background-color R G B`),
optionally each inside an inclusive range (usually [0, 1])
*/
class ColorRgbOption : public CommandLineOption {
  private:
    ColorRgb defaultValue;
    ColorRgb value;
    bool withDefault;
    bool ranged;
    double minimum;
    double maximum;

    static void appendValue(java::StringBuilder &out, const ColorRgb &vector);

  protected:
    bool parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) override;

  public:
    ColorRgbOption(const char *name, const char *valueNames, const char *description, const ColorRgb &defaultValue);

    /**
    An option without a default value: it has a value only when given
    */
    ColorRgbOption(const char *name, const char *valueNames, const char *description);

    /**
    Components outside [minimum, maximum] are errors
    */
    void setRange(double minimum, double maximum);

    const ColorRgb &getValue() const;
    const ColorRgb &getDefaultValue() const;

    bool hasValue() const override;

    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
    void appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const override;
    java::String checkDeclaration() const override;
};

#endif

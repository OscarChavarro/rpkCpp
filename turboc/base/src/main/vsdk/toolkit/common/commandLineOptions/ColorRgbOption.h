#ifndef __COLOR_RGB_OPTION__
#define __COLOR_RGB_OPTION__

#include "vsdk/toolkit/common/VSDK.h"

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
    BOOLEAN withDefault;
    BOOLEAN ranged;
    double minimum;
    double maximum;

    static void appendValue(StringBuilder &out, const ColorRgb &vector);

  protected:
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    BOOLEAN parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics);

  public:
    /// BORROW: `nameRef`, `valueNamesRef`, `descriptionRef`: valid during the call; never deleted
    /// here.
    ColorRgbOption(const char *nameRef, const char *valueNamesRef, const char *descriptionRef, const ColorRgb &defaultValue);

    /**
    An option without a default value: it has a value only when given
    */
    /// BORROW: `nameRef`, `valueNamesRef`, `descriptionRef`: valid during the call; never deleted
    /// here.
    ColorRgbOption(const char *nameRef, const char *valueNamesRef, const char *descriptionRef);

    /**
    Components outside [minimum, maximum] are errors
    */
    void setRange(double minimum, double maximum);

    const ColorRgb &getValue() const;
    const ColorRgb &getDefaultValue() const;

    BOOLEAN hasValue() const;

    void appendDefaultValue(StringBuilder &out) const;
    void appendCurrentValue(StringBuilder &out) const;
    void appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN markdown) const;
    String checkDeclaration() const;
};

#endif

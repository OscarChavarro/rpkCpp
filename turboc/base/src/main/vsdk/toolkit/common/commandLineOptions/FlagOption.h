#ifndef __FLAG_OPTION__
#define __FLAG_OPTION__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
A boolean option without value: `--name` makes it TRUE. A negatable flag
also answers to `--no-name`, which makes it FALSE (for a flag whose default
is TRUE, or that a script may need to set to FALSE explicitly).
*/
class FlagOption : public CommandLineOption {
  private:
    BOOLEAN defaultValue;
    BOOLEAN value;
    BOOLEAN negatable;

  protected:
    BOOLEAN parseValues(const String *values, CommandLineDiagnostics &diagnostics);

  public:
    FlagOption(const char *name, const char *description, BOOLEAN defaultValue, BOOLEAN negatable);

    BOOLEAN getValue() const;
    BOOLEAN getDefaultValue() const;

    BOOLEAN isNegatable() const;
    void negate();
    void appendDefaultValue(StringBuilder &out) const;
    void appendCurrentValue(StringBuilder &out) const;
};

#endif

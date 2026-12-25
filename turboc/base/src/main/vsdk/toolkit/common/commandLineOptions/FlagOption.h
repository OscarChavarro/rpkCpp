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
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    BOOLEAN parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics);

  public:
    /// BORROW: `nameRef`, `descriptionRef`: valid during the call; never deleted here.
    FlagOption(const char *nameRef, const char *descriptionRef, BOOLEAN defaultValue, BOOLEAN negatable);

    BOOLEAN getValue() const;
    BOOLEAN getDefaultValue() const;

    BOOLEAN isNegatable() const;
    void negate();
    void appendDefaultValue(StringBuilder &out) const;
    void appendCurrentValue(StringBuilder &out) const;
};

#endif

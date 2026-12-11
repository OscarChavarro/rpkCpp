#ifndef __STRING_OPTION__
#define __STRING_OPTION__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option with one text value. Without a default (`NULL`), the option
has no value until it is given.
*/
class StringOption : public CommandLineOption {
  private:
    BOOLEAN withDefault;
    String defaultValue;
    String value;

  protected:
    BOOLEAN parseValues(const String *values, CommandLineDiagnostics &diagnostics);

  public:
    StringOption(const char *name, const char *valueName, const char *description, const char *defaultValue);

    const String &getValue() const;
    BOOLEAN hasDefaultValue() const;

    BOOLEAN hasValue() const;
    void appendDefaultValue(StringBuilder &out) const;
    void appendCurrentValue(StringBuilder &out) const;
};

#endif

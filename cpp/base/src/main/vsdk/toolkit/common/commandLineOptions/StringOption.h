#ifndef __STRING_OPTION__
#define __STRING_OPTION__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option with one text value. Without a default (`nullptr`), the option
has no value until it is given.
*/
class StringOption : public CommandLineOption {
  private:
    bool withDefault;
    java::String defaultValue;
    java::String value;

  protected:
    bool parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) override;

  public:
    StringOption(const char *name, const char *valueName, const char *description, const char *defaultValue);

    const java::String &getValue() const;
    bool hasDefaultValue() const;

    bool hasValue() const override;
    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
};

#endif

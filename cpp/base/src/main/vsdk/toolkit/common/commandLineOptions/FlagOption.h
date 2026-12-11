#ifndef __FLAG_OPTION__
#define __FLAG_OPTION__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
A boolean option without value: `--name` makes it true. A negatable flag
also answers to `--no-name`, which makes it false (for a flag whose default
is true, or that a script may need to set to false explicitly).
*/
class FlagOption : public CommandLineOption {
  private:
    bool defaultValue;
    bool value;
    bool negatable;

  protected:
    bool parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) override;

  public:
    FlagOption(const char *name, const char *description, bool defaultValue, bool negatable);

    bool getValue() const;
    bool getDefaultValue() const;

    bool isNegatable() const override;
    void negate() override;
    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
};

#endif

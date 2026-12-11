#ifndef __DOUBLE_OPTION__
#define __DOUBLE_OPTION__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option with one `double` value, optionally inside an inclusive range.
Values are written as Java's `Double.toString` writes them, the shortest
text that reads back as the same number.
*/
class DoubleOption : public CommandLineOption {
  private:
    double defaultValue;
    double value;
    bool ranged;
    double minimum;
    double maximum;
    bool bounded;

  protected:
    bool parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) override;

  public:
    DoubleOption(const char *name, const char *valueName, const char *description, double defaultValue);

    /**
    Values outside [minimum, maximum] are errors
    */
    void setRange(double minimum, double maximum);

    /**
    Values below the minimum are errors (no maximum)
    */
    void setMinimum(double minimum);

    double getValue() const;
    double getDefaultValue() const;

    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
    void appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const override;
    java::String checkDeclaration() const override;
};

#endif

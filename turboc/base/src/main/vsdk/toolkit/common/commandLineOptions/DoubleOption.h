#ifndef __DOUBLE_OPTION__
#define __DOUBLE_OPTION__

#include "vsdk/toolkit/common/VSDK.h"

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
    BOOLEAN ranged;
    double minimum;
    double maximum;
    BOOLEAN bounded;

  protected:
    BOOLEAN parseValues(const String *values, CommandLineDiagnostics &diagnostics);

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

    void appendDefaultValue(StringBuilder &out) const;
    void appendCurrentValue(StringBuilder &out) const;
    void appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN markdown) const;
    String checkDeclaration() const;
};

#endif

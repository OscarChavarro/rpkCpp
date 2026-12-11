#ifndef __INTEGER_OPTION__
#define __INTEGER_OPTION__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option with one `int` value, optionally inside an inclusive range
*/
class IntegerOption : public CommandLineOption {
  private:
    int defaultValue;
    int value;
    BOOLEAN ranged;
    int minimum;
    int maximum;
    BOOLEAN bounded;

  protected:
    BOOLEAN parseValues(const String *values, CommandLineDiagnostics &diagnostics);

  public:
    IntegerOption(const char *name, const char *valueName, const char *description, int defaultValue);

    /**
    Values outside [minimum, maximum] are errors
    */
    void setRange(int minimum, int maximum);

    /**
    Values below the minimum are errors (no maximum)
    */
    void setMinimum(int minimum);

    int getValue() const;
    int getDefaultValue() const;

    void appendDefaultValue(StringBuilder &out) const;
    void appendCurrentValue(StringBuilder &out) const;
    void appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN markdown) const;
    String checkDeclaration() const;
};

#endif

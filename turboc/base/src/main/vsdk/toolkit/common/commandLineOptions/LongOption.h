#ifndef __LONG_OPTION__
#define __LONG_OPTION__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option with one `long` value, optionally inside an inclusive range
*/
class LongOption : public CommandLineOption {
  private:
    long defaultValue;
    long value;
    BOOLEAN ranged;
    long minimum;
    long maximum;
    BOOLEAN bounded;

  protected:
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    BOOLEAN parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics);

  public:
    /// BORROW: `nameRef`, `valueNameRef`, `descriptionRef`: valid during the call; never deleted
    /// here.
    LongOption(const char *nameRef, const char *valueNameRef, const char *descriptionRef, long defaultValue);

    /**
    Values outside [minimum, maximum] are errors
    */
    void setRange(long minimum, long maximum);

    /**
    Values below the minimum are errors (no maximum)
    */
    void setMinimum(long minimum);

    long getValue() const;
    long getDefaultValue() const;

    void appendDefaultValue(StringBuilder &out) const;
    void appendCurrentValue(StringBuilder &out) const;
    void appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN markdown) const;
    String checkDeclaration() const;
};

#endif

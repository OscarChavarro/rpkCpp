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
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    BOOLEAN parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics);

  public:
    /// BORROW: `nameRef`, `valueNameRef`, `descriptionRef`, `defaultValueRef`: valid during the
    /// call; never deleted here.
    StringOption(const char *nameRef, const char *valueNameRef, const char *descriptionRef, const char *defaultValueRef);

    const String &getValue() const;
    BOOLEAN hasDefaultValue() const;

    BOOLEAN hasValue() const;
    void appendDefaultValue(StringBuilder &out) const;
    void appendCurrentValue(StringBuilder &out) const;
};

#endif

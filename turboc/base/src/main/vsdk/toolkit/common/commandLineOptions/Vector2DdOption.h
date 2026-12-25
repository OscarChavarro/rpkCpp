#ifndef __VECTOR2DD_OPTION__
#define __VECTOR2DD_OPTION__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option with two numbers, a `Vector2Dd` (`--color-space-red X Y`),
optionally each inside an inclusive range
*/
class Vector2DdOption : public CommandLineOption {
  private:
    Vector2Dd defaultValue;
    Vector2Dd value;
    BOOLEAN ranged;
    double minimum;
    double maximum;

    static void appendValue(StringBuilder &out, const Vector2Dd &vector);

  protected:
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    BOOLEAN parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics);

  public:
    /// BORROW: `nameRef`, `valueNamesRef`, `descriptionRef`: valid during the call; never deleted
    /// here.
    Vector2DdOption(const char *nameRef, const char *valueNamesRef, const char *descriptionRef, const Vector2Dd &defaultValue);

    /**
    Components outside [minimum, maximum] are errors
    */
    void setRange(double minimum, double maximum);

    const Vector2Dd &getValue() const;
    const Vector2Dd &getDefaultValue() const;

    void appendDefaultValue(StringBuilder &out) const;
    void appendCurrentValue(StringBuilder &out) const;
    void appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN markdown) const;
    String checkDeclaration() const;
};

#endif

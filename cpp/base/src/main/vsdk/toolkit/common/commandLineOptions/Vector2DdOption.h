#ifndef __VECTOR2DD_OPTION__
#define __VECTOR2DD_OPTION__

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
    bool ranged;
    double minimum;
    double maximum;

    static void appendValue(java::StringBuilder &out, const Vector2Dd &vector);

  protected:
    bool parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) override;

  public:
    Vector2DdOption(const char *name, const char *valueNames, const char *description, const Vector2Dd &defaultValue);

    /**
    Components outside [minimum, maximum] are errors
    */
    void setRange(double minimum, double maximum);

    const Vector2Dd &getValue() const;
    const Vector2Dd &getDefaultValue() const;

    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
    void appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const override;
    java::String checkDeclaration() const override;
};

#endif

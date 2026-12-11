#ifndef __VECTOR3DD_OPTION__
#define __VECTOR3DD_OPTION__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option with three numbers, a `Vector3Dd` (`--camera-position X Y Z`),
optionally each inside an inclusive range
*/
class Vector3DdOption : public CommandLineOption {
  private:
    Vector3Dd defaultValue;
    Vector3Dd value;
    bool ranged;
    double minimum;
    double maximum;

    static void appendValue(java::StringBuilder &out, const Vector3Dd &vector);

  protected:
    bool parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) override;

  public:
    Vector3DdOption(const char *name, const char *valueNames, const char *description, const Vector3Dd &defaultValue);

    /**
    Components outside [minimum, maximum] are errors
    */
    void setRange(double minimum, double maximum);

    const Vector3Dd &getValue() const;
    const Vector3Dd &getDefaultValue() const;

    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
    void appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const override;
    java::String checkDeclaration() const override;
};

#endif

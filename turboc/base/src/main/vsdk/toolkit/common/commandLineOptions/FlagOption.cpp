#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"

FlagOption::FlagOption(const char *nameRef, const char *descriptionRef, BOOLEAN defaultValue, BOOLEAN negatable):
    CommandLineOption(nameRef, 0, "", descriptionRef),
    defaultValue(defaultValue),
    value(defaultValue),
    negatable(negatable)
{
}

BOOLEAN
FlagOption::parseValues(const String * /*values*/, CommandLineDiagnostics & /*diagnostics*/) {
    value = TRUE;
    return TRUE;
}

BOOLEAN
FlagOption::getValue() const {
    return value;
}

BOOLEAN
FlagOption::getDefaultValue() const {
    return defaultValue;
}

BOOLEAN
FlagOption::isNegatable() const {
    return negatable;
}

void
FlagOption::negate() {
    value = FALSE;
    markGiven();
}

/**
A flag has no value text: the help says whether it is on by default
*/
void
FlagOption::appendDefaultValue(StringBuilder &out) const {
    out.append(defaultValue ? "on" : "off");
}

void
FlagOption::appendCurrentValue(StringBuilder &out) const {
    out.append(value ? "on" : "off");
}

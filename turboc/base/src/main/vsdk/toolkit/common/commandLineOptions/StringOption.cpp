#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

StringOption::StringOption(const char *name, const char *valueName, const char *description, const char *defaultValue):
    CommandLineOption(name, 1, valueName, description),
    withDefault(defaultValue != NULL),
    defaultValue(defaultValue == NULL ? "" : defaultValue),
    value(defaultValue == NULL ? "" : defaultValue)
{
}

BOOLEAN
StringOption::parseValues(const String *values, CommandLineDiagnostics & /*diagnostics*/) {
    value = values[0];
    return TRUE;
}

const String &
StringOption::getValue() const {
    return value;
}

BOOLEAN
StringOption::hasDefaultValue() const {
    return withDefault;
}

BOOLEAN
StringOption::hasValue() const {
    return withDefault || isGiven();
}

void
StringOption::appendDefaultValue(StringBuilder &out) const {
    if ( withDefault ) {
        out.append(defaultValue);
    }
}

void
StringOption::appendCurrentValue(StringBuilder &out) const {
    out.append(value);
}

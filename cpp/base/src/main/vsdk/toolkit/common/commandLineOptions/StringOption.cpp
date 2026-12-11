#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

StringOption::StringOption(const char *name, const char *valueName, const char *description, const char *defaultValue):
    CommandLineOption(name, 1, valueName, description),
    withDefault(defaultValue != nullptr),
    defaultValue(defaultValue == nullptr ? "" : defaultValue),
    value(defaultValue == nullptr ? "" : defaultValue)
{
}

bool
StringOption::parseValues(const java::String *values, CommandLineDiagnostics & /*diagnostics*/) {
    value = values[0];
    return true;
}

const java::String &
StringOption::getValue() const {
    return value;
}

bool
StringOption::hasDefaultValue() const {
    return withDefault;
}

bool
StringOption::hasValue() const {
    return withDefault || isGiven();
}

void
StringOption::appendDefaultValue(java::StringBuilder &out) const {
    if ( withDefault ) {
        out.append(defaultValue);
    }
}

void
StringOption::appendCurrentValue(java::StringBuilder &out) const {
    out.append(value);
}

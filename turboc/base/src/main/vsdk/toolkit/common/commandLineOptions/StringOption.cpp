#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

StringOption::StringOption(const char *nameRef, const char *valueNameRef, const char *descriptionRef, const char *defaultValueRef):
    CommandLineOption(nameRef, 1, valueNameRef, descriptionRef),
    withDefault(defaultValueRef != NULL),
    defaultValue(defaultValueRef == NULL ? "" : defaultValueRef),
    value(defaultValueRef == NULL ? "" : defaultValueRef)
{
}

BOOLEAN
StringOption::parseValues(const String *valuesRef, CommandLineDiagnostics & /*diagnostics*/) {
    value = valuesRef[0];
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

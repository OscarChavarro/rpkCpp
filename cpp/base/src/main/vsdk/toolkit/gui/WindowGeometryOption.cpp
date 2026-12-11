#include "vsdk/toolkit/gui/WindowGeometryOption.h"

WindowGeometryOption::WindowGeometryOption(const char *name, const char *description, const WindowGeometry &defaultValue):
    CommandLineOption(name, 1, "WxH+X+Y", description),
    defaultValue(defaultValue),
    value(defaultValue)
{
}

bool
WindowGeometryOption::parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) {
    WindowGeometry parsed;
    if ( !WindowGeometry::parse(values[0], &parsed) ) {
        reportValueError(diagnostics, java::String("'") + values[0]
            + "' is not a geometry (WIDTHxHEIGHT+X+Y, any part may be missing)");
        return false;
    }
    value = parsed;
    return true;
}

const WindowGeometry &
WindowGeometryOption::getValue() const {
    return value;
}

const WindowGeometry &
WindowGeometryOption::getDefaultValue() const {
    return defaultValue;
}

bool
WindowGeometryOption::hasValue() const {
    return isGiven() || !defaultValue.toString().isEmpty();
}

void
WindowGeometryOption::appendDefaultValue(java::StringBuilder &out) const {
    out.append(defaultValue.toString());
}

void
WindowGeometryOption::appendCurrentValue(java::StringBuilder &out) const {
    out.append(value.toString());
}

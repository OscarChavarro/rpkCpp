#include "java/lang/Double.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"
#include "vsdk/toolkit/common/commandLineOptions/ColorRgbOption.h"

ColorRgbOption::ColorRgbOption(const char *name, const char *valueNames, const char *description, const ColorRgb &defaultValue):
    CommandLineOption(name, 3, valueNames, description),
    defaultValue(defaultValue),
    value(defaultValue),
    withDefault(true),
    ranged(false),
    minimum(0.0),
    maximum(0.0)
{
}

ColorRgbOption::ColorRgbOption(const char *name, const char *valueNames, const char *description):
    CommandLineOption(name, 3, valueNames, description),
    defaultValue(0.0, 0.0, 0.0),
    value(0.0, 0.0, 0.0),
    withDefault(false),
    ranged(false),
    minimum(0.0),
    maximum(0.0)
{
}

bool
ColorRgbOption::hasValue() const {
    return withDefault || isGiven();
}

void
ColorRgbOption::setRange(double minimumValue, double maximumValue) {
    ranged = true;
    minimum = minimumValue;
    maximum = maximumValue;
}

bool
ColorRgbOption::parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) {
    double components[3];
    const int wrong = CommandLineValueParser::parseDoubles(values, 3, components);
    if ( wrong >= 0 ) {
        reportValueError(diagnostics, java::String("'") + values[wrong] + "' is not a number");
        return false;
    }
    for ( int i = 0; ranged && i < 3; i++ ) {
        if ( components[i] < minimum || components[i] > maximum ) {
            reportValueError(diagnostics, values[i] + " is outside [" + java::Double::toString(minimum) + ", "
                + java::Double::toString(maximum) + "]");
            return false;
        }
    }
    value = ColorRgb(components[0], components[1], components[2]);
    return true;
}

const ColorRgb &
ColorRgbOption::getValue() const {
    return value;
}

const ColorRgb &
ColorRgbOption::getDefaultValue() const {
    return defaultValue;
}

void
ColorRgbOption::appendValue(java::StringBuilder &out, const ColorRgb &vector) {
    const double components[3] = {vector.getR(), vector.getG(), vector.getB()};
    for ( int i = 0; i < 3; i++ ) {
        if ( i > 0 ) {
            out.append(' ');
        }
        out.append(java::Double::toString(components[i]));
    }
}

void
ColorRgbOption::appendDefaultValue(java::StringBuilder &out) const {
    if ( withDefault ) {
        appendValue(out, defaultValue);
    }
}

void
ColorRgbOption::appendCurrentValue(java::StringBuilder &out) const {
    appendValue(out, value);
}

void
ColorRgbOption::appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool /*markdown*/) const {
    if ( ranged ) {
        out.append(indent);
        out.append("Range of each value: ");
        out.append(java::Double::toString(minimum));
        out.append(" to ");
        out.append(java::Double::toString(maximum));
        out.append(".\n");
    }
}

java::String
ColorRgbOption::checkDeclaration() const {
    const double components[3] = {defaultValue.getR(), defaultValue.getG(), defaultValue.getB()};
    for ( int i = 0; withDefault && ranged && i < 3; i++ ) {
        if ( components[i] < minimum || components[i] > maximum ) {
            return java::String("default value outside its range");
        }
    }
    return java::String("");
}

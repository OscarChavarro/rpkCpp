#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"
#include "vsdk/toolkit/common/commandLineOptions/ColorRgbOption.h"

ColorRgbOption::ColorRgbOption(const char *name, const char *valueNames, const char *description, const ColorRgb &defaultValue):
    CommandLineOption(name, 3, valueNames, description),
    defaultValue(defaultValue),
    value(defaultValue),
    withDefault(TRUE),
    ranged(FALSE),
    minimum(0.0),
    maximum(0.0)
{
}

ColorRgbOption::ColorRgbOption(const char *name, const char *valueNames, const char *description):
    CommandLineOption(name, 3, valueNames, description),
    defaultValue(0.0, 0.0, 0.0),
    value(0.0, 0.0, 0.0),
    withDefault(FALSE),
    ranged(FALSE),
    minimum(0.0),
    maximum(0.0)
{
}

BOOLEAN
ColorRgbOption::hasValue() const {
    return withDefault || isGiven();
}

void
ColorRgbOption::setRange(double minimumValue, double maximumValue) {
    ranged = TRUE;
    minimum = minimumValue;
    maximum = maximumValue;
}

BOOLEAN
ColorRgbOption::parseValues(const String *values, CommandLineDiagnostics &diagnostics) {
    double components[3];
    const int wrong = CommandLineValueParser::parseDoubles(values, 3, components);
    if ( wrong >= 0 ) {
        reportValueError(diagnostics, String("'") + values[wrong] + "' is not a number");
        return FALSE;
    }
    for ( int i = 0; ranged && i < 3; i++ ) {
        if ( components[i] < minimum || components[i] > maximum ) {
            reportValueError(diagnostics, values[i] + " is outside [" + Double::toString(minimum) + ", "
                + Double::toString(maximum) + "]");
            return FALSE;
        }
    }
    value = ColorRgb(components[0], components[1], components[2]);
    return TRUE;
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
ColorRgbOption::appendValue(StringBuilder &out, const ColorRgb &vector) {
    const double components[3] = {vector.getR(), vector.getG(), vector.getB()};
    for ( int i = 0; i < 3; i++ ) {
        if ( i > 0 ) {
            out.append(' ');
        }
        out.append(Double::toString(components[i]));
    }
}

void
ColorRgbOption::appendDefaultValue(StringBuilder &out) const {
    if ( withDefault ) {
        appendValue(out, defaultValue);
    }
}

void
ColorRgbOption::appendCurrentValue(StringBuilder &out) const {
    appendValue(out, value);
}

void
ColorRgbOption::appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN /*markdown*/) const {
    if ( ranged ) {
        out.append(indent);
        out.append("Range of each value: ");
        out.append(Double::toString(minimum));
        out.append(" to ");
        out.append(Double::toString(maximum));
        out.append(".\n");
    }
}

String
ColorRgbOption::checkDeclaration() const {
    const double components[3] = {defaultValue.getR(), defaultValue.getG(), defaultValue.getB()};
    for ( int i = 0; withDefault && ranged && i < 3; i++ ) {
        if ( components[i] < minimum || components[i] > maximum ) {
            return String("default value outside its range");
        }
    }
    return String("");
}

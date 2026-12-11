#include "java/lang/Double.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"

DoubleOption::DoubleOption(const char *name, const char *valueName, const char *description, double defaultValue):
    CommandLineOption(name, 1, valueName, description),
    defaultValue(defaultValue),
    value(defaultValue),
    ranged(false),
    minimum(0.0),
    maximum(0.0),
    bounded(false)
{
}

void
DoubleOption::setRange(double minimumValue, double maximumValue) {
    ranged = true;
    bounded = true;
    minimum = minimumValue;
    maximum = maximumValue;
}

void
DoubleOption::setMinimum(double minimumValue) {
    ranged = true;
    bounded = false;
    minimum = minimumValue;
}

bool
DoubleOption::parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) {
    double parsed = 0.0;
    if ( !CommandLineValueParser::parseDouble(values[0], &parsed) ) {
        reportValueError(diagnostics, java::String("'") + values[0] + "' is not a number");
        return false;
    }
    if ( ranged && (parsed < minimum || (bounded && parsed > maximum)) ) {
        if ( !bounded ) {
            reportValueError(diagnostics, values[0] + " is less than " + java::Double::toString(minimum));
            return false;
        }
        reportValueError(diagnostics, values[0] + " is outside [" + java::Double::toString(minimum) + ", "
            + java::Double::toString(maximum) + "]");
        return false;
    }
    value = parsed;
    return true;
}

double
DoubleOption::getValue() const {
    return value;
}

double
DoubleOption::getDefaultValue() const {
    return defaultValue;
}

void
DoubleOption::appendDefaultValue(java::StringBuilder &out) const {
    out.append(java::Double::toString(defaultValue));
}

void
DoubleOption::appendCurrentValue(java::StringBuilder &out) const {
    out.append(java::Double::toString(value));
}

void
DoubleOption::appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool /*markdown*/) const {
    if ( ranged ) {
        out.append(indent);
        if ( !bounded ) {
            out.append("Minimum: ");
            out.append(java::Double::toString(minimum));
            out.append(".\n");
            return;
        }
        out.append("Range: ");
        out.append(java::Double::toString(minimum));
        out.append(" to ");
        out.append(java::Double::toString(maximum));
        out.append(".\n");
    }
}

java::String
DoubleOption::checkDeclaration() const {
    if ( ranged && (defaultValue < minimum || (bounded && defaultValue > maximum)) ) {
        return java::String("default value outside its range");
    }
    return java::String("");
}

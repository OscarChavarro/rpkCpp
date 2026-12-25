#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"

DoubleOption::DoubleOption(const char *nameRef, const char *valueNameRef, const char *descriptionRef, double defaultValue):
    CommandLineOption(nameRef, 1, valueNameRef, descriptionRef),
    defaultValue(defaultValue),
    value(defaultValue),
    ranged(FALSE),
    minimum(0.0),
    maximum(0.0),
    bounded(FALSE)
{
}

void
DoubleOption::setRange(double minimumValue, double maximumValue) {
    ranged = TRUE;
    bounded = TRUE;
    minimum = minimumValue;
    maximum = maximumValue;
}

void
DoubleOption::setMinimum(double minimumValue) {
    ranged = TRUE;
    bounded = FALSE;
    minimum = minimumValue;
}

BOOLEAN
DoubleOption::parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics) {
    double parsed = 0.0;
    if ( !CommandLineValueParser::parseDouble(valuesRef[0], &parsed) ) {
        reportValueError(diagnostics, String("'") + valuesRef[0] + "' is not a number");
        return FALSE;
    }
    if ( ranged && (parsed < minimum || (bounded && parsed > maximum)) ) {
        if ( !bounded ) {
            reportValueError(diagnostics, valuesRef[0] + " is less than " + Double::toString(minimum));
            return FALSE;
        }
        reportValueError(diagnostics, valuesRef[0] + " is outside [" + Double::toString(minimum) + ", "
            + Double::toString(maximum) + "]");
        return FALSE;
    }
    value = parsed;
    return TRUE;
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
DoubleOption::appendDefaultValue(StringBuilder &out) const {
    out.append(Double::toString(defaultValue));
}

void
DoubleOption::appendCurrentValue(StringBuilder &out) const {
    out.append(Double::toString(value));
}

void
DoubleOption::appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN /*markdown*/) const {
    if ( ranged ) {
        out.append(indent);
        if ( !bounded ) {
            out.append("Minimum: ");
            out.append(Double::toString(minimum));
            out.append(".\n");
            return;
        }
        out.append("Range: ");
        out.append(Double::toString(minimum));
        out.append(" to ");
        out.append(Double::toString(maximum));
        out.append(".\n");
    }
}

String
DoubleOption::checkDeclaration() const {
    if ( ranged && (defaultValue < minimum || (bounded && defaultValue > maximum)) ) {
        return String("default value outside its range");
    }
    return String("");
}

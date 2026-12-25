#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"
#include "vsdk/toolkit/common/commandLineOptions/LongOption.h"

LongOption::LongOption(const char *nameRef, const char *valueNameRef, const char *descriptionRef, long defaultValue):
    CommandLineOption(nameRef, 1, valueNameRef, descriptionRef),
    defaultValue(defaultValue),
    value(defaultValue),
    ranged(FALSE),
    minimum(0),
    maximum(0),
    bounded(FALSE)
{
}

void
LongOption::setRange(long minimumValue, long maximumValue) {
    ranged = TRUE;
    bounded = TRUE;
    minimum = minimumValue;
    maximum = maximumValue;
}

void
LongOption::setMinimum(long minimumValue) {
    ranged = TRUE;
    bounded = FALSE;
    minimum = minimumValue;
}

BOOLEAN
LongOption::parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics) {
    long parsed = 0;
    if ( !CommandLineValueParser::parseLong(valuesRef[0], &parsed) ) {
        reportValueError(diagnostics, String("'") + valuesRef[0] + "' is not an integer");
        return FALSE;
    }
    if ( ranged && (parsed < minimum || (bounded && parsed > maximum)) ) {
        StringBuilder problem;
        problem.append(valuesRef[0]);
        if ( !bounded ) {
            problem.append(" is less than ");
            problem.append(minimum);
            reportValueError(diagnostics, problem.toString());
            return FALSE;
        }
        problem.append(" is outside [");
        problem.append(minimum);
        problem.append(", ");
        problem.append(maximum);
        problem.append("]");
        reportValueError(diagnostics, problem.toString());
        return FALSE;
    }
    value = parsed;
    return TRUE;
}

long
LongOption::getValue() const {
    return value;
}

long
LongOption::getDefaultValue() const {
    return defaultValue;
}

void
LongOption::appendDefaultValue(StringBuilder &out) const {
    out.append(defaultValue);
}

void
LongOption::appendCurrentValue(StringBuilder &out) const {
    out.append(value);
}

void
LongOption::appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN /*markdown*/) const {
    if ( ranged ) {
        out.append(indent);
        if ( !bounded ) {
            out.append("Minimum: ");
            out.append(minimum);
            out.append(".\n");
            return;
        }
        out.append("Range: ");
        out.append(minimum);
        out.append(" to ");
        out.append(maximum);
        out.append(".\n");
    }
}

String
LongOption::checkDeclaration() const {
    if ( ranged && (defaultValue < minimum || (bounded && defaultValue > maximum)) ) {
        return String("default value outside its range");
    }
    return String("");
}

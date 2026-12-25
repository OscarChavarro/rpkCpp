#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"

IntegerOption::IntegerOption(const char *nameRef, const char *valueNameRef, const char *descriptionRef, int defaultValue):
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
IntegerOption::setRange(int minimumValue, int maximumValue) {
    ranged = TRUE;
    bounded = TRUE;
    minimum = minimumValue;
    maximum = maximumValue;
}

void
IntegerOption::setMinimum(int minimumValue) {
    ranged = TRUE;
    bounded = FALSE;
    minimum = minimumValue;
}

BOOLEAN
IntegerOption::parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics) {
    int parsed = 0;
    if ( !CommandLineValueParser::parseInteger(valuesRef[0], &parsed) ) {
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

int
IntegerOption::getValue() const {
    return value;
}

int
IntegerOption::getDefaultValue() const {
    return defaultValue;
}

void
IntegerOption::appendDefaultValue(StringBuilder &out) const {
    out.append(defaultValue);
}

void
IntegerOption::appendCurrentValue(StringBuilder &out) const {
    out.append(value);
}

void
IntegerOption::appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN /*markdown*/) const {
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
IntegerOption::checkDeclaration() const {
    if ( ranged && (defaultValue < minimum || (bounded && defaultValue > maximum)) ) {
        return String("default value outside its range");
    }
    return String("");
}

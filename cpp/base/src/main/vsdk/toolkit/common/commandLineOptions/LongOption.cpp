#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"
#include "vsdk/toolkit/common/commandLineOptions/LongOption.h"

LongOption::LongOption(const char *name, const char *valueName, const char *description, long defaultValue):
    CommandLineOption(name, 1, valueName, description),
    defaultValue(defaultValue),
    value(defaultValue),
    ranged(false),
    minimum(0),
    maximum(0),
    bounded(false)
{
}

void
LongOption::setRange(long minimumValue, long maximumValue) {
    ranged = true;
    bounded = true;
    minimum = minimumValue;
    maximum = maximumValue;
}

void
LongOption::setMinimum(long minimumValue) {
    ranged = true;
    bounded = false;
    minimum = minimumValue;
}

bool
LongOption::parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) {
    long parsed = 0;
    if ( !CommandLineValueParser::parseLong(values[0], &parsed) ) {
        reportValueError(diagnostics, java::String("'") + values[0] + "' is not an integer");
        return false;
    }
    if ( ranged && (parsed < minimum || (bounded && parsed > maximum)) ) {
        java::StringBuilder problem;
        problem.append(values[0]);
        if ( !bounded ) {
            problem.append(" is less than ");
            problem.append(minimum);
            reportValueError(diagnostics, problem.toString());
            return false;
        }
        problem.append(" is outside [");
        problem.append(minimum);
        problem.append(", ");
        problem.append(maximum);
        problem.append("]");
        reportValueError(diagnostics, problem.toString());
        return false;
    }
    value = parsed;
    return true;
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
LongOption::appendDefaultValue(java::StringBuilder &out) const {
    out.append(defaultValue);
}

void
LongOption::appendCurrentValue(java::StringBuilder &out) const {
    out.append(value);
}

void
LongOption::appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool /*markdown*/) const {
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

java::String
LongOption::checkDeclaration() const {
    if ( ranged && (defaultValue < minimum || (bounded && defaultValue > maximum)) ) {
        return java::String("default value outside its range");
    }
    return java::String("");
}

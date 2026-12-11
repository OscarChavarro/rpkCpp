#include "java/lang/Double.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"
#include "vsdk/toolkit/common/commandLineOptions/Vector2DdOption.h"

Vector2DdOption::Vector2DdOption(const char *name, const char *valueNames, const char *description, const Vector2Dd &defaultValue):
    CommandLineOption(name, 2, valueNames, description),
    defaultValue(defaultValue),
    value(defaultValue),
    ranged(false),
    minimum(0.0),
    maximum(0.0)
{
}

void
Vector2DdOption::setRange(double minimumValue, double maximumValue) {
    ranged = true;
    minimum = minimumValue;
    maximum = maximumValue;
}

bool
Vector2DdOption::parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) {
    double components[2];
    const int wrong = CommandLineValueParser::parseDoubles(values, 2, components);
    if ( wrong >= 0 ) {
        reportValueError(diagnostics, java::String("'") + values[wrong] + "' is not a number");
        return false;
    }
    for ( int i = 0; ranged && i < 2; i++ ) {
        if ( components[i] < minimum || components[i] > maximum ) {
            reportValueError(diagnostics, values[i] + " is outside [" + java::Double::toString(minimum) + ", "
                + java::Double::toString(maximum) + "]");
            return false;
        }
    }
    value = Vector2Dd(components[0], components[1]);
    return true;
}

const Vector2Dd &
Vector2DdOption::getValue() const {
    return value;
}

const Vector2Dd &
Vector2DdOption::getDefaultValue() const {
    return defaultValue;
}

void
Vector2DdOption::appendValue(java::StringBuilder &out, const Vector2Dd &vector) {
    const double components[2] = {vector.x, vector.y};
    for ( int i = 0; i < 2; i++ ) {
        if ( i > 0 ) {
            out.append(' ');
        }
        out.append(java::Double::toString(components[i]));
    }
}

void
Vector2DdOption::appendDefaultValue(java::StringBuilder &out) const {
    appendValue(out, defaultValue);
}

void
Vector2DdOption::appendCurrentValue(java::StringBuilder &out) const {
    appendValue(out, value);
}

void
Vector2DdOption::appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool /*markdown*/) const {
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
Vector2DdOption::checkDeclaration() const {
    const double components[2] = {defaultValue.x, defaultValue.y};
    for ( int i = 0; ranged && i < 2; i++ ) {
        if ( components[i] < minimum || components[i] > maximum ) {
            return java::String("default value outside its range");
        }
    }
    return java::String("");
}

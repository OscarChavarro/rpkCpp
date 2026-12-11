#include "java/lang/Double.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"
#include "vsdk/toolkit/common/commandLineOptions/Vector3DdOption.h"

Vector3DdOption::Vector3DdOption(const char *name, const char *valueNames, const char *description, const Vector3Dd &defaultValue):
    CommandLineOption(name, 3, valueNames, description),
    defaultValue(defaultValue),
    value(defaultValue),
    ranged(false),
    minimum(0.0),
    maximum(0.0)
{
}

void
Vector3DdOption::setRange(double minimumValue, double maximumValue) {
    ranged = true;
    minimum = minimumValue;
    maximum = maximumValue;
}

bool
Vector3DdOption::parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) {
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
    value = Vector3Dd(components[0], components[1], components[2]);
    return true;
}

const Vector3Dd &
Vector3DdOption::getValue() const {
    return value;
}

const Vector3Dd &
Vector3DdOption::getDefaultValue() const {
    return defaultValue;
}

void
Vector3DdOption::appendValue(java::StringBuilder &out, const Vector3Dd &vector) {
    const double components[3] = {vector.x(), vector.y(), vector.z()};
    for ( int i = 0; i < 3; i++ ) {
        if ( i > 0 ) {
            out.append(' ');
        }
        out.append(java::Double::toString(components[i]));
    }
}

void
Vector3DdOption::appendDefaultValue(java::StringBuilder &out) const {
    appendValue(out, defaultValue);
}

void
Vector3DdOption::appendCurrentValue(java::StringBuilder &out) const {
    appendValue(out, value);
}

void
Vector3DdOption::appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool /*markdown*/) const {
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
Vector3DdOption::checkDeclaration() const {
    const double components[3] = {defaultValue.x(), defaultValue.y(), defaultValue.z()};
    for ( int i = 0; ranged && i < 3; i++ ) {
        if ( components[i] < minimum || components[i] > maximum ) {
            return java::String("default value outside its range");
        }
    }
    return java::String("");
}

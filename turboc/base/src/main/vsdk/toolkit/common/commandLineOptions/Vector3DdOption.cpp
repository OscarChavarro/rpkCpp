#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"
#include "vsdk/toolkit/common/commandLineOptions/Vector3DdOption.h"

Vector3DdOption::Vector3DdOption(const char *nameRef, const char *valueNamesRef, const char *descriptionRef, const Vector3Dd &defaultValue):
    CommandLineOption(nameRef, 3, valueNamesRef, descriptionRef),
    defaultValue(defaultValue),
    value(defaultValue),
    ranged(FALSE),
    minimum(0.0),
    maximum(0.0)
{
}

void
Vector3DdOption::setRange(double minimumValue, double maximumValue) {
    ranged = TRUE;
    minimum = minimumValue;
    maximum = maximumValue;
}

BOOLEAN
Vector3DdOption::parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics) {
    double components[3];
    const int wrong = CommandLineValueParser::parseDoubles(valuesRef, 3, components);
    if ( wrong >= 0 ) {
        reportValueError(diagnostics, String("'") + valuesRef[wrong] + "' is not a number");
        return FALSE;
    }
    for ( int i = 0; ranged && i < 3; i++ ) {
        if ( components[i] < minimum || components[i] > maximum ) {
            reportValueError(diagnostics, valuesRef[i] + " is outside [" + Double::toString(minimum) + ", "
                + Double::toString(maximum) + "]");
            return FALSE;
        }
    }
    value = Vector3Dd(components[0], components[1], components[2]);
    return TRUE;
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
Vector3DdOption::appendValue(StringBuilder &out, const Vector3Dd &vector) {
    const double components[3] = {vector.x(), vector.y(), vector.z()};
    for ( int i = 0; i < 3; i++ ) {
        if ( i > 0 ) {
            out.append(' ');
        }
        out.append(Double::toString(components[i]));
    }
}

void
Vector3DdOption::appendDefaultValue(StringBuilder &out) const {
    appendValue(out, defaultValue);
}

void
Vector3DdOption::appendCurrentValue(StringBuilder &out) const {
    appendValue(out, value);
}

void
Vector3DdOption::appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN /*markdown*/) const {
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
Vector3DdOption::checkDeclaration() const {
    const double components[3] = {defaultValue.x(), defaultValue.y(), defaultValue.z()};
    for ( int i = 0; ranged && i < 3; i++ ) {
        if ( components[i] < minimum || components[i] > maximum ) {
            return String("default value outside its range");
        }
    }
    return String("");
}

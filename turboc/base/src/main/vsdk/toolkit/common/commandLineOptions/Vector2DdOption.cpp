#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"
#include "vsdk/toolkit/common/commandLineOptions/Vector2DdOption.h"

Vector2DdOption::Vector2DdOption(const char *nameRef, const char *valueNamesRef, const char *descriptionRef, const Vector2Dd &defaultValue):
    CommandLineOption(nameRef, 2, valueNamesRef, descriptionRef),
    defaultValue(defaultValue),
    value(defaultValue),
    ranged(FALSE),
    minimum(0.0),
    maximum(0.0)
{
}

void
Vector2DdOption::setRange(double minimumValue, double maximumValue) {
    ranged = TRUE;
    minimum = minimumValue;
    maximum = maximumValue;
}

BOOLEAN
Vector2DdOption::parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics) {
    double components[2];
    const int wrong = CommandLineValueParser::parseDoubles(valuesRef, 2, components);
    if ( wrong >= 0 ) {
        reportValueError(diagnostics, String("'") + valuesRef[wrong] + "' is not a number");
        return FALSE;
    }
    for ( int i = 0; ranged && i < 2; i++ ) {
        if ( components[i] < minimum || components[i] > maximum ) {
            reportValueError(diagnostics, valuesRef[i] + " is outside [" + Double::toString(minimum) + ", "
                + Double::toString(maximum) + "]");
            return FALSE;
        }
    }
    value = Vector2Dd(components[0], components[1]);
    return TRUE;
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
Vector2DdOption::appendValue(StringBuilder &out, const Vector2Dd &vector) {
    const double components[2] = {vector.x(), vector.y()};
    for ( int i = 0; i < 2; i++ ) {
        if ( i > 0 ) {
            out.append(' ');
        }
        out.append(Double::toString(components[i]));
    }
}

void
Vector2DdOption::appendDefaultValue(StringBuilder &out) const {
    appendValue(out, defaultValue);
}

void
Vector2DdOption::appendCurrentValue(StringBuilder &out) const {
    appendValue(out, value);
}

void
Vector2DdOption::appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN /*markdown*/) const {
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
Vector2DdOption::checkDeclaration() const {
    const double components[2] = {defaultValue.x(), defaultValue.y()};
    for ( int i = 0; ranged && i < 2; i++ ) {
        if ( components[i] < minimum || components[i] > maximum ) {
            return String("default value outside its range");
        }
    }
    return String("");
}

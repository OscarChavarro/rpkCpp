#include "vsdk/toolkit/common/VSDK.h"
#include <errno.h>
#include <limits.h>
#include <stdlib.h>

#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"

BOOLEAN
CommandLineValueParser::parseLong(const String &text, long *valueRef) {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *startRef = text.c_str();
    if ( text.isEmpty() || startRef[0] == ' ' || startRef[0] == '\t' ) {
        return FALSE;
    }
    /// BORROW: place inside the parsed text; valid in this function; never deleted here.
    char *endRef = NULL;
    errno = 0;
    const long parsed = strtol(startRef, &endRef, 10);
    if ( endRef == startRef || *endRef != '\0' || errno == ERANGE ) {
        return FALSE;
    }
    *valueRef = parsed;
    return TRUE;
}

BOOLEAN
CommandLineValueParser::parseInteger(const String &text, int *valueRef) {
    long parsed = 0;
    if ( !parseLong(text, &parsed) || parsed < INT_MIN || parsed > INT_MAX ) {
        return FALSE;
    }
    *valueRef = (int)(parsed);
    return TRUE;
}

BOOLEAN
CommandLineValueParser::parseDouble(const String &text, double *valueRef) {
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *startRef = text.c_str();
    if ( text.isEmpty() || startRef[0] == ' ' || startRef[0] == '\t' ) {
        return FALSE;
    }
    // Only digits, signs, a point and an exponent: no "inf", "nan" or hexadecimal
    for ( int i = 0; startRef[i] != '\0'; i++ ) {
        const char c = startRef[i];
        if ( !((c >= '0' && c <= '9') || c == '+' || c == '-' || c == '.' || c == 'e' || c == 'E') ) {
            return FALSE;
        }
    }
    /// BORROW: place inside the parsed text; valid in this function; never deleted here.
    char *endRef = NULL;
    const double parsed = strtod(startRef, &endRef);
    if ( endRef == startRef || *endRef != '\0' ) {
        return FALSE;
    }
    *valueRef = parsed;
    return TRUE;
}

void
CommandLineValueParser::splitAtCommas(const String &text, String *piecesRef, int capacity, int *countRef) {
    int found = 0;
    int begin = 0;
    while ( TRUE ) {
        const int comma = text.indexOf(',', begin);
        const int end = comma < 0 ? text.length() : comma;
        if ( found < capacity ) {
            piecesRef[found] = text.substring(begin, end);
        }
        found++;
        if ( comma < 0 ) {
            break;
        }
        begin = comma + 1;
    }
    *countRef = found;
}

int
CommandLineValueParser::parseDoubles(const String *textsRef, int count, double *valuesRef) {
    for ( int i = 0; i < count; i++ ) {
        if ( !parseDouble(textsRef[i], &valuesRef[i]) ) {
            return i;
        }
    }
    return -1;
}

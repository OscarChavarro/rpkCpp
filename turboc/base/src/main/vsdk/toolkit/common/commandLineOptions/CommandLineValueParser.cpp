#include "vsdk/toolkit/common/VSDK.h"
#include <errno.h>
#include <limits.h>
#include <stdlib.h>

#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"

BOOLEAN
CommandLineValueParser::parseLong(const String &text, long *value) {
    const char *start = text.c_str();
    if ( text.isEmpty() || start[0] == ' ' || start[0] == '\t' ) {
        return FALSE;
    }
    char *end = NULL;
    errno = 0;
    const long parsed = strtol(start, &end, 10);
    if ( end == start || *end != '\0' || errno == ERANGE ) {
        return FALSE;
    }
    *value = parsed;
    return TRUE;
}

BOOLEAN
CommandLineValueParser::parseInteger(const String &text, int *value) {
    long parsed = 0;
    if ( !parseLong(text, &parsed) || parsed < INT_MIN || parsed > INT_MAX ) {
        return FALSE;
    }
    *value = (int)(parsed);
    return TRUE;
}

BOOLEAN
CommandLineValueParser::parseDouble(const String &text, double *value) {
    const char *start = text.c_str();
    if ( text.isEmpty() || start[0] == ' ' || start[0] == '\t' ) {
        return FALSE;
    }
    // Only digits, signs, a point and an exponent: no "inf", "nan" or hexadecimal
    for ( int i = 0; start[i] != '\0'; i++ ) {
        const char c = start[i];
        if ( !((c >= '0' && c <= '9') || c == '+' || c == '-' || c == '.' || c == 'e' || c == 'E') ) {
            return FALSE;
        }
    }
    char *end = NULL;
    const double parsed = strtod(start, &end);
    if ( end == start || *end != '\0' ) {
        return FALSE;
    }
    *value = parsed;
    return TRUE;
}

void
CommandLineValueParser::splitAtCommas(const String &text, String *pieces, int capacity, int *count) {
    int found = 0;
    int begin = 0;
    while ( TRUE ) {
        const int comma = text.indexOf(',', begin);
        const int end = comma < 0 ? text.length() : comma;
        if ( found < capacity ) {
            pieces[found] = text.substring(begin, end);
        }
        found++;
        if ( comma < 0 ) {
            break;
        }
        begin = comma + 1;
    }
    *count = found;
}

int
CommandLineValueParser::parseDoubles(const String *texts, int count, double *values) {
    for ( int i = 0; i < count; i++ ) {
        if ( !parseDouble(texts[i], &values[i]) ) {
            return i;
        }
    }
    return -1;
}

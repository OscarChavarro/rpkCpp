#include <cerrno>
#include <climits>
#include <cstdlib>

#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"

bool
CommandLineValueParser::parseLong(const java::String &text, long *value) {
    const char *start = text.c_str();
    if ( text.isEmpty() || start[0] == ' ' || start[0] == '\t' ) {
        return false;
    }
    char *end = nullptr;
    errno = 0;
    const long parsed = strtol(start, &end, 10);
    if ( end == start || *end != '\0' || errno == ERANGE ) {
        return false;
    }
    *value = parsed;
    return true;
}

bool
CommandLineValueParser::parseInteger(const java::String &text, int *value) {
    long parsed = 0;
    if ( !parseLong(text, &parsed) || parsed < INT_MIN || parsed > INT_MAX ) {
        return false;
    }
    *value = static_cast<int>(parsed);
    return true;
}

bool
CommandLineValueParser::parseDouble(const java::String &text, double *value) {
    const char *start = text.c_str();
    if ( text.isEmpty() || start[0] == ' ' || start[0] == '\t' ) {
        return false;
    }
    // Only digits, signs, a point and an exponent: no "inf", "nan" or hexadecimal
    for ( int i = 0; start[i] != '\0'; i++ ) {
        const char c = start[i];
        if ( !((c >= '0' && c <= '9') || c == '+' || c == '-' || c == '.' || c == 'e' || c == 'E') ) {
            return false;
        }
    }
    char *end = nullptr;
    const double parsed = strtod(start, &end);
    if ( end == start || *end != '\0' ) {
        return false;
    }
    *value = parsed;
    return true;
}

void
CommandLineValueParser::splitAtCommas(const java::String &text, java::String *pieces, int capacity, int *count) {
    int found = 0;
    int begin = 0;
    while ( true ) {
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
CommandLineValueParser::parseDoubles(const java::String *texts, int count, double *values) {
    for ( int i = 0; i < count; i++ ) {
        if ( !parseDouble(texts[i], &values[i]) ) {
            return i;
        }
    }
    return -1;
}

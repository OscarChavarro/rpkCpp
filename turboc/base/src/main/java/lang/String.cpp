#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/Cpp98Support.h"

void
String::assignText(const char *text) {
    const char *source = (text == NULL) ? "" : text;
    const size_t textLength = strlen(source);
    char *newValue = new char[textLength + 1];
    strcpy(newValue, source);
    if ( value != NULL ) {
        delete[] value;
    }
    value = newValue;
}

String::String():
    value(NULL)
{
    assignText("");
}

String::String(const String &other):
    value(NULL)
{
    assignText(other.value);
}

String::String(const char *text):
    value(NULL)
{
    assignText(text);
}

String::~String() {
    dispose();
}

void
String::dispose() {
    if ( value != NULL ) {
        delete[] value;
        value = NULL;
    }
}

String &
String::operator=(const String &other) {
    if ( this != &other ) {
        assignText(other.value);
    }
    return *this;
}

String &
String::operator=(const char *other) {
    assignText(other);
    return *this;
}

const char *
String::c_str() const {
    return value == NULL ? "" : value;
}

int
String::length() const {
    return ((int)(strlen(c_str())));
}

BOOLEAN
String::isEmpty() const {
    return c_str()[0] == '\0';
}

char
String::charAt(int index) const {
    if ( index < 0 || index >= length() ) {
        return '\0';
    }
    return c_str()[index];
}

BOOLEAN
String::equals(const String &other) const {
    return strcmp(c_str(), other.c_str()) == 0;
}

BOOLEAN
String::equals(const char *other) const {
    return strcmp(c_str(), other == NULL ? "" : other) == 0;
}

String
String::substring(int beginIndex) const {
    if ( beginIndex <= 0 ) {
        return String(c_str());
    }
    const int sourceLength = length();
    if ( beginIndex >= sourceLength ) {
        return String();
    }
    return substring(beginIndex, sourceLength);
}

String
String::substring(int beginIndex, int endIndex) const {
    const char *source = c_str();
    const int sourceLength = length();
    if ( beginIndex < 0 ) {
        beginIndex = 0;
    }
    if ( endIndex > sourceLength ) {
        endIndex = sourceLength;
    }
    if ( beginIndex >= sourceLength || endIndex <= beginIndex ) {
        return String();
    }
    const int sliceLength = endIndex - beginIndex;
    char *slice = new char[((size_t)(sliceLength)) + 1];
    for ( int i = 0; i < sliceLength; i++ ) {
        slice[i] = source[beginIndex + i];
    }
    slice[sliceLength] = '\0';
    String result(slice);
    delete[] slice;
    return result;
}

int
String::indexOf(char token, int fromIndex) const {
    if ( fromIndex < 0 ) {
        fromIndex = 0;
    }
    const char *source = c_str();
    const int sourceLength = length();
    if ( fromIndex >= sourceLength ) {
        return -1;
    }
    for ( int i = fromIndex; i < sourceLength; i++ ) {
        if ( source[i] == token ) {
            return i;
        }
    }
    return -1;
}

BOOLEAN
String::startsWith(const char *prefix) const {
    if ( prefix == NULL ) {
        return FALSE;
    }
    const size_t prefixLength = strlen(prefix);
    const size_t sourceLength = strlen(c_str());
    if ( prefixLength > sourceLength ) {
        return FALSE;
    }
    return strncmp(c_str(), prefix, prefixLength) == 0;
}

int
String::lastIndexOf(char token) const {
    return lastIndexOf(token, length() - 1);
}

int
String::lastIndexOf(char token, int fromIndex) const {
    const char *source = c_str();
    if ( fromIndex >= length() ) {
        fromIndex = length() - 1;
    }
    for ( int i = fromIndex; i >= 0; i-- ) {
        if ( source[i] == token ) {
            return i;
        }
    }
    return -1;
}

int
String::lastIndexOf(const String &text) const {
    return lastIndexOf(text, length());
}

int
String::lastIndexOf(const String &text, int fromIndex) const {
    const int textLength = text.length();
    const int start = length() - textLength;
    if ( fromIndex > start ) {
        fromIndex = start;
    }
    if ( fromIndex < 0 ) {
        return -1;
    }
    const char *source = c_str();
    for ( int i = fromIndex; i >= 0; i-- ) {
        if ( strncmp(source + i, text.c_str(), ((size_t)(textLength))) == 0 ) {
            return i;
        }
    }
    return -1;
}

int
String::compareTo(const String &other) const {
    const unsigned char *a = ((const unsigned char *)(c_str()));
    const unsigned char *b = ((const unsigned char *)(other.c_str()));
    int i = 0;
    while ( a[i] != '\0' && a[i] == b[i] ) {
        i++;
    }
    if ( a[i] != '\0' && b[i] != '\0' ) {
        return ((int)(a[i])) - ((int)(b[i]));
    }
    return length() - other.length();
}

String
String::concat(const String &other) const {
    return concat(other.c_str());
}

String
String::concat(const char *other) const {
    const char *left = c_str();
    const char *right = other == NULL ? "null" : other;

    const size_t leftLength = strlen(left);
    const size_t rightLength = strlen(right);
    char *joined = new char[leftLength + rightLength + 1];
    memcpy(joined, left, leftLength);
    memcpy(joined + leftLength, right, rightLength);
    joined[leftLength + rightLength] = '\0';

    String result(joined);
    delete[] joined;
    return result;
}

String
String::operator+(const String &other) const {
    return concat(other);
}

String
String::operator+(const char *other) const {
    return concat(other);
}

String &
String::operator+=(const String &other) {
    *this = concat(other);
    return *this;
}

String &
String::operator+=(const char *other) {
    *this = concat(other);
    return *this;
}

#ifdef VSDK_HAS_LONG_LONG
String
String::valueOf(long long value) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%lld", value);
    return String(buffer);
}

String
String::valueOf(unsigned long long value) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%llu", value);
    return String(buffer);
}
#endif

String
String::valueOf(long value) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%ld", value);
    return String(buffer);
}

String
String::valueOf(unsigned long value) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%lu", value);
    return String(buffer);
}

String
String::valueOf(int value) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%d", value);
    return String(buffer);
}

String
String::valueOf(unsigned int value) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%u", value);
    return String(buffer);
}

String
String::valueOf(double value) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%g", value);
    return String(buffer);
}

String
String::valueOf(float value) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%g", ((double)(value)));
    return String(buffer);
}

int
String::indexOf(const String &text, int fromIndex) const {
    const char *source = c_str();
    const int sourceLength = length();
    if ( fromIndex < 0 ) {
        fromIndex = 0;
    }
    if ( fromIndex > sourceLength ) {
        return -1;
    }
    const char *found = strstr(source + fromIndex, text.c_str());
    return found == NULL ? -1 : ((int)(found - source));
}

BOOLEAN
String::contains(const String &text) const {
    return indexOf(text) >= 0;
}

BOOLEAN
String::endsWith(const String &suffix) const {
    const int sourceLength = length();
    const int suffixLength = suffix.length();
    return suffixLength <= sourceLength &&
        strcmp(c_str() + sourceLength - suffixLength,
                    suffix.c_str()) == 0;
}

String
String::replace(const String &target, const String &replacement) const {
    const int targetLength = target.length();
    if ( targetLength == 0 ) {
        return *this;
    }
    String result;
    int start = 0;
    int found;
    while ( (found = indexOf(target, start)) >= 0 ) {
        result += substring(start, found);
        result += replacement;
        start = found + targetLength;
    }
    result += substring(start);
    return result;
}

String
String::toUpperCase() const {
    String result(*this);
    const int resultLength = result.length();
    for ( int i = 0; i < resultLength; i++ ) {
        char c = result.value[i];
        if ( c >= 'a' && c <= 'z' ) {
            result.value[i] = ((char)(c - 'a' + 'A'));
        }
    }
    return result;
}

String
String::toLowerCase() const {
    String result(*this);
    const int resultLength = result.length();
    for ( int i = 0; i < resultLength; i++ ) {
        char c = result.value[i];
        if ( c >= 'A' && c <= 'Z' ) {
            result.value[i] = ((char)(c - 'A' + 'a'));
        }
    }
    return result;
}

/**
The same as toLowerCase().equals(other.toLowerCase()), without the copies:
the characters are compared one by one, the letters A to Z as a to z.

C++ port note: a loop with a condition and a return after it (instead of
the endless loop of the cpp port), so that no legacy compiler reports a
function without a return value.
*/
BOOLEAN
String::equalsIgnoreCase(const String &other) const {
    const char *left = c_str();
    const char *right = other.c_str();
    int i = 0;
    char a;
    char b;
    do {
        a = left[i];
        b = right[i];
        if ( a >= 'A' && a <= 'Z' ) {
            a = ((char)(a - 'A' + 'a'));
        }
        if ( b >= 'A' && b <= 'Z' ) {
            b = ((char)(b - 'A' + 'a'));
        }
        if ( a != b ) {
            return FALSE;
        }
        i++;
    } while ( a != '\0' );
    return TRUE;
}

String
String::trim() const {
    const char *source = c_str();
    int begin = 0;
    int end = length();
    while ( begin < end &&
            ((unsigned char)(source[begin])) <= ' ' ) {
        begin++;
    }
    while ( end > begin &&
            ((unsigned char)(source[end - 1])) <= ' ' ) {
        end--;
    }
    return substring(begin, end);
}

String
operator+(const char *left, const String &right) {
    return String(left).concat(right);
}

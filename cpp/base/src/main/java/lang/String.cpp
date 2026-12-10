#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "java/lang/String.h"
#include "java/util/Formatter.h"
#include "java/util/_CFormatter.h"
namespace java {

void
String::assignText(const char *text) {
    const char *source = (text == nullptr) ? "" : text;
    const std::size_t textLength = std::strlen(source);
    char *newValue = new char[textLength + 1];
    std::strcpy(newValue, source);
    if ( value != nullptr ) {
        delete[] value;
    }
    value = newValue;
}

String::String():
    value(nullptr)
{
    assignText("");
}

String::String(const String &other):
    value(nullptr)
{
    assignText(other.value);
}

String::String(const char *text):
    value(nullptr)
{
    assignText(text);
}

String::~String() {
    dispose();
}

void
String::dispose() {
    if ( value != nullptr ) {
        delete[] value;
        value = nullptr;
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
    return value == nullptr ? "" : value;
}

int
String::length() const {
    return static_cast<int>(std::strlen(c_str()));
}

bool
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

bool
String::equals(const String &other) const {
    return std::strcmp(c_str(), other.c_str()) == 0;
}

bool
String::equals(const char *other) const {
    return std::strcmp(c_str(), other == nullptr ? "" : other) == 0;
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
    char *slice = new char[static_cast<std::size_t>(sliceLength) + 1];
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

bool
String::startsWith(const char *prefix) const {
    if ( prefix == nullptr ) {
        return false;
    }
    const std::size_t prefixLength = std::strlen(prefix);
    const std::size_t sourceLength = std::strlen(c_str());
    if ( prefixLength > sourceLength ) {
        return false;
    }
    return std::strncmp(c_str(), prefix, prefixLength) == 0;
}

String
String::concat(const String &other) const {
    return concat(other.c_str());
}

String
String::concat(const char *other) const {
    const char *left = c_str();
    const char *right = other == nullptr ? "null" : other;

    const std::size_t leftLength = std::strlen(left);
    const std::size_t rightLength = std::strlen(right);
    char *joined = new char[leftLength + rightLength + 1];
    std::memcpy(joined, left, leftLength);
    std::memcpy(joined + leftLength, right, rightLength);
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

String
String::operator+(char other) const {
    const char text[2] = { other, '\0' };
    return concat(text);
}

String &
String::operator+=(char other) {
    const char text[2] = { other, '\0' };
    *this = concat(text);
    return *this;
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
        if ( std::strncmp(source + i, text.c_str(), static_cast<std::size_t>(textLength)) == 0 ) {
            return i;
        }
    }
    return -1;
}

int
String::compareTo(const String &other) const {
    const unsigned char *a = reinterpret_cast<const unsigned char *>(c_str());
    const unsigned char *b = reinterpret_cast<const unsigned char *>(other.c_str());
    int i = 0;
    while ( a[i] != '\0' && a[i] == b[i] ) {
        i++;
    }
    if ( a[i] != '\0' && b[i] != '\0' ) {
        return static_cast<int>(a[i]) - static_cast<int>(b[i]);
    }
    return length() - other.length();
}

String
String::valueOf(long long value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%lld", value);
    return String(buffer);
}

String
String::valueOf(unsigned long long value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%llu", value);
    return String(buffer);
}

String
String::valueOf(long value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%ld", value);
    return String(buffer);
}

String
String::valueOf(unsigned long value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%lu", value);
    return String(buffer);
}

String
String::valueOf(int value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%d", value);
    return String(buffer);
}

String
String::valueOf(unsigned int value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%u", value);
    return String(buffer);
}

String
String::valueOf(double value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%g", value);
    return String(buffer);
}

String
String::valueOf(float value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%g", static_cast<double>(value));
    return String(buffer);
}

String
String::format(const char *format, ...) {
    va_list arguments;
    va_start(arguments, format);
    String result = _CFormatter::toString(format, arguments);
    va_end(arguments);
    return result;
}

bool
String::startsWith(const char *prefix, int offset) const {
    if ( prefix == nullptr || offset < 0 ) {
        return false;
    }
    const std::size_t prefixLength = std::strlen(prefix);
    const std::size_t sourceLength = std::strlen(c_str());
    if ( static_cast<std::size_t>(offset) > sourceLength ||
         prefixLength > sourceLength - static_cast<std::size_t>(offset) ) {
        return false;
    }
    return std::strncmp(c_str() + offset, prefix, prefixLength) == 0;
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
    const char *found = std::strstr(source + fromIndex, text.c_str());
    return found == nullptr ? -1 : static_cast<int>(found - source);
}

bool
String::contains(const String &text) const {
    return indexOf(text) >= 0;
}

bool
String::endsWith(const String &suffix) const {
    const int sourceLength = length();
    const int suffixLength = suffix.length();
    return suffixLength <= sourceLength &&
        std::strcmp(c_str() + sourceLength - suffixLength,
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
            result.value[i] = static_cast<char>(c - 'a' + 'A');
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
            result.value[i] = static_cast<char>(c - 'A' + 'a');
        }
    }
    return result;
}

/**
The same as toLowerCase().equals(other.toLowerCase()), without the copies:
the characters are compared one by one, the letters A to Z as a to z.
*/
bool
String::equalsIgnoreCase(const String &other) const {
    const char *left = c_str();
    const char *right = other.c_str();
    for ( int i = 0; ; i++ ) {
        char a = left[i];
        char b = right[i];
        if ( a >= 'A' && a <= 'Z' ) {
            a = static_cast<char>(a - 'A' + 'a');
        }
        if ( b >= 'A' && b <= 'Z' ) {
            b = static_cast<char>(b - 'A' + 'a');
        }
        if ( a != b ) {
            return false;
        }
        if ( a == '\0' ) {
            return true;
        }
    }
}

String
String::trim() const {
    const char *source = c_str();
    int begin = 0;
    int end = length();
    while ( begin < end &&
            static_cast<unsigned char>(source[begin]) <= ' ' ) {
        begin++;
    }
    while ( end > begin &&
            static_cast<unsigned char>(source[end - 1]) <= ' ' ) {
        end--;
    }
    return substring(begin, end);
}

String
operator+(const char *left, const String &right) {
    return String(left).concat(right);
}

}

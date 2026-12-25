#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/StringBuilder.h"

void
StringBuilder::ensureCapacity(int requiredLength) {
    if ( requiredLength + 1 <= capacity ) {
        return;
    }
    int newCapacity = capacity <= 0 ? 16 : capacity;
    while ( newCapacity < requiredLength + 1 ) {
        newCapacity *= 2;
    }
    /// OWN: handed to `value`.
    char *newValue = new char[((size_t)(newCapacity))];
    if ( value == NULL ) {
        newValue[0] = '\0';
    } else {
        // Not strcpy, as `setLength` may add null characters
        memcpy(newValue, value, ((size_t)(lengthValue)) + 1);
        delete[] value;
    }
    value = newValue;
    capacity = newCapacity;
}

void
StringBuilder::assignText(const char *textRef, int textLength) {
    ensureCapacity(textLength);
    if ( textLength > 0 ) {
        memcpy(value, textRef, ((size_t)(textLength)));
    }
    value[textLength] = '\0';
    lengthValue = textLength;
}

StringBuilder::StringBuilder():
    value(NULL),
    lengthValue(0),
    capacity(0)
{
    ensureCapacity(0);
    value[0] = '\0';
}

StringBuilder::StringBuilder(const StringBuilder &other):
    Appendable(),
    value(NULL),
    lengthValue(0),
    capacity(0)
{
    assignText(other.value, other.lengthValue);
}

StringBuilder::StringBuilder(const String &text):
    value(NULL),
    lengthValue(0),
    capacity(0)
{
    assignText(text.c_str(), text.length());
}

StringBuilder::~StringBuilder() {
    dispose();
}

void
StringBuilder::dispose() {
    if ( value != NULL ) {
        delete[] value;
        value = NULL;
    }
    lengthValue = 0;
    capacity = 0;
}

StringBuilder &
StringBuilder::operator=(const StringBuilder &other) {
    if ( this != &other ) {
        assignText(other.value, other.lengthValue);
    }
    return *this;
}

int
StringBuilder::length() const {
    return lengthValue;
}

char
StringBuilder::charAt(int index) const {
    if ( index < 0 || index >= lengthValue ) {
        return '\0';
    }
    return value[index];
}

void
StringBuilder::setLength(int newLength) {
    if ( newLength < 0 ) {
        throw IndexOutOfBoundsException("StringBuilder::setLength: negative length");
    }
    if ( newLength > lengthValue ) {
        ensureCapacity(newLength);
        memset(value + lengthValue, 0, ((size_t)(newLength - lengthValue)) + 1);
    }
    else if ( value != NULL ) {
        value[newLength] = '\0';
    }
    lengthValue = newLength;
}

StringBuilder &
StringBuilder::append(const String &text) {
    return append(text.c_str());
}

StringBuilder &
StringBuilder::append(const String &text, int start, int end) {
    if ( start < 0 || start > end || end > text.length() ) {
        throw IndexOutOfBoundsException("StringBuilder::append: range not in the text");
    }
    return append(text.c_str(), start, end - start);
}

void
StringBuilder::appendText(const String &text) {
    append(text);
}

void
StringBuilder::appendRange(const String &text, int start, int end) {
    append(text, start, end);
}

void
StringBuilder::appendCharacter(char ch) {
    append(ch);
}

StringBuilder *
StringBuilder::asStringBuilder() {
    return this;
}

StringBuilder &
StringBuilder::append(const char *textRef) {
    if ( textRef == NULL ) {
        return *this;
    }
    const int textLength = ((int)(strlen(textRef)));
    if ( textLength <= 0 ) {
        return *this;
    }
    ensureCapacity(lengthValue + textLength);
    // Copied at the known end (`strcat` would scan the whole text on each
    // append, making long builders quadratic)
    memcpy(value + lengthValue, textRef, ((size_t)(textLength)) + 1);
    lengthValue += textLength;
    return *this;
}

StringBuilder &
StringBuilder::append(const char *textRef, int offset, int textLength) {
    if ( textRef == NULL || textLength <= 0 ) {
        return *this;
    }
    ensureCapacity(lengthValue + textLength);
    memcpy(value + lengthValue, textRef + offset, ((size_t)(textLength)));
    lengthValue += textLength;
    value[lengthValue] = '\0';
    return *this;
}

StringBuilder &
StringBuilder::append(char ch) {
    ensureCapacity(lengthValue + 1);
    value[lengthValue] = ch;
    lengthValue++;
    value[lengthValue] = '\0';
    return *this;
}

StringBuilder &
StringBuilder::append(int value) {
    return append(String::valueOf(value));
}

StringBuilder &
StringBuilder::append(long value) {
    return append(String::valueOf(value));
}

#ifdef VSDK_HAS_LONG_LONG
StringBuilder &
StringBuilder::append(long long value) {
    return append(String::valueOf(value));
}
#endif

StringBuilder &
StringBuilder::append(double value) {
    return append(Double::toString(value));
}

StringBuilder &
StringBuilder::appendBoolean(BOOLEAN value) {
    return append(value ? "true" : "false");
}

String
StringBuilder::toString() const {
    return String(value);
}

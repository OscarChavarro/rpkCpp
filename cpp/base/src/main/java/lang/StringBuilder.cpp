#include <cstring>

#include "java/lang/Double.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/StringBuilder.h"
namespace java {

void
StringBuilder::ensureCapacity(int requiredLength) {
    if ( requiredLength + 1 <= capacity ) {
        return;
    }
    int newCapacity = capacity <= 0 ? 16 : capacity;
    while ( newCapacity < requiredLength + 1 ) {
        newCapacity *= 2;
    }
    char *newValue = new char[static_cast<std::size_t>(newCapacity)];
    if ( value == nullptr ) {
        newValue[0] = '\0';
    } else {
        // Not `strcpy`, as `setLength` may add null characters
        std::memcpy(newValue, value, static_cast<std::size_t>(lengthValue) + 1);
        delete[] value;
    }
    value = newValue;
    capacity = newCapacity;
}

void
StringBuilder::assignText(const char *text, int textLength) {
    ensureCapacity(textLength);
    if ( textLength > 0 ) {
        std::memcpy(value, text, static_cast<std::size_t>(textLength));
    }
    value[textLength] = '\0';
    lengthValue = textLength;
}

StringBuilder::StringBuilder():
    value(nullptr),
    lengthValue(0),
    capacity(0)
{
    ensureCapacity(0);
    value[0] = '\0';
}

StringBuilder::StringBuilder(const StringBuilder &other):
    Appendable(),
    value(nullptr),
    lengthValue(0),
    capacity(0)
{
    assignText(other.value, other.lengthValue);
}

StringBuilder::StringBuilder(const String &text):
    value(nullptr),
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
    if ( value != nullptr ) {
        delete[] value;
        value = nullptr;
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
        std::memset(value + lengthValue, 0, static_cast<std::size_t>(newLength - lengthValue + 1));
    }
    else if ( value != nullptr ) {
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

StringBuilder &
StringBuilder::append(const char *text) {
    if ( text == nullptr ) {
        return *this;
    }
    const int textLength = static_cast<int>(std::strlen(text));
    if ( textLength <= 0 ) {
        return *this;
    }
    ensureCapacity(lengthValue + textLength);
    // Copied at the known end (`strcat` would scan the whole text on each
    // append, making long builders quadratic)
    std::memcpy(value + lengthValue, text, static_cast<std::size_t>(textLength) + 1);
    lengthValue += textLength;
    return *this;
}

StringBuilder &
StringBuilder::append(const char *text, int offset, int textLength) {
    if ( text == nullptr || textLength <= 0 ) {
        return *this;
    }
    ensureCapacity(lengthValue + textLength);
    std::memcpy(value + lengthValue, text + offset, static_cast<std::size_t>(textLength));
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

StringBuilder &
StringBuilder::append(long long value) {
    return append(String::valueOf(value));
}

StringBuilder &
StringBuilder::append(unsigned int value) {
    return append(String::valueOf(value));
}

StringBuilder &
StringBuilder::append(unsigned long value) {
    return append(String::valueOf(value));
}

StringBuilder &
StringBuilder::append(unsigned long long value) {
    return append(String::valueOf(value));
}

StringBuilder &
StringBuilder::append(double value) {
    return append(Double::toString(value));
}

StringBuilder &
StringBuilder::append(bool value) {
    return append(value ? "true" : "false");
}

String
StringBuilder::toString() const {
    return String(value);
}

}

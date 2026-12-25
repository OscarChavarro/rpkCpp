#include "vsdk/toolkit/common/VSDK.h"
#include <string.h>

#include "java/lang/Character.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTokenValidator.h"

BOOLEAN
_MgfTokenValidator::isAsciiCode(int value) {
    return value >= 0 && value <= 127;
}

BOOLEAN
_MgfTokenValidator::isAsciiGraph(int value) {
    return value >= 33 && value <= 126;
}

/**
Skip integer in string
*/
const char *
_MgfTokenValidator::skipInt(const char *textRef)
{
    int index = 0;
    while ( Character::isSpace(textRef[index]) ) {
        index++;
    }
    if ( textRef[index] == '-' || textRef[index] == '+' ) {
        index++;
    }
    if ( !Character::isDigit(textRef[index]) ) {
        return NULL;
    }
    do {
        index++;
    } while (Character::isDigit(textRef[index]) );
    return &textRef[index];
}

/**
Skip double in string
*/
const char *
_MgfTokenValidator::skipFloat(const char *textRef)
{
    int startIndex = 0;
    while ( Character::isSpace(textRef[startIndex]) ) {
        startIndex++;
    }
    if ( textRef[startIndex] == '-' || textRef[startIndex] == '+' ) {
        startIndex++;
    }
    int currentIndex = startIndex;
    while ( Character::isDigit(textRef[currentIndex]) ) {
        currentIndex++;
    }
    if ( textRef[currentIndex] == '.' ) {
        currentIndex++;
        startIndex++;
        while ( Character::isDigit(textRef[currentIndex]) ) {
            currentIndex++;
        }
    }
    if ( currentIndex == startIndex ) {
        return NULL;
    }
    if ( textRef[currentIndex] == 'e' || textRef[currentIndex] == 'E' ) {
        return skipInt(&textRef[currentIndex + 1]);
    }
    return &textRef[currentIndex];
}

/**
Check integer format
*/
BOOLEAN
_MgfTokenValidator::isInt(const char *textRef)
{
    /// BORROW: result of `_MgfTokenValidator::skipInt`; valid in this function; never deleted here.
    const char *cpRef = skipInt(textRef);
    return cpRef != NULL && *cpRef == '\0';
}

/**
Check integer format with delimiter set
*/
BOOLEAN
_MgfTokenValidator::isIntDelimited(const char *textRef, const char *delimitersRef)
{
    /// BORROW: result of `_MgfTokenValidator::skipInt`; valid in this function; never deleted here.
    const char *cpRef = skipInt(textRef);
    return cpRef != NULL && strchr(delimitersRef, *cpRef) != NULL;
}

/**
Check double format
*/
BOOLEAN
_MgfTokenValidator::isFloat(const char *textRef)
{
    /// BORROW: result of `_MgfTokenValidator::skipFloat`; valid in this function; never deleted
    /// here.
    const char *cpRef = skipFloat(textRef);
    return cpRef != NULL && *cpRef == '\0';
}

/**
Check integer format with delimiter set
*/
BOOLEAN
_MgfTokenValidator::isFloatDelimited(const char *textRef, const char *delimitersRef)
{
    /// BORROW: result of `_MgfTokenValidator::skipFloat`; valid in this function; never deleted
    /// here.
    const char *cpRef = skipFloat(textRef);
    return cpRef != NULL && strchr(delimitersRef, *cpRef) != NULL;
}

/**
Check for legal identifier name
*/
BOOLEAN
_MgfTokenValidator::isName(const char *textRef)
{
    int index = 0;
    while ( textRef[index] == '_' ) {
        // skip leading underscores
        index++;
    }
    if ( !_MgfTokenValidator::isAsciiCode(textRef[index]) || !Character::isLetter(textRef[index]) ) {
        // start with a letter
        return FALSE;
    }
    int tokenIndex = index + 1;
    while ( _MgfTokenValidator::isAsciiCode(textRef[tokenIndex]) && _MgfTokenValidator::isAsciiGraph(textRef[tokenIndex]) ) {
        // all visible characters
        tokenIndex++;
    }
    return textRef[tokenIndex] == '\0'; // ending in nul
}

BOOLEAN
_MgfTokenValidator::isFloat(const String &text) {
    return isFloat(text.c_str());
}

BOOLEAN
_MgfTokenValidator::isInt(const String &text) {
    return isInt(text.c_str());
}

BOOLEAN
_MgfTokenValidator::isName(const String &text) {
    return isName(text.c_str());
}

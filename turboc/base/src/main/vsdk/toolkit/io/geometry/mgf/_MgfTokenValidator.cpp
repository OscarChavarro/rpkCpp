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
_MgfTokenValidator::skipInt(const char *text)
{
    int index = 0;
    while ( Character::isSpace(text[index]) ) {
        index++;
    }
    if ( text[index] == '-' || text[index] == '+' ) {
        index++;
    }
    if ( !Character::isDigit(text[index]) ) {
        return NULL;
    }
    do {
        index++;
    } while (Character::isDigit(text[index]) );
    return &text[index];
}

/**
Skip double in string
*/
const char *
_MgfTokenValidator::skipFloat(const char *text)
{
    int startIndex = 0;
    while ( Character::isSpace(text[startIndex]) ) {
        startIndex++;
    }
    if ( text[startIndex] == '-' || text[startIndex] == '+' ) {
        startIndex++;
    }
    int currentIndex = startIndex;
    while ( Character::isDigit(text[currentIndex]) ) {
        currentIndex++;
    }
    if ( text[currentIndex] == '.' ) {
        currentIndex++;
        startIndex++;
        while ( Character::isDigit(text[currentIndex]) ) {
            currentIndex++;
        }
    }
    if ( currentIndex == startIndex ) {
        return NULL;
    }
    if ( text[currentIndex] == 'e' || text[currentIndex] == 'E' ) {
        return skipInt(&text[currentIndex + 1]);
    }
    return &text[currentIndex];
}

/**
Check integer format
*/
BOOLEAN
_MgfTokenValidator::isInt(const char *text)
{
    const char *cp = skipInt(text);
    return cp != NULL && *cp == '\0';
}

/**
Check integer format with delimiter set
*/
BOOLEAN
_MgfTokenValidator::isIntDelimited(const char *text, const char *delimiters)
{
    const char *cp = skipInt(text);
    return cp != NULL && strchr(delimiters, *cp) != NULL;
}

/**
Check double format
*/
BOOLEAN
_MgfTokenValidator::isFloat(const char *text)
{
    const char *cp = skipFloat(text);
    return cp != NULL && *cp == '\0';
}

/**
Check integer format with delimiter set
*/
BOOLEAN
_MgfTokenValidator::isFloatDelimited(const char *text, const char *delimiters)
{
    const char *cp = skipFloat(text);
    return cp != NULL && strchr(delimiters, *cp) != NULL;
}

/**
Check for legal identifier name
*/
BOOLEAN
_MgfTokenValidator::isName(const char *text)
{
    int index = 0;
    while ( text[index] == '_' ) {
        // skip leading underscores
        index++;
    }
    if ( !_MgfTokenValidator::isAsciiCode(text[index]) || !Character::isLetter(text[index]) ) {
        // start with a letter
        return FALSE;
    }
    int tokenIndex = index + 1;
    while ( _MgfTokenValidator::isAsciiCode(text[tokenIndex]) && _MgfTokenValidator::isAsciiGraph(text[tokenIndex]) ) {
        // all visible characters
        tokenIndex++;
    }
    return text[tokenIndex] == '\0'; // ending in nul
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

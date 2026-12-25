#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/StringTokenizer.h"

StringTokenizer::StringTokenizer(const String &text, const char *delimitersRef):
    text(NULL),
    delimiters(NULL),
    cursor(0)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *sourceTextRef = text.c_str();
    /// BORROW: parameter `delimitersRef`, string constant; valid in this function; never deleted
    /// here.
    const char *sourceDelimitersRef = delimitersRef == NULL ? " \t\n\r\f" : delimitersRef;

    this->text = new char[strlen(sourceTextRef) + 1];
    strcpy(this->text, sourceTextRef);

    this->delimiters = new char[strlen(sourceDelimitersRef) + 1];
    strcpy(this->delimiters, sourceDelimitersRef);
}

StringTokenizer::~StringTokenizer() {
    dispose();
}

void
StringTokenizer::dispose() {
    if ( text != NULL ) {
        delete[] text;
        text = NULL;
    }
    if ( delimiters != NULL ) {
        delete[] delimiters;
        delimiters = NULL;
    }
}

BOOLEAN
StringTokenizer::isDelimiter(char ch) const {
    if ( delimiters == NULL ) {
        return FALSE;
    }
    return strchr(delimiters, ch) != NULL;
}

int
StringTokenizer::findTokenStart(int from) const {
    if ( text == NULL ) {
        return -1;
    }
    int index = from < 0 ? 0 : from;
    while ( text[index] != '\0' && isDelimiter(text[index]) ) {
        index++;
    }
    if ( text[index] == '\0' ) {
        return -1;
    }
    return index;
}

int
StringTokenizer::findTokenEnd(int from) const {
    if ( text == NULL ) {
        return -1;
    }
    int index = from < 0 ? 0 : from;
    while ( text[index] != '\0' && !isDelimiter(text[index]) ) {
        index++;
    }
    if ( text[index] == '\0' ) {
        return -1;
    }
    return index;
}

BOOLEAN
StringTokenizer::hasMoreTokens() const {
    return findTokenStart(cursor) >= 0;
}

String
StringTokenizer::nextToken() {
    const int tokenStart = findTokenStart(cursor);
    if ( tokenStart < 0 ) {
        return String();
    }
    const int tokenEnd = findTokenEnd(tokenStart);
    const int sourceLength = ((int)(strlen(text)));
    const int effectiveTokenEnd = (tokenEnd < 0) ? sourceLength : tokenEnd;
    const int tokenLength = effectiveTokenEnd - tokenStart;
    /// OWN: deleted in this function.
    char *token = new char[((size_t)(tokenLength)) + 1];
    for ( int i = 0; i < tokenLength; i++ ) {
        token[i] = text[tokenStart + i];
    }
    token[tokenLength] = '\0';
    cursor = (tokenEnd < 0) ? sourceLength : tokenEnd + 1;
    String result(token);
    delete[] token;
    return result;
}


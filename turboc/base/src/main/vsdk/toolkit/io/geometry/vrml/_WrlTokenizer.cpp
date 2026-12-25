#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlTokenizer.h"

_WrlToken::_WrlToken():
    kind(WRL_TOKEN_END),
    text(),
    line(0)
{
}

_WrlToken::_WrlToken(_WrlTokenKind inKind, const String &inText, int inLine):
    kind(inKind),
    text(inText),
    line(inLine)
{
}

_WrlTokenKind
_WrlToken::getKind() const
{
    return kind;
}

const String &
_WrlToken::getText() const
{
    return text;
}

int
_WrlToken::getLine() const
{
    return line;
}

BOOLEAN
_WrlToken::is(const char *wordOrSymbolRef) const
{
    return (kind == WRL_TOKEN_WORD || kind == WRL_TOKEN_SYMBOL) && text.equals(wordOrSymbolRef);
}

_WrlTokenizer::_WrlTokenizer(PersistenceElement *inSourceRef):
    sourceRef(inSourceRef),
    bufferLength(0),
    bufferPosition(0),
    remaining(0),
    lengthKnown(FALSE),
    exhausted(FALSE),
    readFailed(FALSE),
    line(1),
    lookahead(),
    hasLookahead(FALSE)
{
    long size = -1;
    long offset = 0;
    if ( sourceRef != NULL && sourceRef->isSeekable() &&
         sourceRef->length(&size) == PERSISTENCE_OK && size >= 0 &&
         sourceRef->position(&offset) == PERSISTENCE_OK ) {
        lengthKnown = TRUE;
        remaining = size - offset;
    }
    if ( sourceRef == NULL ) {
        exhausted = TRUE;
    }
}

/**
Reads the next bytes: whole blocks when the length of the data is known,
else one byte at a time, since a short read does not tell how many bytes
it got
*/
void
_WrlTokenizer::fill()
{
    bufferPosition = 0;
    bufferLength = 0;
    if ( exhausted ) {
        return;
    }
    if ( lengthKnown ) {
        int count = remaining < BUFFER_SIZE ? ((int)(remaining)) : BUFFER_SIZE;
        if ( count <= 0 ) {
            exhausted = TRUE;
            return;
        }
        if ( sourceRef->readBytes(buffer, 0, count) != PERSISTENCE_OK ) {
            readFailed = TRUE;
            exhausted = TRUE;
            return;
        }
        remaining -= count;
        bufferLength = count;
        return;
    }
    while ( bufferLength < BUFFER_SIZE ) {
        int value = 0;
        int status = sourceRef->readUInt8(&value);
        if ( status != PERSISTENCE_OK ) {
            if ( status != PERSISTENCE_END_OF_STREAM ) {
                readFailed = TRUE;
            }
            exhausted = TRUE;
            break;
        }
        buffer[bufferLength++] = ((unsigned char)(value));
    }
}

int
_WrlTokenizer::peekByte()
{
    if ( bufferPosition >= bufferLength ) {
        fill();
        if ( bufferLength == 0 ) {
            return -1;
        }
    }
    return buffer[bufferPosition];
}

int
_WrlTokenizer::nextByte()
{
    int c = peekByte();
    if ( c >= 0 ) {
        bufferPosition++;
        if ( c == '\n' ) {
            line++;
        }
    }
    return c;
}

BOOLEAN
_WrlTokenizer::isWhiteSpace(int c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == ',';
}

/// IdRestChars of Annex A.3: any character but 0x00-0x20 " # ' , . [ \ ] { } and 0x7f
BOOLEAN
_WrlTokenizer::isIdCharacter(int c)
{
    if ( c <= 0x20 || c == 0x7f ) {
        return FALSE;
    }
    switch ( c ) {
      case '"': case '#': case '\'': case ',': case '.':
      case '[': case '\\': case ']': case '{': case '}':
        return FALSE;
      default:
        return TRUE;
    }
}

BOOLEAN
_WrlTokenizer::isNumberCharacter(int c)
{
    return isDigit(c) || c == '.' || c == '+' || c == '-' || c == 'x' || c == 'X' ||
        (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

BOOLEAN
_WrlTokenizer::isDigit(int c)
{
    return c >= '0' && c <= '9';
}

String
_WrlTokenizer::readFirstLine()
{
    StringBuilder text;
    int c = nextByte();
    while ( c >= 0 && c != '\n' ) {
        if ( c != '\r' ) {
            text.append(((char)(c)));
        }
        c = nextByte();
    }
    return text.toString();
}

const _WrlToken &
_WrlTokenizer::peek()
{
    if ( !hasLookahead ) {
        lookahead = scan();
        hasLookahead = TRUE;
    }
    return lookahead;
}

_WrlToken
_WrlTokenizer::next()
{
    if ( hasLookahead ) {
        hasLookahead = FALSE;
        return lookahead;
    }
    return scan();
}

BOOLEAN
_WrlTokenizer::hasReadFailed() const
{
    return readFailed;
}

_WrlToken
_WrlTokenizer::scan()
{
    int c = peekByte();
    while ( c >= 0 ) {
        if ( isWhiteSpace(c) ) {
            nextByte();
        } else if ( c == '#' ) {
            while ( c >= 0 && c != '\n' ) {
                nextByte();
                c = peekByte();
            }
        } else {
            break;
        }
        c = peekByte();
    }

    int start = line;
    if ( c < 0 ) {
        return _WrlToken(WRL_TOKEN_END, String(), start);
    }

    StringBuilder text;
    if ( c == '{' || c == '}' || c == '[' || c == ']' ) {
        nextByte();
        text.append(((char)(c)));
        return _WrlToken(WRL_TOKEN_SYMBOL, text.toString(), start);
    }
    if ( c == '"' ) {
        nextByte();
        c = nextByte();
        while ( c >= 0 && c != '"' ) {
            if ( c == '\\' ) {
                c = nextByte();
                if ( c < 0 ) {
                    break;
                }
            }
            text.append(((char)(c)));
            c = nextByte();
        }
        if ( c < 0 ) {
            return _WrlToken(WRL_TOKEN_ERROR, String("string not terminated before the end of the file"), start);
        }
        return _WrlToken(WRL_TOKEN_STRING, text.toString(), start);
    }
    if ( c == '.' ) {
        nextByte();
        if ( !isDigit(peekByte()) ) {
            return _WrlToken(WRL_TOKEN_SYMBOL, String("."), start);
        }
        text.append('.');
        c = peekByte();
    }
    if ( text.length() > 0 || isDigit(c) || c == '+' || c == '-' ) {
        while ( c >= 0 && isNumberCharacter(c) ) {
            text.append(((char)(c)));
            nextByte();
            c = peekByte();
        }
        return _WrlToken(WRL_TOKEN_NUMBER, text.toString(), start);
    }
    if ( isIdCharacter(c) ) {
        while ( c >= 0 && isIdCharacter(c) ) {
            text.append(((char)(c)));
            nextByte();
            c = peekByte();
        }
        return _WrlToken(WRL_TOKEN_WORD, text.toString(), start);
    }
    nextByte();
    text.append("unexpected character '");
    text.append(((char)(c)));
    text.append("'");
    return _WrlToken(WRL_TOKEN_ERROR, text.toString(), start);
}
